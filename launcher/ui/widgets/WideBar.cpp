#include "WideBar.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QCryptographicHash>
#include <QCursor>
#include <QEvent>
#include <QMainWindow>
#include <QPainter>
#include <QPainterPath>
#include <QToolButton>

#include <algorithm>

#include "ui/widgets/ChromeButton.h"

namespace {
constexpr int g_rowHeight = 30;
constexpr int g_rowPadding = 12;
constexpr int g_iconSize = 16;
constexpr int g_iconGap = 8;
constexpr int g_menuWidth = 20;
constexpr int g_sectionGap = 12;
constexpr int g_cardRadius = 10;
constexpr int g_minimumRowWidth = 168;
constexpr int g_listGap = 16;
}  // namespace

class ActionButton : public QToolButton {
    Q_OBJECT
   public:
    ActionButton(QAction* action, QWidget* parent = nullptr, bool use_default_action = false)
        : QToolButton(parent), m_action(action), m_use_default_action(use_default_action)
    {
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        setAttribute(Qt::WA_Hover);
        // tool buttons get a smaller font on macOS
        setFont(QApplication::font());
        // workaround for breeze and breeze forks
        setProperty("_kde_toolButton_alignment", Qt::AlignLeft);

        if (m_use_default_action) {
            setDefaultAction(action);
        } else {
            connect(this, &ActionButton::clicked, action, &QAction::trigger);
        }
        connect(action, &QAction::changed, this, &ActionButton::actionChanged);

        actionChanged();
    };

    bool isPrimary() const { return m_action->property("primary").toBool(); }

    bool sectionBreak() const { return m_sectionBreak; }
    void setSectionBreak(bool sectionBreak)
    {
        if (m_sectionBreak != sectionBreak) {
            m_sectionBreak = sectionBreak;
            updateGeometry();
            update();
        }
    }

    void setCardEdges(bool top, bool bottom)
    {
        if (m_cardTop != top || m_cardBottom != bottom) {
            m_cardTop = top;
            m_cardBottom = bottom;
            update();
        }
    }

    /// Returns the row's rectangle in the bar's coordinates. It doesn't include the section gap above the row or the gap
    /// to the list.
    QRect rowGeometry() const { return rowRect().translated(pos()); }

    QSize sizeHint() const override
    {
        const auto* bar = inspector();
        if (bar == nullptr) {
            return QToolButton::sizeHint();
        }
        int width = g_rowPadding + fontMetrics().size(Qt::TextShowMnemonic, text()).width() + g_rowPadding;
        if (bar->reservesIconColumn()) {
            width += g_iconSize + g_iconGap;
        }
        if (hasMenuButton()) {
            width += g_menuWidth;
        }
        const QMargins gap = bar->inspectorGap();
        return { qMax(width, g_minimumRowWidth) + gap.left() + gap.right(), g_rowHeight + (m_sectionBreak ? g_sectionGap : 0) };
    }
    QSize minimumSizeHint() const override { return inspector() != nullptr ? sizeHint() : QToolButton::minimumSizeHint(); }

   public slots:
    void actionChanged()
    {
        setEnabled(m_action->isEnabled());
        // better pop up mode
        if (m_action->menu()) {
            setPopupMode(QToolButton::MenuButtonPopup);
        }
        if (!m_use_default_action) {
            setMenu(m_action->menu());
            setChecked(m_action->isChecked());
            setCheckable(m_action->isCheckable());
            setText(m_action->text());
            setIcon(m_action->icon());
            setToolTip(m_action->toolTip());
            setHidden(!m_action->isVisible());
        }
        setFocusPolicy(Qt::NoFocus);
        updateGeometry();
        update();
        if (auto* bar = qobject_cast<WideBar*>(parentWidget())) {
            bar->updateSections();
        }
    }

   protected:
    bool hitButton(const QPoint& pos) const override
    {
        return (inspector() == nullptr || rowRect().contains(pos)) && QToolButton::hitButton(pos);
    }

