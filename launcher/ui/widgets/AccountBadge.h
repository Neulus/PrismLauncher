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

#include <QImage>
#include <QPixmap>
#include <QWidget>

class QMenu;
class QVariantAnimation;

/// Shows the active account in the corner of the instance view. A 3D bust rendered from the player's skin sits above a
/// pill with the profile name. Clicking it opens the accounts menu.
class AccountBadge : public QWidget {
    Q_OBJECT
   public:
    explicit AccountBadge(QWidget* parent = nullptr);

    /// skin is null for offline accounts and when there is no account. The badge then shows a neutral mannequin.
    void setAccount(const QString& name, const QImage& skin, bool slim);
    void setMenu(QMenu* menu);

    QSize sizeHint() const override;

    /// Renders the head and shoulders of a Minecraft skin into an image of the given logical size. The model is turned
    /// slightly to the side.
    static QImage renderBust(const QImage& skin, bool slim, const QSize& size, qreal devicePixelRatio, const QPalette& palette);

   protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void changeEvent(QEvent* event) override;

   private:
    void openMenu();
    void invalidateBust();
    QRectF pillRect() const;

    QString m_name;
    QImage m_skin;
    bool m_slim = false;
    QPixmap m_bust;
    QMenu* m_menu = nullptr;
    QVariantAnimation* m_hover;
};
