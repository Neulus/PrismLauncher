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

#include <QRect>
#include <QtGlobal>

class QWidget;

/// Lets a top-level window draw its own title bar on macOS. The functions do nothing on other platforms.
namespace MacWindowChrome {
#ifdef Q_OS_MACOS
/// Extends the content of a not yet shown top-level window under a transparent title bar as tall as a toolbar row.
/// Returns the traffic lights' rectangle in window coordinates and points. If the window keeps its regular title bar,
/// the rectangle is empty.
QRect extendContentIntoTitleBar(QWidget* window);
/// Does what double-clicking a title bar does. Whether that zooms or minimizes the window depends on the user's settings.
void performTitleBarDoubleClick(QWidget* window);
#else
inline QRect extendContentIntoTitleBar(QWidget* /*window*/)
{
    return {};
}
inline void performTitleBarDoubleClick(QWidget* /*window*/) {}
#endif
}  // namespace MacWindowChrome
