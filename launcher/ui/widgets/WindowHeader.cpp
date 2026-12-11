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

#include "WindowHeader.h"

#include <QHBoxLayout>
#include <QMouseEvent>
#include <QWindow>

#include "ui/MacWindowChrome.h"

namespace {
constexpr int g_headerHeight = 44;
}  // namespace

WindowHeader::WindowHeader(QWidget* parent) : QWidget(parent), m_layout(new QHBoxLayout(this))
{
    setObjectName(QStringLiteral("mainHeader"));
    setFixedHeight(g_headerHeight);
    m_layout->setContentsMargins(16, 0, 6, 0);
    m_layout->setSpacing(6);
}

void WindowHeader::actAsTitleBar(const QRect& windowControls)
{
    m_titleBar = true;
    // the header is centered on the traffic lights and is a little taller than the title bar
    constexpr int extraBelow = 4;
    const int centerY = qRound(windowControls.top() + windowControls.height() / 2.0);
    setFixedHeight(2 * centerY + extraBelow);
    const QMargins margins = m_layout->contentsMargins();
    m_layout->setContentsMargins(windowControls.right() + 1 + 14, 0, margins.right(), extraBelow);
}

void WindowHeader::mousePressEvent(QMouseEvent* event)
{
    // this only runs for clicks on empty areas, because the buttons handle their own clicks
    if (m_titleBar && event->button() == Qt::LeftButton && window()->windowHandle() != nullptr) {
        window()->windowHandle()->startSystemMove();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void WindowHeader::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (m_titleBar && event->button() == Qt::LeftButton) {
        MacWindowChrome::performTitleBarDoubleClick(window());
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}
