// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "InstanceSidebar.h"

#include <QAbstractButton>
#include <QAction>
#include <QContextMenuEvent>
#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QSpacerItem>
#include <QTextLayout>
#include <QToolButton>
#include <QVBoxLayout>
#include <QVariantAnimation>
#include <QtMath>

#include <utility>

#include "ui/widgets/ChromeButton.h"
#include "ui/widgets/EditableLabel.h"

namespace {
constexpr int g_instanceIconSize = 88;
constexpr int g_tileIconSize = 24;
constexpr int g_tileWidth = 53;
constexpr int g_controlSize = 32;
constexpr int g_tileColumns = 3;

constexpr qreal g_maximumScale = 1.2;

constexpr int g_resizeGrip = 6;          // width of the strip along the left edge that you can drag to resize the panel
constexpr int g_minimumGridWidth = 360;  // the least room the instance grid gets while you resize the panel
}  // namespace

/// The main launch button: an accent hexagon with a play glyph. While the instance runs, a ring pulses around it.
class HexPlayButton : public QAbstractButton {
   public:
    explicit HexPlayButton(QWidget* parent) : QAbstractButton(parent), m_pulse(new QVariantAnimation(this))
    {
        setAttribute(Qt::WA_Hover);
        setFocusPolicy(Qt::TabFocus);
        setScale(1.0);
        m_pulse->setStartValue(0.0);
        m_pulse->setEndValue(1.0);
        m_pulse->setDuration(1800);
        m_pulse->setLoopCount(-1);
        connect(m_pulse, &QVariantAnimation::valueChanged, this, qOverload<>(&QWidget::update));
    }

    void setScale(qreal scale)
    {
        // The size includes room for the pulse around the hexagon. Everything is painted relative to the height.
        setFixedSize(qRound(s_width * scale), qRound(s_height * scale));
    }

    void bindAction(QAction* action)
    {
        m_action = action;
        connect(this, &QAbstractButton::clicked, action, &QAction::trigger);
        connect(action, &QAction::changed, this, [this] { syncAction(); });
        syncAction();
    }

    void setRunning(bool running)
    {
        if (m_running == running) {
            return;
        }
        m_running = running;
        if (running) {
            m_pulse->start();
        } else {
            m_pulse->stop();
        }
        update();
    }

   protected:
    void paintEvent([[maybe_unused]] QPaintEvent* event) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QPalette& pal = palette();
        const qreal s = height() / s_height;
        const QRectF hexRect = QRectF(rect()).adjusted(6 * s, 6 * s, -6 * s, -6 * s);
        const QPainterPath hexagon = Chrome::hexagonPath(hexRect, 9 * s);

        if (m_running) {
            const qreal progress = m_pulse->currentValue().toReal();
            const qreal grow = 6.0 * s * progress;
            QColor ring = pal.color(QPalette::Highlight);
            ring.setAlphaF(static_cast<float>(0.55 * (1.0 - progress)));
            painter.setPen(QPen(ring, 2.0 * s));
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(Chrome::hexagonPath(hexRect.adjusted(-grow, -grow, grow, grow), 9 * s + grow));
        }

        QColor fill = pal.color(QPalette::Highlight);
        QColor glyph = pal.color(QPalette::HighlightedText);
        if (!isEnabled() && !m_running) {
            fill = Chrome::overlay(pal, 0.10);
            glyph = Chrome::overlay(pal, 0.35);
        } else if (isDown()) {
            fill = fill.darker(112);
        } else if (underMouse() && isEnabled()) {
            fill = fill.lighter(108);
        }
        painter.fillPath(hexagon, fill);

        if (isEnabled() || m_running) {
            QLinearGradient sheen(hexRect.topLeft(), hexRect.bottomLeft());
            sheen.setColorAt(0.0, QColor(255, 255, 255, 46));
            sheen.setColorAt(0.5, QColor(255, 255, 255, 0));
            painter.fillPath(hexagon, sheen);
        }

        const QPointF center = hexRect.center() + QPointF(1.0 * s, 0);
        if (m_running) {
            // while the game runs, three moving bars replace the play glyph
            painter.setPen(Qt::NoPen);
            painter.setBrush(glyph);
            const qreal phase = m_pulse->currentValue().toReal();
            for (int i = -1; i <= 1; ++i) {
                const qreal wave = 0.5 + 0.5 * qSin((phase + i * 0.22) * 2 * M_PI);
                const qreal barHeight = (6.0 + 8.0 * wave) * s;
                const QRectF bar(center.x() + (i * 5.5 - 3.0) * s, center.y() - barHeight / 2.0, 4.0 * s, barHeight);
                painter.drawRoundedRect(bar, 2.0 * s, 2.0 * s);
            }
        } else {
            QPainterPath triangle;
            const qreal size = 6.1 * s;
            triangle.moveTo(center + QPointF(-size * 0.8, -size));
            triangle.lineTo(center + QPointF(size * 1.1, 0));
            triangle.lineTo(center + QPointF(-size * 0.8, size));
            triangle.closeSubpath();
            QPen pen(glyph, 2.5 * s);
            pen.setJoinStyle(Qt::RoundJoin);
            painter.setPen(pen);
            painter.setBrush(glyph);
            painter.drawPath(triangle);
        }

