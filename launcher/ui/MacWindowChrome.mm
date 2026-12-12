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
#include <QuartzCore/QuartzCore.h>
#include <objc/message.h>

#if defined(__MAC_26_0) && __MAC_OS_X_VERSION_MAX_ALLOWED >= __MAC_26_0
#define PRISM_HAS_GLASS_SDK 1
#endif

namespace {
NSWindow* nativeWindow(QWidget* window) {
    auto* view = reinterpret_cast<NSView*>(window->winId());
    return view != nil ? view.window : nil;
}

NSString* const g_glassIdentifier = @"org.prismlauncher.glassBackground";

/// The glass is a sibling of the content view in the window's frame view, right below it. The content view is Qt's own
/// view, and anything inside it would cover what Qt draws.
NSView* findGlass(NSWindow* window)
{
    for (NSView* view in window.contentView.superview.subviews) {
        if ([view.identifier isEqualToString:g_glassIdentifier]) {
            return view;
        }
    }
    return nil;
}

/// AppKit only rounds the corners of opaque windows, so a see-through one has to cut its content and glass to the frame.
CGFloat frameCornerRadius(NSWindow* window)
{
    if ((window.styleMask & NSWindowStyleMaskFullScreen) != 0) {
        return 0;
    }
    // the frame's radius is private and differs between macOS releases
    SEL selector = NSSelectorFromString(@"_cornerRadius");
    if ([window respondsToSelector:selector]) {
        return reinterpret_cast<CGFloat (*)(id, SEL)>(objc_msgSend)(window, selector);
    }
    return 16;
}

void setContentCornerRadius(NSWindow* window, CGFloat radius)
{
    CALayer* layer = window.contentView.layer;
    layer.cornerCurve = kCACornerCurveContinuous;
    layer.cornerRadius = radius;
    layer.masksToBounds = radius > 0;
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

bool MacWindowChrome::supportsGlassBackground()
{
#ifdef PRISM_HAS_GLASS_SDK
    if (@available(macOS 26.0, *)) {
        return true;
    }
#endif
    return false;
}

// a launcher built against an SDK older than macOS 26 never shows glass and ignores both
void MacWindowChrome::setGlassBackground(QWidget* window, [[maybe_unused]] bool enabled, [[maybe_unused]] const QColor& tint)
{
    NSWindow* nsWindow = nativeWindow(window);
    if (nsWindow == nil) {
        return;
    }
#ifdef PRISM_HAS_GLASS_SDK
    if (@available(macOS 26.0, *)) {
        if (enabled) {
            auto* glass = static_cast<NSGlassEffectView*>(findGlass(nsWindow));
            if (glass == nil) {
                NSView* content = nsWindow.contentView;
                glass = [[NSGlassEffectView alloc] initWithFrame:content.frame];
                glass.identifier = g_glassIdentifier;
                glass.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
                [content.superview addSubview:glass positioned:NSWindowBelow relativeTo:content];
                [glass release];
            }
            const CGFloat radius = frameCornerRadius(nsWindow);
            glass.cornerRadius = radius;
            glass.tintColor = [NSColor colorWithSRGBRed:tint.redF() green:tint.greenF() blue:tint.blueF() alpha:tint.alphaF()];
            setContentCornerRadius(nsWindow, radius);
            // an opaque window isn't composited with what is behind it, so the glass would have nothing to refract
            nsWindow.opaque = NO;
            nsWindow.backgroundColor = NSColor.clearColor;
            [nsWindow invalidateShadow];
            return;
        }
    }
#endif
    // Qt made the window see-through for its translucent background, but without glass the content covers all of it
    [findGlass(nsWindow) removeFromSuperview];
    setContentCornerRadius(nsWindow, 0);
    nsWindow.opaque = YES;
    [nsWindow invalidateShadow];
}

bool MacWindowChrome::hasGlassBackground(NSWindow* window)
{
    return findGlass(window) != nil;
}
