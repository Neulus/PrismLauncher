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

#include "ChromeButton.h"

#include <QAction>
#include <QEvent>
#include <QHBoxLayout>
#include <QMenu>
#include <QPainter>
#include <QPixmapCache>
#include <QPointer>
#include <QtMath>

#include <algorithm>
#include <array>

namespace Chrome {

QPainterPath hexagonPath(const QRectF& rect, qreal cornerRadius)
{
    const QPointF center = rect.center();
    const qreal radius = qMin(rect.height() / 2.0, rect.width() / qSqrt(3.0));
    std::array<QPointF, 6> vertices;
    for (int i = 0; i < 6; ++i) {
        const qreal angle = qDegreesToRadians(-90.0 + 60.0 * i);
        vertices[i] = center + QPointF(radius * qCos(angle), radius * qSin(angle));
    }
    // all edges of a regular hexagon are as long as its radius
    const qreal t = qBound(0.0, cornerRadius / radius, 0.5);
    QPainterPath path;
    for (int i = 0; i < 6; ++i) {
        const QPointF& vertex = vertices[i];
        const QPointF& previous = vertices[(i + 5) % 6];
        const QPointF& next = vertices[(i + 1) % 6];
        const QPointF entry = vertex + (previous - vertex) * t;
        const QPointF exit = vertex + (next - vertex) * t;
        if (i == 0) {
            path.moveTo(entry);
        } else {
            path.lineTo(entry);
        }
        path.quadTo(vertex, exit);
    }
    path.closeSubpath();
    return path;
}

QColor overlay(const QPalette& palette, qreal alpha)
{
    QColor color = palette.color(QPalette::WindowText);
    color.setAlphaF(static_cast<float>(alpha));
    return color;
}

bool isDark(const QPalette& palette)
{
    return palette.color(QPalette::Window).lightnessF() < 0.5;
}

QColor dangerColor(const QPalette& palette)
{
    return isDark(palette) ? QColor(0xFF, 0x6B, 0x6B) : QColor(0xD9, 0x3C, 0x3C);
}

namespace {
/// An icon counts as monochrome when all of its visible pixels have nearly the same color. Antialiased edges don't count.
bool isMonochrome(const QImage& image)
{
    int minR = 255;
    int minG = 255;
    int minB = 255;
    int maxR = 0;
    int maxG = 0;
    int maxB = 0;
    bool any = false;
    for (int y = 0; y < image.height(); ++y) {
        const auto* line = reinterpret_cast<const QRgb*>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const QRgb pixel = line[x];
            if (qAlpha(pixel) < 160) {
                continue;
            }
            const QRgb color = qUnpremultiply(pixel);
            minR = qMin(minR, qRed(color));
            maxR = qMax(maxR, qRed(color));
            minG = qMin(minG, qGreen(color));
            maxG = qMax(maxG, qGreen(color));
            minB = qMin(minB, qBlue(color));
            maxB = qMax(maxB, qBlue(color));
            any = true;
        }
    }
    constexpr int tolerance = 48;
    return any && maxR - minR <= tolerance && maxG - minG <= tolerance && maxB - minB <= tolerance;
}
}  // namespace

void paintIcon(QPainter* painter, const QIcon& icon, const QRect& rect, const QColor& color, QIcon::Mode mode)
{
    if (icon.isNull() || rect.isEmpty()) {
        return;
    }
    const qreal dpr = painter->device()->devicePixelRatioF();
    // a theme icon's cache key stays the same when the icon theme changes, so the key also includes the theme name
    const QString key = QStringLiteral("Chrome::paintIcon %1 %2x%3@%4 %5 %6 %7")
                            .arg(icon.cacheKey())
                            .arg(rect.width())
                            .arg(rect.height())
                            .arg(dpr)
                            .arg(color.rgba())
                            .arg(static_cast<int>(mode))
                            .arg(QIcon::themeName());
    QPixmap pixmap;
    if (!QPixmapCache::find(key, &pixmap)) {
        pixmap = icon.pixmap(rect.size(), dpr, mode);
        if (pixmap.isNull()) {
            return;
        }
        QImage image = pixmap.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
        if (isMonochrome(image)) {
            QPainter tint(&image);
            tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
            tint.fillRect(image.rect(), color);
            tint.end();
            pixmap = QPixmap::fromImage(image);
        }
        QPixmapCache::insert(key, pixmap);
    }
    QRectF target(QPointF(0, 0), QSizeF(pixmap.size()) / pixmap.devicePixelRatio());
    target.moveCenter(QRectF(rect).center());
    painter->drawPixmap(target, pixmap, QRectF(pixmap.rect()));
}

