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

#include <QMap>
#include <QWidget>

class QAction;
class QGridLayout;
class QHBoxLayout;
class QLabel;
class QMenu;
class QSpacerItem;
class QVBoxLayout;
class ChromeButton;
class EditableLabel;
class HexPlayButton;
class ActionTile;
class InstanceIconButton;

/// The right-hand panel of the main window. It shows the selected instance's icon and name, the launch controls, a grid
/// of instance actions and the play time details. You can drag its left edge to resize it, and its content scales with
/// it. Double-clicking the edge restores the default width.
class InstanceSidebar : public QWidget {
    Q_OBJECT
   public:
    static constexpr int defaultWidth = 174;
    static constexpr int maximumWidth = 300;

    explicit InstanceSidebar(QWidget* parent = nullptr);

    void setLaunchActions(QAction* launch, QAction* kill, QAction* changeIcon);
    void setMoreMenu(QMenu* menu);
    void addTile(QAction* action, bool destructive = false);
    void setTileLabel(QAction* action, const QString& label);
    void setMoreToolTip(const QString& toolTip);
    /// Reserves space at the top. The main window uses it for the title bar drawn over the content.
    void setTopInset(int inset);
    /// The width is clamped to [defaultWidth, maximumWidth].
    void setPanelWidth(int width);

    void setInstanceIcon(const QIcon& icon);
    void setInstanceName(const QString& name, bool editable);
    /// The first line is emphasized and the rest are secondary.
    void setDetails(const QStringList& lines);
    void setRunning(bool running);
    /// With a glass background, the panel lets the window's glass show through instead of painting its own color.
    void setGlassBackground(bool glass);

   signals:
    void nameEdited(const QString& name);
    /// Emitted when the user finished resizing the panel.
    void panelWidthChanged(int width);

   protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

   private:
    void updateDetailsLabel();
    /// Sizes the icon, name, controls and tiles for the given zoom factor. The factor is 1 at the default width.
    void applyScale(qreal scale);
    bool onResizeEdge(const QPoint& pos) const;
    /// Returns the widest the panel can get while leaving enough room for the instance grid.
    int widthLimit() const;

    QVBoxLayout* m_layout = nullptr;
    InstanceIconButton* m_iconButton = nullptr;
    EditableLabel* m_nameLabel = nullptr;
    QSpacerItem* m_nameGap = nullptr;
    QHBoxLayout* m_controls = nullptr;
    ChromeButton* m_moreButton = nullptr;
    HexPlayButton* m_playButton = nullptr;
    ChromeButton* m_killButton = nullptr;
    QSpacerItem* m_controlsGap = nullptr;
    QGridLayout* m_tileGrid = nullptr;
    QMap<QAction*, ActionTile*> m_tiles;
    QLabel* m_detailsLabel = nullptr;
    qreal m_scale = 0;  // 0 means no scale has been applied yet
    QStringList m_details;
    bool m_glassBackground = false;
    bool m_resizing = false;
    qreal m_resizeStartX = 0;
    int m_resizeStartWidth = 0;
};