    bool event(QEvent* event) override
    {
        if (event->type() == QEvent::HoverMove && inspector() != nullptr) {
            update();
        }
        return QToolButton::event(event);
    }

    void paintEvent(QPaintEvent* event) override
    {
        const auto* bar = inspector();
        if (bar == nullptr) {
            QToolButton::paintEvent(event);
            return;
        }
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QPalette& pal = palette();
        const bool primary = isPrimary();
        const QRect row = rowRect();
        const bool hovered = isEnabled() && underMouse() && row.contains(mapFromGlobal(QCursor::pos()));
        QColor content = pal.color(QPalette::WindowText);
        QColor iconColor = m_action->property("destructive").toBool() ? Chrome::dangerColor(pal) : pal.color(QPalette::Highlight);

        if (primary) {
            QPainterPath shape;
            shape.addRoundedRect(QRectF(row), g_cardRadius, g_cardRadius);
            QColor fill = pal.color(QPalette::Highlight);
            if (!isEnabled()) {
                fill = Chrome::overlay(pal, 0.10);
            } else if (isDown()) {
                fill = fill.darker(112);
            } else if (hovered) {
                fill = fill.lighter(108);
            }
            painter.fillPath(shape, fill);
            content = isEnabled() ? pal.color(QPalette::HighlightedText) : Chrome::overlay(pal, 0.35);
            iconColor = content;
        } else {
            const QRectF fillRect = QRectF(row).adjusted(1, m_cardTop ? 1 : 0, -1, m_cardBottom ? -1 : 0);
            constexpr qreal radius = g_cardRadius - 1;
            QPainterPath shape;
            shape.addRoundedRect(fillRect, radius, radius);
            if (!m_cardTop) {
                shape.addRect(fillRect.adjusted(0, 0, 0, -fillRect.height() / 2));
            }
            if (!m_cardBottom) {
                shape.addRect(fillRect.adjusted(0, fillRect.height() / 2, 0, 0));
            }
            shape.setFillRule(Qt::WindingFill);
            if (isDown() || isChecked()) {
                painter.fillPath(shape, Chrome::overlay(pal, 0.10));
            } else if (hovered) {
                painter.fillPath(shape, Chrome::overlay(pal, 0.06));
            }
            if (!isEnabled()) {
                painter.setOpacity(0.35);
            }
        }

        int x = row.left() + g_rowPadding;
        if (bar->reservesIconColumn()) {
            if (!icon().isNull()) {
                const QRect iconRect(x, row.top() + (g_rowHeight - g_iconSize) / 2, g_iconSize, g_iconSize);
                Chrome::paintIcon(&painter, icon(), iconRect, iconColor);
            }
            x += g_iconSize + g_iconGap;
        }
        const int trailing = hasMenuButton() ? g_menuWidth : 0;
        const int mnemonic = style()->styleHint(QStyle::SH_UnderlineShortcut, nullptr, this) ? Qt::TextShowMnemonic : Qt::TextHideMnemonic;
        painter.setPen(content);
        painter.drawText(QRect(x, row.top(), row.right() + 1 - x - trailing - g_rowPadding / 2, g_rowHeight),
                         Qt::AlignLeft | Qt::AlignVCenter | mnemonic, text());
        if (hasMenuButton()) {
            const QPointF center(row.right() + 1 - g_rowPadding / 2.0 - g_menuWidth / 2.0, row.center().y() + 1.0);
            Chrome::paintChevron(&painter, center, 7, content);
        }
    }

   private:
    const WideBar* inspector() const
    {
        const auto* bar = qobject_cast<const WideBar*>(parentWidget());
        return bar != nullptr && bar->orientation() == Qt::Vertical ? bar : nullptr;
    }
    bool hasMenuButton() const { return popupMode() == QToolButton::MenuButtonPopup && m_action->menu() != nullptr; }
    QRect rowRect() const
    {
        const auto* bar = inspector();
        const QMargins gap = bar != nullptr ? bar->inspectorGap() : QMargins();
        return QRect(0, m_sectionBreak ? g_sectionGap : 0, width(), g_rowHeight).marginsRemoved(gap);
    }