void paintChevron(QPainter* painter, const QPointF& center, qreal size, const QColor& color)
{
    painter->save();
    QPen pen(color, 1.6);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter->setPen(pen);
    painter->setBrush(Qt::NoBrush);
    const qreal half = size / 2.0;
    const std::array<QPointF, 3> points = { center + QPointF(-half, -half / 2.0), center + QPointF(0, half / 2.0),
                                            center + QPointF(half, -half / 2.0) };
    painter->drawPolyline(points.data(), static_cast<int>(points.size()));
    painter->restore();
}

namespace {
/// If a menu opens right against the anchor's top or bottom edge, this filter moves it a little away from the edge.
class MenuGapFilter : public QObject {
   public:
    MenuGapFilter(QWidget* anchor, QMenu* menu) : QObject(menu), m_anchor(anchor) {}

    bool eventFilter(QObject* watched, QEvent* event) override
    {
        auto* popup = qobject_cast<QMenu*>(watched);
        if (event->type() != QEvent::Show || popup == nullptr || m_anchor == nullptr) {
            return false;
        }
        constexpr int gap = 6;
        const QPoint below = m_anchor->mapToGlobal(QPoint(0, m_anchor->height()));
        const QPoint above = m_anchor->mapToGlobal(QPoint(0, 0));
        if (qAbs(popup->y() - below.y()) <= 2) {
            popup->move(popup->x(), popup->y() + gap);
        } else if (qAbs(popup->geometry().bottom() + 1 - above.y()) <= 2) {
            popup->move(popup->x(), popup->y() - gap);
        }
        return false;
    }

   private:
    QPointer<QWidget> m_anchor;
};
}  // namespace

void keepMenuApart(QWidget* anchor, QMenu* menu)
{
    menu->installEventFilter(new MenuGapFilter(anchor, menu));
}

}  // namespace Chrome

namespace {
constexpr int g_buttonSize = 32;
constexpr int g_pillWidth = 50;
constexpr int g_accentSize = 34;
constexpr int g_iconSize = 20;
// the chrome is translucent so it works on any background
constexpr qreal g_fill = 0.10;
constexpr qreal g_capsuleFill = 0.115;
constexpr qreal g_hairline = 0.03;
}  // namespace

ChromeButton::ChromeButton(Shape shape, QWidget* parent) : QToolButton(parent), m_shape(shape)
{
    setAutoRaise(true);
    setFocusPolicy(Qt::TabFocus);
    setAttribute(Qt::WA_Hover);
    setToolButtonStyle(Qt::ToolButtonIconOnly);
    setIconSize(QSize(g_iconSize, g_iconSize));
}

void ChromeButton::bindAction(QAction* action)
{
    setDefaultAction(action);
    if (QMenu* menu = action->menu()) {
        setPopupMode(QToolButton::InstantPopup);
        Chrome::keepMenuApart(this, menu);
    }
    setVisible(action->isVisible());
    connect(action, &QAction::visibleChanged, this, [this, action] {
        setVisible(action->isVisible());
        emit visibilityChanged();
    });
}

void ChromeButton::setPopupMenu(QMenu* menu)
{
    setMenu(menu);
    Chrome::keepMenuApart(this, menu);
}

void ChromeButton::setGlyph(Glyph glyph)
{
    m_glyph = glyph;
    update();
}

QSize ChromeButton::sizeHint() const
{
    switch (m_shape) {
        case Shape::Accent:
            return { g_accentSize, g_accentSize };
        case Shape::Pill:
            return { hasMenu() ? g_pillWidth : g_buttonSize, g_buttonSize };
        case Shape::Circle:
        case Shape::Segment:
            break;
    }
    return { g_buttonSize, g_buttonSize };
}

QSize ChromeButton::minimumSizeHint() const
{
    return sizeHint();
}

bool ChromeButton::hasMenu() const
{
    // QToolButton::menu() ignores the default action's menu, but that menu still opens on click
    return menu() != nullptr || (defaultAction() != nullptr && defaultAction()->menu() != nullptr);
}

