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

#include "MacWindowChrome.h"

#include <QWidget>

#include <AppKit/AppKit.h>

namespace {
NSWindow* nativeWindow(QWidget* window) {
    auto* view = reinterpret_cast<NSView*>(window->winId());
    return view != nil ? view.window : nil;
}
}  // namespace

QRect MacWindowChrome::extendContentIntoTitleBar(QWidget* window) {
    window->setAttribute(Qt::WA_ContentsMarginsRespectsSafeArea, false);
    window->setWindowFlag(Qt::ExpandedClientAreaHint, true);
    window->setWindowFlag(Qt::NoTitleBarBackgroundHint, true);

    NSWindow* nsWindow = nativeWindow(window);
    if (nsWindow == nil) {
        return {};
    }
    nsWindow.titleVisibility = NSWindowTitleHidden;
    // with an empty unified toolbar, the title bar is as tall as a toolbar row and has room around the traffic lights
    NSToolbar* toolbar = [[NSToolbar alloc] initWithIdentifier:@"org.prismlauncher.MainWindow"];
    nsWindow.toolbar = toolbar;
    [toolbar release];
    nsWindow.toolbarStyle = NSWindowToolbarStyleUnified;
    [nsWindow layoutIfNeeded];

    NSButton* closeButton = [nsWindow standardWindowButton:NSWindowCloseButton];
    NSButton* zoomButton = [nsWindow standardWindowButton:NSWindowZoomButton];
    if (closeButton == nil || zoomButton == nil) {
        return {};
    }
    // AppKit window coordinates start at the bottom left, and Qt's start at the top left
    const NSRect lights = NSUnionRect([closeButton convertRect:closeButton.bounds toView:nil], [zoomButton convertRect:zoomButton.bounds
                                                                                                                toView:nil]);
    const CGFloat windowHeight = nsWindow.frame.size.height;
    return QRectF(NSMinX(lights), windowHeight - NSMaxY(lights), NSWidth(lights), NSHeight(lights)).toAlignedRect();
}

void MacWindowChrome::performTitleBarDoubleClick(QWidget* window) {
    NSWindow* nsWindow = nativeWindow(window);
    if (nsWindow == nil) {
        return;
    }
    NSString* action = [[NSUserDefaults standardUserDefaults] stringForKey:@"AppleActionOnDoubleClick"];
    if ([action isEqualToString:@"None"]) {
        return;
    }
    if ([action isEqualToString:@"Minimize"]) {
        [nsWindow performMiniaturize:nil];
    } else {
        [nsWindow performZoom:nil];
    }
}