    QAction* m_action;
    bool m_use_default_action;
    bool m_sectionBreak = false;
    bool m_cardTop = false;
    bool m_cardBottom = false;
};

WideBar::WideBar(const QString& title, QWidget* parent) : QToolBar(title, parent)
{
    setFloatable(false);
    setMovable(false);
    connect(this, &QToolBar::orientationChanged, this, &WideBar::updateInspectorLayout);
}

WideBar::WideBar(QWidget* parent) : QToolBar(parent)
{
    setFloatable(false);
    setMovable(false);
    connect(this, &QToolBar::orientationChanged, this, &WideBar::updateInspectorLayout);
}

QMargins WideBar::inspectorGap() const
{
    const auto* window = qobject_cast<QMainWindow*>(parentWidget());
    const bool onLeft = window != nullptr && window->toolBarArea(this) == Qt::LeftToolBarArea;
    return { onLeft ? 0 : g_listGap, 0, onLeft ? g_listGap : 0, 0 };
}

void WideBar::updateInspectorLayout()
{
    if (orientation() == Qt::Vertical) {
        layout()->setContentsMargins(0, 0, 0, 0);
        layout()->setSpacing(0);
    } else {
        // let QToolBar restore the style's item margin and spacing
        QEvent styleChange(QEvent::StyleChange);
        QToolBar::changeEvent(&styleChange);
    }
    updateSections();
}

void WideBar::updateSections()
{
    const bool inspector = orientation() == Qt::Vertical;
    bool rowsAbove = false;
    bool pendingBreak = false;
    QList<ActionButton*> rows;
    for (const BarEntry& entry : std::as_const(m_entries)) {
        if (entry.type == BarEntry::Type::Separator || entry.type == BarEntry::Type::Spacer) {
            entry.bar_action->setVisible(!inspector);
            pendingBreak = true;
            continue;
        }
        auto* button = qobject_cast<ActionButton*>(widgetForAction(entry.bar_action));
        // the layout also hides rows when it runs out of room, so check the action's visibility instead of the widget's
        if (button == nullptr || entry.menu_action == nullptr || !entry.menu_action->isVisible()) {
            continue;
        }
        button->setSectionBreak(inspector && rowsAbove && pendingBreak);
        pendingBreak = button->isPrimary();
        rowsAbove = true;
        rows.append(button);
    }
    for (qsizetype i = 0; i < rows.size(); ++i) {
        const bool top = i == 0 || rows[i]->sectionBreak();
        const bool bottom = i + 1 == rows.size() || rows[i + 1]->sectionBreak();
        rows[i]->setCardEdges(top, bottom);
    }
    update();
}

void WideBar::changeEvent(QEvent* event)
{
    QToolBar::changeEvent(event);
    if (event->type() == QEvent::StyleChange && orientation() == Qt::Vertical) {
        updateInspectorLayout();
    }
}

void WideBar::addAction(QAction* action)
{
    BarEntry entry;
    entry.bar_action = addWidget(new ActionButton(action, this, m_use_default_action));
    entry.menu_action = action;
    entry.type = BarEntry::Type::Action;

    m_entries.push_back(entry);
    updateSections();
}

void WideBar::addSeparator()
{
    BarEntry entry;
    entry.bar_action = QToolBar::addSeparator();
    entry.type = BarEntry::Type::Separator;

    m_entries.push_back(entry);
    updateSections();
}

auto WideBar::getMatching(QAction* act) -> QList<BarEntry>::iterator
{
    auto iter = std::ranges::find_if(m_entries, [act](const BarEntry& entry) { return entry.menu_action == act; });

    return iter;
}

void WideBar::insertActionBefore(QAction* before, QAction* action)
{
    auto iter = getMatching(before);
    if (iter == m_entries.end())
        return;

    BarEntry entry;
    entry.bar_action = insertWidget(iter->bar_action, new ActionButton(action, this, m_use_default_action));
    entry.menu_action = action;
    entry.type = BarEntry::Type::Action;

    m_entries.insert(iter, entry);
    updateSections();
}