        if (hasFocus() && window()->testAttribute(Qt::WA_KeyboardFocusChange)) {
            painter.setPen(QPen(pal.color(QPalette::Highlight), 2.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(Chrome::hexagonPath(hexRect.adjusted(-3 * s, -3 * s, 3 * s, 3 * s), 11 * s));
        }
    }

   private:
    void syncAction()
    {
        setEnabled(m_action->isEnabled());
        setToolTip(m_action->toolTip());
        setAccessibleName(QString(m_action->text()).remove('&'));
        update();
    }

    static constexpr qreal s_width = 66;
    static constexpr qreal s_height = 73;
    QAction* m_action = nullptr;
    QVariantAnimation* m_pulse;
    bool m_running = false;
};

/// A compact action button with the icon above the label. Monochrome icons are drawn in the accent color, and destructive
/// actions get a red icon. When the action has a menu, clicking runs the action, and holding or right-clicking opens the menu.
class ActionTile : public QToolButton {
   public:
    ActionTile(QAction* action, bool destructive, QWidget* parent) : QToolButton(parent), m_destructive(destructive)
    {
        setAttribute(Qt::WA_Hover);
        setFocusPolicy(Qt::TabFocus);
        setAutoRaise(true);
        setDefaultAction(action);
        if (action->menu()) {
            setPopupMode(QToolButton::DelayedPopup);
        }
        setScale(1.0);
    }

    void setLabel(const QString& label)
    {
        m_label = label;
        setFixedSize(contentSize());
        update();
    }

    void setScale(qreal scale)
    {
        m_scale = scale;
        setIconSize(QSize(px(g_tileIconSize), px(g_tileIconSize)));
        setFixedSize(contentSize());
        update();
    }

    QSize sizeHint() const override { return contentSize(); }
    QSize minimumSizeHint() const override { return contentSize(); }

    bool hasMenu() const { return menu() != nullptr || (defaultAction() != nullptr && defaultAction()->menu() != nullptr); }

   protected:
    void contextMenuEvent(QContextMenuEvent* event) override
    {
        if (hasMenu() && isEnabled()) {
            showMenu();
            event->accept();
            return;
        }
        QToolButton::contextMenuEvent(event);
    }

    void paintEvent([[maybe_unused]] QPaintEvent* event) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QPalette& pal = palette();
        if (!isEnabled()) {
            painter.setOpacity(0.35);
        }
        const bool hovered = isEnabled() && underMouse();
        const QRectF bounds = QRectF(rect()).adjusted(1, 1, -1, -1);
        const qreal radius = 12 * m_scale;
        if (hovered || isDown()) {
            QPainterPath background;
            background.addRoundedRect(bounds, radius, radius);
            painter.fillPath(background, Chrome::overlay(pal, isDown() ? 0.10 : 0.05));
        }

        QRect iconRect(0, px(s_iconTop), iconSize().width(), iconSize().height());
        iconRect.moveLeft((width() - iconRect.width()) / 2);
        const QColor iconColor = m_destructive ? Chrome::dangerColor(pal) : pal.color(QPalette::Highlight);
        Chrome::paintIcon(&painter, icon(), iconRect, iconColor);

        QColor textColor = pal.color(QPalette::WindowText);
        textColor.setAlphaF(hovered ? 0.9F : 0.66F);
        painter.setPen(textColor);
        painter.setFont(labelFont());
        const int textTop = iconRect.bottom() + 1 + px(s_labelGap);
        const QRect textRect(1, textTop, width() - 2, height() - textTop);
        painter.drawText(textRect, s_labelFlags, m_label);