void ChromeButton::paintEvent([[maybe_unused]] QPaintEvent* event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QPalette& pal = palette();
    const bool hovered = isEnabled() && underMouse();
    const bool pressed = isDown();
    if (!isEnabled()) {
        painter.setOpacity(0.4);
    }

    const QRectF bounds = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QPainterPath shape;
    QColor iconColor = pal.color(QPalette::ButtonText);

    switch (m_shape) {
        case Shape::Circle:
        case Shape::Pill: {
            shape.addRoundedRect(bounds, bounds.height() / 2.0, bounds.height() / 2.0);
            painter.fillPath(shape, Chrome::overlay(pal, g_fill));
            if (pressed || hovered) {
                painter.fillPath(shape, Chrome::overlay(pal, pressed ? 0.10 : 0.05));
            }
            painter.setPen(QPen(Chrome::overlay(pal, g_hairline), 1.0));
            painter.drawPath(shape);
            break;
        }
        case Shape::Segment: {
            shape.addEllipse(bounds.adjusted(2, 2, -2, -2));
            if (pressed || hovered || isChecked()) {
                painter.fillPath(shape, Chrome::overlay(pal, pressed ? 0.14 : 0.08));
            }
            if (isChecked()) {
                iconColor = pal.color(QPalette::Highlight);
            }
            break;
        }
        case Shape::Accent: {
            shape.addEllipse(bounds);
            QColor fill = pal.color(QPalette::Highlight);
            if (pressed) {
                fill = fill.darker(112);
            } else if (hovered) {
                fill = fill.lighter(108);
            }
            painter.fillPath(shape, fill);
            iconColor = pal.color(QPalette::HighlightedText);
            break;
        }
    }

    QRect iconRect(0, 0, iconSize().width(), iconSize().height());
    const bool showChevron = m_shape == Shape::Pill && hasMenu();
    if (showChevron) {
        iconRect.moveCenter(QPoint(17, height() / 2));
        Chrome::paintChevron(&painter, QPointF(width() - 13.5, height() / 2.0 + 0.5), 7.0, Chrome::overlay(pal, 0.75));
    } else {
        iconRect.moveCenter(rect().center());
    }
    switch (m_glyph) {
        case Glyph::None:
            Chrome::paintIcon(&painter, icon(), iconRect, iconColor);
            break;
        case Glyph::More: {
            // the glyphs are scaled to the button size
            const qreal k = qMin(width(), height()) / static_cast<qreal>(g_buttonSize);
            painter.setPen(Qt::NoPen);
            painter.setBrush(iconColor);
            const QPointF center = QRectF(rect()).center();
            for (int i = -1; i <= 1; ++i) {
                painter.drawEllipse(center + QPointF(i * 5.0 * k, 0), 1.6 * k, 1.6 * k);
            }
            break;
        }
        case Glyph::Stop: {
            const qreal k = qMin(width(), height()) / static_cast<qreal>(g_buttonSize);
            if (hovered) {
                iconColor = Chrome::dangerColor(pal);
            }
            QPen pen(iconColor, 1.75 * k);
            pen.setCapStyle(Qt::RoundCap);
            pen.setJoinStyle(Qt::RoundJoin);
            painter.setPen(pen);
            painter.setBrush(Qt::NoBrush);
            QRectF glyphRect(0, 0, 16 * k, 16 * k);
            glyphRect.moveCenter(QRectF(rect()).center());
            painter.drawPath(Chrome::hexagonPath(glyphRect, 2.5 * k));
            const QPointF center = glyphRect.center();
            const qreal cross = 2.6 * k;
            painter.drawLine(center + QPointF(-cross, -cross), center + QPointF(cross, cross));
            painter.drawLine(center + QPointF(-cross, cross), center + QPointF(cross, -cross));
            break;
        }
    }

    if (hasFocus() && window()->testAttribute(Qt::WA_KeyboardFocusChange)) {
        painter.setPen(QPen(pal.color(QPalette::Highlight), 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(shape);
    }
}

ChromeCapsule::ChromeCapsule(QWidget* parent) : QWidget(parent)
{
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(1, 0, 1, 0);
    layout->setSpacing(0);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void ChromeCapsule::addButton(ChromeButton* button)
{
    layout()->addWidget(button);
    m_buttons.append(button);
    connect(button, &ChromeButton::visibilityChanged, this, &ChromeCapsule::updateVisibility);
    updateVisibility();
}

void ChromeCapsule::updateVisibility()
{
    const bool anyVisible =
        std::any_of(m_buttons.cbegin(), m_buttons.cend(), [](const ChromeButton* button) { return !button->isHidden(); });
    setVisible(anyVisible);
}

void ChromeCapsule::paintEvent([[maybe_unused]] QPaintEvent* event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF bounds = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QPainterPath shape;
    shape.addRoundedRect(bounds, bounds.height() / 2.0, bounds.height() / 2.0);
    painter.fillPath(shape, Chrome::overlay(palette(), g_capsuleFill));
    painter.setPen(QPen(Chrome::overlay(palette(), g_hairline), 1.0));
    painter.drawPath(shape);
}