void WideBar::insertActionAfter(QAction* after, QAction* action)
{
    auto iter = getMatching(after);
    if (iter == m_entries.end())
        return;

    iter++;
    // the action to insert after is present
    // however, the element after it isn't valid
    if (iter == m_entries.end()) {
        // append the action instead of inserting it
        addAction(action);
        return;
    }

    BarEntry entry;
    entry.bar_action = insertWidget(iter->bar_action, new ActionButton(action, this, m_use_default_action));
    entry.menu_action = action;
    entry.type = BarEntry::Type::Action;

    m_entries.insert(iter, entry);
    updateSections();
}

QAction* WideBar::insertWidgetBefore(QAction* before, QWidget* widget)
{
    auto iter = getMatching(before);
    if (iter == m_entries.end())
        return nullptr;

    return insertWidget(iter->bar_action, widget);
}

void WideBar::insertSpacer(QAction* action)
{
    auto iter = getMatching(action);
    if (iter == m_entries.end())
        return;

    auto* spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    BarEntry entry;
    entry.bar_action = insertWidget(iter->bar_action, spacer);
    entry.type = BarEntry::Type::Spacer;
    m_entries.insert(iter, entry);
    updateSections();
}

QAction* WideBar::insertSeparator(QAction* before)
{
    auto iter = getMatching(before);
    if (iter == m_entries.end())
        return nullptr;

    BarEntry entry;
    entry.bar_action = QToolBar::insertSeparator(iter->bar_action);
    entry.menu_action = entry.bar_action;
    entry.type = BarEntry::Type::Separator;

    m_entries.insert(iter, entry);
    updateSections();
    return entry.bar_action;
}

QMenu* WideBar::createContextMenu(QWidget* parent, const QString& title)
{
    auto* contextMenu = new QMenu(title, parent);
    for (auto& item : m_entries) {
        switch (item.type) {
            default:
            case BarEntry::Type::None:
                break;
            case BarEntry::Type::Separator:
            case BarEntry::Type::Spacer:
                contextMenu->addSeparator();
                break;
            case BarEntry::Type::Action:
                contextMenu->addAction(item.menu_action);
                break;
        }
    }
    return contextMenu;
}

void WideBar::removeAction(QAction* action)
{
    auto iter = getMatching(action);
    if (iter == m_entries.end())
        return;

    iter->bar_action->setVisible(false);
    removeAction(iter->bar_action);
    m_entries.erase(iter);
    updateSections();
}

bool WideBar::reservesIconColumn() const
{
    return std::ranges::any_of(m_entries, [](const BarEntry& entry) {
        return entry.type == BarEntry::Type::Action && entry.menu_action != nullptr && !entry.menu_action->icon().isNull();
    });
}

void WideBar::paintEvent(QPaintEvent* event)
{
    QToolBar::paintEvent(event);
    if (orientation() != Qt::Vertical) {
        return;
    }
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QColor fill = Chrome::overlay(palette(), 0.045);
    const QColor hairline = Chrome::overlay(palette(), 0.07);
    QRect card;
    const auto paintCard = [&] {
        if (card.isValid()) {
            QPainterPath path;
            path.addRoundedRect(QRectF(card).adjusted(0.5, 0.5, -0.5, -0.5), g_cardRadius, g_cardRadius);
            painter.fillPath(path, fill);
            painter.strokePath(path, QPen(hairline, 1));
            card = QRect();
        }
    };
    for (const BarEntry& entry : std::as_const(m_entries)) {
        if (entry.type != BarEntry::Type::Action) {
            continue;
        }
        auto* button = qobject_cast<ActionButton*>(widgetForAction(entry.bar_action));
        if (button == nullptr || !button->isVisible()) {
            continue;
        }
        if (button->isPrimary() || button->sectionBreak()) {
            paintCard();
        }
        if (!button->isPrimary()) {
            card = card.united(button->rowGeometry());
        }
    }
    paintCard();
}

#include "WideBar.moc"