        if (hasFocus() && window()->testAttribute(Qt::WA_KeyboardFocusChange)) {
            QPainterPath ring;
            ring.addRoundedRect(bounds, radius, radius);
            painter.setPen(QPen(pal.color(QPalette::Highlight), 2.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(ring);
        }
    }

   private:
    int px(qreal value) const { return qRound(value * m_scale); }

    QFont labelFont() const
    {
        QFont small = font();
        small.setPointSizeF((small.pointSizeF() - 2.5) * m_scale);
        return small;
    }

    /// Returns a size that fits the whole label when it wraps to the tile's width.
    QSize contentSize() const
    {
        const int width = px(g_tileWidth);
        const QRect text = QFontMetrics(labelFont()).boundingRect(QRect(0, 0, width - 2, 1000), s_labelFlags, m_label);
        return { width, px(s_iconTop) + px(g_tileIconSize) + px(s_labelGap) + text.height() + px(s_bottomPadding) };
    }

    static constexpr int s_iconTop = 6;
    static constexpr int s_labelGap = 3;
    static constexpr int s_bottomPadding = 7;
    static constexpr int s_labelFlags = Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap;
    QString m_label;
    bool m_destructive;
    qreal m_scale = 1.0;
};

/// The big instance icon at the top of the sidebar. Clicking it lets you change the icon.
class InstanceIconButton : public QToolButton {
   public:
    explicit InstanceIconButton(QWidget* parent) : QToolButton(parent)
    {
        setAttribute(Qt::WA_Hover);
        setFocusPolicy(Qt::TabFocus);
        setAutoRaise(true);
        setScale(1.0);
    }

    void setScale(qreal scale)
    {
        m_scale = scale;
        const int iconSide = qRound(g_instanceIconSize * scale);
        setIconSize(QSize(iconSide, iconSide));
        setFixedSize(iconSide + qRound(8 * scale), iconSide + qRound(2 * scale));
    }

   protected:
    void paintEvent([[maybe_unused]] QPaintEvent* event) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        const QPalette& pal = palette();
        const bool hovered = isEnabled() && underMouse();
        const qreal radius = 20 * m_scale;
        if (hovered || isDown()) {
            QPainterPath background;
            background.addRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), radius, radius);
            painter.fillPath(background, Chrome::overlay(pal, isDown() ? 0.10 : 0.05));
        }
        QRect iconRect(QPoint(0, 0), iconSize());
        iconRect.moveCenter(QPoint(rect().center().x(), iconSize().height() / 2 + (hovered ? 0 : qRound(2 * m_scale))));
        icon().paint(&painter, iconRect, Qt::AlignCenter, isEnabled() ? QIcon::Normal : QIcon::Disabled);
        if (hasFocus() && window()->testAttribute(Qt::WA_KeyboardFocusChange)) {
            QPainterPath ring;
            ring.addRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), radius, radius);
            painter.setPen(QPen(pal.color(QPalette::Highlight), 2.0));
            painter.drawPath(ring);
        }
    }

   private:
    qreal m_scale = 1.0;
};

