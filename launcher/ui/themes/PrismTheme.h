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

#include <QColor>

#include "FusionTheme.h"
#include "HintOverrideProxyStyle.h"

/// Holds the colors of one Prism theme variant.
struct PrismTokens {
    bool dark;
    QString assetDir;  ///< resource directory with the variant's QSS images

    QColor window;
    QColor base;
    QColor alternateBase;
    QColor surface;
    QColor surfaceHover;
    QColor surfacePressed;
    QColor border;
    QColor borderSubtle;
    QColor text;
    QColor textMuted;
    QColor textFaint;
    QColor accent;
    QColor accentHover;
    QColor accentPressed;
    QColor onAccent;
    QColor accentText;
    QColor danger;
    QColor warning;
    QColor tooltipBase;
    QColor tooltipText;
    QColor tooltipBorder;

    QColor tabTrack;     ///< segmented tab bar track
    QColor tabSelected;  ///< selected segment
    QColor knob;         ///< slider handle
    QColor knobBorder;
    QColor logLauncher;  ///< launcher messages in the log view

    static const PrismTokens& darkTokens();
    static const PrismTokens& lightTokens();
};

/// The Prism themes use this style. It makes popups translucent for rounded QSS corners and adjusts a few metrics.
class PrismStyle : public HintOverrideProxyStyle {
    Q_OBJECT
   public:
    explicit PrismStyle(QStyle* style);

    int styleHint(StyleHint hint,
                  const QStyleOption* option = nullptr,
                  const QWidget* widget = nullptr,
                  QStyleHintReturn* returnData = nullptr) const override;

    int pixelMetric(PixelMetric metric, const QStyleOption* option = nullptr, const QWidget* widget = nullptr) const override;
    QRect subElementRect(SubElement element, const QStyleOption* option, const QWidget* widget = nullptr) const override;
    void polish(QWidget* widget) override;
    void unpolish(QWidget* widget) override;
    using HintOverrideProxyStyle::polish;
    using HintOverrideProxyStyle::unpolish;

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
};

class PrismTheme : public FusionTheme {
   public:
    explicit PrismTheme(bool dark);
    ~PrismTheme() override = default;

    QStyle* createStyle() override;
    QString id() override;
    QString name() override;
    QString tooltip() override;
    bool hasStyleSheet() override;
    QString appStyleSheet() override;
    QPalette colorScheme() override;
    double fadeAmount() override;
    QColor fadeColor() override;
    LogColors logColorScheme() override;
    bool wantsGlassBackground() override;

   private:
    const PrismTokens& m_tokens;
};
