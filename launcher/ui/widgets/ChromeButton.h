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

#pragma once

#include <QIcon>
#include <QPainterPath>
#include <QToolButton>
#include <QWidget>

class QAction;
class QMenu;

/// These helpers paint the main window chrome. All colors come from the palette, so they match any widget theme.
/// Highlight is the accent color, and HighlightedText is the color of text on top of it.
namespace Chrome {
/// Returns a rounded, pointy-top hexagon that fits into rect.
QPainterPath hexagonPath(const QRectF& rect, qreal cornerRadius);
/// Returns the palette's text color with the given alpha. Hover, pressed and hairline overlays use it.
QColor overlay(const QPalette& palette, qreal alpha);
bool isDark(const QPalette& palette);
QColor dangerColor(const QPalette& palette);
/// Paints the icon into rect. Monochrome icons are recolored to color, and multi-colored icons are painted as they are.
void paintIcon(QPainter* painter, const QIcon& icon, const QRect& rect, const QColor& color, QIcon::Mode mode = QIcon::Normal);
/// Paints a small downward chevron centered at center.
void paintChevron(QPainter* painter, const QPointF& center, qreal size, const QColor& color);
/// Makes menu open a few points away from anchor instead of right against its edge.
void keepMenuApart(QWidget* anchor, QMenu* menu);
}  // namespace Chrome

/// The main window header uses this button. It can be a circle, a pill, a segment inside a ChromeCapsule, or the filled
/// accent circle for the primary action. A pill shows a chevron next to its icon when it has a menu.
class ChromeButton : public QToolButton {
    Q_OBJECT
   public:
    enum class Shape { Circle, Pill, Segment, Accent };
    /// A vector glyph to paint instead of the icon. Controls without a themed icon use it.
    enum class Glyph { None, More, Stop };

    explicit ChromeButton(Shape shape, QWidget* parent = nullptr);

    /// Mirrors the action like setDefaultAction() and also follows its visibility.
    void bindAction(QAction* action);
    /// Works like setMenu(), but the menu opens a little below the button instead of touching it.
    void setPopupMenu(QMenu* menu);
    void setGlyph(Glyph glyph);

    QSize sizeHint() const override;
    /// Returns true when clicking opens a menu. The menu can be our own or the default action's.
    bool hasMenu() const;
    QSize minimumSizeHint() const override;

   signals:
    void visibilityChanged();

   protected:
    void paintEvent(QPaintEvent* event) override;

   private:
    Shape m_shape;
    Glyph m_glyph = Glyph::None;
};

/// A pill-shaped container for Segment buttons. It hides itself when none of them is visible.
class ChromeCapsule : public QWidget {
    Q_OBJECT
   public:
    explicit ChromeCapsule(QWidget* parent = nullptr);

    void addButton(ChromeButton* button);

   protected:
    void paintEvent(QPaintEvent* event) override;

   private:
    void updateVisibility();
    QList<ChromeButton*> m_buttons;
};