InstanceSidebar::InstanceSidebar(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("instanceSidebar"));
    setFixedWidth(defaultWidth);
    setMouseTracking(true);  // so we can show the resize cursor near the left edge

    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(7, 28, 7, 18);
    m_layout->setSpacing(0);

    m_iconButton = new InstanceIconButton(this);
    m_layout->addWidget(m_iconButton, 0, Qt::AlignHCenter);

    m_nameLabel = new EditableLabel(this);
    m_nameLabel->setObjectName(QStringLiteral("sidebarNameLabel"));
    connect(m_nameLabel, &EditableLabel::textChanged, this, &InstanceSidebar::nameEdited);
    m_layout->addWidget(m_nameLabel);
    m_nameGap = new QSpacerItem(0, 4, QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_layout->addSpacerItem(m_nameGap);

    m_controls = new QHBoxLayout;
    m_controls->addStretch();
    m_moreButton = new ChromeButton(ChromeButton::Shape::Circle, this);
    m_moreButton->setGlyph(ChromeButton::Glyph::More);
    m_moreButton->setPopupMode(QToolButton::InstantPopup);
    m_controls->addWidget(m_moreButton, 0, Qt::AlignVCenter);
    m_playButton = new HexPlayButton(this);
    m_controls->addWidget(m_playButton, 0, Qt::AlignVCenter);
    m_killButton = new ChromeButton(ChromeButton::Shape::Circle, this);
    m_killButton->setGlyph(ChromeButton::Glyph::Stop);
    m_controls->addWidget(m_killButton, 0, Qt::AlignVCenter);
    m_controls->addStretch();
    m_layout->addLayout(m_controls);
    m_controlsGap = new QSpacerItem(0, 22, QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_layout->addSpacerItem(m_controlsGap);

    m_tileGrid = new QGridLayout;
    m_tileGrid->setHorizontalSpacing(0);
    m_layout->addLayout(m_tileGrid);
    m_layout->setAlignment(m_tileGrid, Qt::AlignHCenter);

    m_layout->addStretch(1);

    m_detailsLabel = new QLabel(this);
    m_detailsLabel->setObjectName(QStringLiteral("sidebarDetails"));
    m_detailsLabel->setAlignment(Qt::AlignRight | Qt::AlignBottom);
    m_detailsLabel->setWordWrap(true);
    m_detailsLabel->setTextFormat(Qt::RichText);
    m_detailsLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_layout->addWidget(m_detailsLabel);

    applyScale(1.0);
}

void InstanceSidebar::applyScale(qreal scale)
{
    if (qFuzzyCompare(scale, m_scale)) {
        return;
    }
    m_scale = scale;
    const auto px = [scale](qreal value) { return qRound(value * scale); };

    const QMargins margins = m_layout->contentsMargins();
    m_layout->setContentsMargins(px(7), margins.top(), px(7), margins.bottom());
    m_iconButton->setScale(scale);
    QFont nameFont = font();
    nameFont.setPointSizeF((nameFont.pointSizeF() + 7) * scale);
    nameFont.setWeight(QFont::Bold);
    m_nameLabel->setFont(nameFont);
    m_nameGap->changeSize(0, px(4), QSizePolicy::Minimum, QSizePolicy::Fixed);

    m_moreButton->setFixedSize(px(g_controlSize), px(g_controlSize));
    m_playButton->setScale(scale);
    m_killButton->setFixedSize(px(g_controlSize), px(g_controlSize));
    m_controls->setSpacing(px(5));
    m_controlsGap->changeSize(0, px(22), QSizePolicy::Minimum, QSizePolicy::Fixed);

    for (ActionTile* tile : std::as_const(m_tiles)) {
        tile->setScale(scale);
    }
    m_tileGrid->setVerticalSpacing(px(1));

    QFont detailsFont = font();
    detailsFont.setPointSizeF((detailsFont.pointSizeF() - 1.5) * scale);
    m_detailsLabel->setFont(detailsFont);
    m_detailsLabel->setContentsMargins(0, 0, px(9), 0);
    m_layout->invalidate();
}

void InstanceSidebar::resizeEvent(QResizeEvent* event)
{
    applyScale(qMin(static_cast<qreal>(width()) / defaultWidth, g_maximumScale));
    QWidget::resizeEvent(event);
}

void InstanceSidebar::setPanelWidth(int width)
{
    setFixedWidth(qBound(defaultWidth, width, static_cast<int>(maximumWidth)));
}

int InstanceSidebar::widthLimit() const
{
    const int available = parentWidget() != nullptr ? parentWidget()->width() - g_minimumGridWidth : maximumWidth;
    return qBound(static_cast<int>(defaultWidth), available, static_cast<int>(maximumWidth));
}

bool InstanceSidebar::onResizeEdge(const QPoint& pos) const
{
    return pos.x() >= 0 && pos.x() < g_resizeGrip;
}

void InstanceSidebar::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && onResizeEdge(event->position().toPoint())) {
        m_resizing = true;
        m_resizeStartX = event->globalPosition().x();
        m_resizeStartWidth = width();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void InstanceSidebar::mouseMoveEvent(QMouseEvent* event)
{
    if (m_resizing) {
        // the panel's right side is attached to the window edge, so it grows to the left
        const int requested = m_resizeStartWidth + qRound(m_resizeStartX - event->globalPosition().x());
        setFixedWidth(qBound(static_cast<int>(defaultWidth), requested, widthLimit()));
        event->accept();
        return;
    }
    if (onResizeEdge(event->position().toPoint())) {
        setCursor(Qt::SizeHorCursor);
    } else {
        unsetCursor();
    }
    QWidget::mouseMoveEvent(event);
}

void InstanceSidebar::mouseReleaseEvent(QMouseEvent* event)
{
    if (m_resizing && event->button() == Qt::LeftButton) {
        m_resizing = false;
        if (!onResizeEdge(event->position().toPoint())) {
            unsetCursor();
        }
        emit panelWidthChanged(width());
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void InstanceSidebar::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && onResizeEdge(event->position().toPoint())) {
        setPanelWidth(defaultWidth);
        emit panelWidthChanged(width());
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

void InstanceSidebar::leaveEvent(QEvent* event)
{
    if (!m_resizing) {
        unsetCursor();
    }
    QWidget::leaveEvent(event);
}

void InstanceSidebar::setLaunchActions(QAction* launch, QAction* kill, QAction* changeIcon)
{
    m_playButton->bindAction(launch);
    m_killButton->setDefaultAction(kill);
    connect(m_iconButton, &QToolButton::clicked, changeIcon, &QAction::trigger);
    auto syncIconButton = [this, changeIcon] {
        m_iconButton->setToolTip(changeIcon->toolTip());
        m_iconButton->setAccessibleName(QString(changeIcon->text()).remove('&'));
    };
    syncIconButton();
    connect(changeIcon, &QAction::changed, m_iconButton, syncIconButton);
}

void InstanceSidebar::setMoreMenu(QMenu* menu)
{
    m_moreButton->setPopupMenu(menu);
}

void InstanceSidebar::setMoreToolTip(const QString& toolTip)
{
    m_moreButton->setToolTip(toolTip);
}

void InstanceSidebar::addTile(QAction* action, bool destructive)
{
    auto* tile = new ActionTile(action, destructive, this);
    tile->setScale(m_scale);
    const int index = static_cast<int>(m_tiles.size());
    m_tileGrid->addWidget(tile, index / g_tileColumns, index % g_tileColumns);
    m_tiles.insert(action, tile);
}

void InstanceSidebar::setTileLabel(QAction* action, const QString& label)
{
    if (auto* tile = m_tiles.value(action)) {
        tile->setLabel(label);
    }
}

void InstanceSidebar::setTopInset(int inset)
{
    const QMargins margins = m_layout->contentsMargins();
    m_layout->setContentsMargins(margins.left(), inset, margins.right(), margins.bottom());
}

void InstanceSidebar::setInstanceIcon(const QIcon& icon)
{
    m_iconButton->setIcon(icon);
}

void InstanceSidebar::setInstanceName(const QString& name, bool editable)
{
    m_nameLabel->setText(name);
    m_nameLabel->setEnabled(editable);
    m_iconButton->setEnabled(editable);
    m_moreButton->setEnabled(editable);
}

void InstanceSidebar::setDetails(const QStringList& lines)
{
    m_details = lines;
    updateDetailsLabel();
}

void InstanceSidebar::setRunning(bool running)
{
    m_playButton->setRunning(running);
}

void InstanceSidebar::setGlassBackground(bool glass)
{
    if (m_glassBackground == glass) {
        return;
    }
    m_glassBackground = glass;
    update();
}

void InstanceSidebar::updateDetailsLabel()
{
    const QColor primary = palette().color(QPalette::WindowText);
    QColor secondary = primary;
    secondary.setAlphaF(0.45F);
    QString html;
    for (qsizetype i = 0; i < m_details.size(); ++i) {
        const QColor& color = i == 0 ? primary : secondary;
        html += QStringLiteral("<div style=\"color:%1; margin-top:%2px\">%3</div>")
                    .arg(color.name(QColor::HexArgb), i == 0 ? QStringLiteral("0") : QStringLiteral("2"), m_details.at(i).toHtmlEscaped());
    }
    m_detailsLabel->setText(html);
}

void InstanceSidebar::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::PaletteChange) {
        updateDetailsLabel();
    }
    QWidget::changeEvent(event);
}

void InstanceSidebar::paintEvent([[maybe_unused]] QPaintEvent* event)
{
    QPainter painter(this);
    const QPalette& pal = palette();
    const bool dark = Chrome::isDark(pal);
    QColor fill = pal.color(QPalette::Window).darker(dark ? 130 : 104);
    if (m_glassBackground) {
        // only shade the glass, so the panel still stands apart from the instance grid
        fill.setAlphaF(0.35F);
        painter.fillRect(rect(), fill);
    } else {
        painter.fillRect(rect(), fill);

        // paint a blue glow along the outer edges
        constexpr int reach = 48;
        auto glow = [&painter, this](const QPointF& from, const QPointF& to, const QColor& color, qreal strength) {
            QColor clear = color;
            clear.setAlphaF(0.0F);
            QColor strong = color;
            strong.setAlphaF(static_cast<float>(strength));
            QLinearGradient gradient(from, to);
            gradient.setColorAt(0.0, clear);
            gradient.setColorAt(1.0, strong);
            painter.fillRect(rect(), gradient);
        };
        glow(QPointF(width() - reach, 0), QPointF(width(), 0), dark ? QColor(18, 34, 54) : QColor(198, 214, 238), 0.85);
        glow(QPointF(0, height() - reach), QPointF(0, height()), dark ? QColor(32, 42, 62) : QColor(206, 220, 242), 0.9);
    }

    painter.setPen(QPen(Chrome::overlay(pal, dark ? 0.11 : 0.09), 1.0));
    painter.drawLine(QPointF(0.5, 0), QPointF(0.5, height()));
}
