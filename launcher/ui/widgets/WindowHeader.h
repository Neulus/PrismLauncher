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

#include <QWidget>

class QHBoxLayout;

/// The main window's top bar. On macOS, the window content extends under the title bar, so the header also works as the
/// title bar: you can drag an empty area to move the window and double-click it to zoom.
class WindowHeader : public QWidget {
    Q_OBJECT
   public:
    explicit WindowHeader(QWidget* parent = nullptr);

    QHBoxLayout* contentLayout() const { return m_layout; }

    /// Turns the header into the window's title bar. Our controls are lined up with the window controls and placed after them.
    void actAsTitleBar(const QRect& windowControls);
    bool isTitleBar() const { return m_titleBar; }

   protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

   private:
    QHBoxLayout* m_layout;
    bool m_titleBar = false;
};
