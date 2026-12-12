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

#include "PrismTheme.h"

#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QAction>
#include <QComboBox>
#include <QDebug>
#include <QEvent>
#include <QGroupBox>
#include <QHash>
#include <QMenu>
#include <QObject>
#include <QRegularExpression>
#include <QStyleFactory>
#include <QTabBar>

#include <algorithm>

#include "rainbow.h"

namespace {

PrismTokens makeTokens(bool dark)
{
    PrismTokens t;
    t.dark = dark;
    if (dark) {
        t.assetDir = QStringLiteral(":/prism-theme/dark");
        t.window = QColor("#222222");
        t.base = QColor("#1B1B1B");
        t.alternateBase = QColor("#262626");
        t.surface = QColor("#323232");
        t.surfaceHover = QColor("#3A3A3A");
        t.surfacePressed = QColor("#2A2A2A");
        t.border = QColor("#3C3C3C");
        t.borderSubtle = QColor("#2E2E2E");
        t.text = QColor("#F2F2F2");
        t.textMuted = QColor("#A3A3A3");
        t.textFaint = QColor("#707070");
        t.accent = QColor("#96DB5B");
        t.accentHover = QColor("#A4E46E");
        t.accentPressed = QColor("#84C94A");
        t.onAccent = QColor("#0E1A08");
        t.accentText = QColor("#A4E46E");
        t.danger = QColor("#FF6B6B");
        t.warning = QColor("#F5B841");
        t.tooltipBase = QColor("#323232");
        t.tooltipText = QColor("#F2F2F2");
        t.tooltipBorder = QColor("#3C3C3C");
        t.tabTrack = t.surface;
        t.tabSelected = t.surfaceHover;
        t.knob = t.text;
        t.knobBorder = t.text;
        t.logLauncher = QColor("#C3A6FF");
    } else {
        t.assetDir = QStringLiteral(":/prism-theme/light");
        t.window = QColor("#F5F5F7");
        t.base = QColor("#FFFFFF");
        t.alternateBase = QColor("#F4F4F6");
        t.surface = QColor("#FFFFFF");
        t.surfaceHover = QColor("#F0F0F3");
        t.surfacePressed = QColor("#E6E6EA");
        t.border = QColor("#D6D6DC");
        t.borderSubtle = QColor("#E4E4E8");
        t.text = QColor("#1C1C1E");
        t.textMuted = QColor("#6C6C72");
        t.textFaint = QColor("#9A9AA0");
        t.accent = QColor("#6CC23A");
        t.accentHover = QColor("#7BCF49");
        t.accentPressed = QColor("#5AAE2B");
        t.onAccent = QColor("#0E1A08");
        t.accentText = QColor("#3F8F1C");
        t.danger = QColor("#D93C3C");
        t.warning = QColor("#C98A00");
        t.tooltipBase = QColor("#2C2C30");
        t.tooltipText = QColor("#F2F2F3");
        t.tooltipBorder = QColor("#2C2C30");
        t.tabTrack = t.surfacePressed;
        t.tabSelected = t.surface;
        t.knob = t.surface;
        t.knobBorder = t.border;
        t.logLauncher = QColor("#7B4FD6");
    }
    return t;
}

QString rgba(const QColor& color, int alpha)
{
    return QStringLiteral("rgba(%1, %2, %3, %4)").arg(color.red()).arg(color.green()).arg(color.blue()).arg(alpha);
}

// Both variants share this template. buildStyleSheet() fills in the @name@ placeholders from PrismTokens.
// The template is split into several literals because MSVC limits the size of a single string literal.
const char* const styleSheetTemplate = R"qss(
/* ---------- Buttons ---------- */
QPushButton {
    background-color: @surface@;
    color: @text@;
    border: 1px solid @border@;
    border-radius: 8px;
    padding: 0px 14px;
    min-height: 30px;
}
QPushButton:hover {
    background-color: @surfaceHover@;
}
QPushButton:pressed {
    background-color: @surfacePressed@;
}
QPushButton:checked {
    background-color: @selection@;
    border-color: @accent@;
}
QPushButton:disabled {
    background-color: @window@;
    color: @textFaint@;
    border-color: @borderSubtle@;
}
QPushButton:default, QPushButton[accent="true"] {
    background-color: @accent@;
    color: @onAccent@;
    border-color: @accent@;
}
QPushButton:default:hover, QPushButton[accent="true"]:hover {
    background-color: @accentHover@;
    border-color: @accentHover@;
}
QPushButton:default:pressed, QPushButton[accent="true"]:pressed {
    background-color: @accentPressed@;
    border-color: @accentPressed@;
}
QPushButton:default:disabled, QPushButton[accent="true"]:disabled {
    background-color: @accentDisabled@;
    color: @onAccentDisabled@;
    border-color: @accentDisabled@;
}
QPushButton:flat {
    background-color: transparent;
    border-color: transparent;
}
QPushButton:flat:hover {
    background-color: @surfaceHover@;
}
QPushButton:flat:pressed {
    background-color: @surfacePressed@;
}
QPushButton::menu-indicator {
    image: url(@assets@/chevron-down.svg);
    subcontrol-origin: padding;
    subcontrol-position: right center;
    width: 12px;
    height: 12px;
}
QDialogButtonBox QPushButton {
    min-width: 72px;
}

/* ---------- Tool buttons (auto-raise and toolbar only) ---------- */
QToolButton[autoRaise="true"], QToolBar QToolButton {
    background-color: transparent;
    color: @text@;
    border: 1px solid transparent;
    border-radius: 8px;
    padding: 4px;
}
QToolButton[autoRaise="true"]:hover, QToolBar QToolButton:hover {
    background-color: @surfaceHover@;
}
QToolButton[autoRaise="true"]:pressed, QToolBar QToolButton:pressed {
    background-color: @surfacePressed@;
}
QToolButton[autoRaise="true"]:checked, QToolBar QToolButton:checked {
    background-color: @selection@;
}
QToolButton[autoRaise="true"]:disabled, QToolBar QToolButton:disabled {
    color: @textFaint@;
}
QToolButton[autoRaise="true"]::menu-button, QToolBar QToolButton::menu-button {
    border: none;
    background-color: transparent;
    width: 16px;
}
QToolButton[autoRaise="true"][popupMode="1"], QToolButton[autoRaise="true"][popupMode="MenuButtonPopup"],
QToolBar QToolButton[popupMode="1"], QToolBar QToolButton[popupMode="MenuButtonPopup"] {
    padding-right: 20px;
}
QToolButton::menu-arrow, QToolButton::menu-indicator {
    image: url(@assets@/chevron-down.svg);
    width: 10px;
    height: 10px;
}

/* Plain tool buttons look like push buttons */
QToolButton[autoRaise="false"] {
    background-color: @surface@;
    color: @text@;
    border: 1px solid @border@;
    border-radius: 10px;
    padding: 4px;
}
QToolButton[autoRaise="false"]:hover {
    background-color: @surfaceHover@;
}
QToolButton[autoRaise="false"]:pressed {
    background-color: @surfacePressed@;
}
QToolButton[autoRaise="false"]:disabled {
    color: @textFaint@;
    border-color: @borderSubtle@;
}

/* The instance window's Launch button uses this. */
QToolButton[accent="true"] {
    background-color: @accent@;
    color: @onAccent@;
    border: 1px solid @accent@;
    border-radius: 8px;
    padding: 0px 14px;
    min-height: 30px;
}
QToolButton[accent="true"][popupMode="1"], QToolButton[accent="true"][popupMode="MenuButtonPopup"] {
    padding-right: 30px;
}
QToolButton[accent="true"]:hover {
    background-color: @accentHover@;
    border-color: @accentHover@;
}
QToolButton[accent="true"]:pressed {
    background-color: @accentPressed@;
    border-color: @accentPressed@;
}
QToolButton[accent="true"]:disabled {
    background-color: @accentDisabled@;
    color: @onAccentDisabled@;
    border-color: @accentDisabled@;
}
QToolButton[accent="true"]::menu-button {
    border: none;
    border-left: 1px solid @accentPressed@;
    border-top-right-radius: 8px;
    border-bottom-right-radius: 8px;
    width: 24px;
}
QToolButton[accent="true"]::menu-arrow, QToolButton[accent="true"]::menu-indicator {
    image: url(@assets@/chevron-down-accent.svg);
    width: 12px;
    height: 12px;
}

/* ---------- Text inputs ---------- */
QLineEdit, QAbstractSpinBox, QComboBox {
    background-color: @base@;
    color: @text@;
    border: 1px solid @border@;
    border-radius: 8px;
    padding: 0px 8px;
    min-height: 30px;
    selection-background-color: @textSelection@;
    selection-color: @text@;
}
QLineEdit:hover, QAbstractSpinBox:hover, QComboBox:hover {
    border-color: @textFaint@;
}
QLineEdit:focus, QAbstractSpinBox:focus, QComboBox:editable:focus, QComboBox:on {
    border-color: @accent@;
}
QLineEdit:disabled, QAbstractSpinBox:disabled, QComboBox:disabled {
    background-color: @window@;
    color: @textFaint@;
    border-color: @borderSubtle@;
}
QLineEdit[readOnly="true"] {
    background-color: @alternateBase@;
}
/* Inline item-view editors must fit the row height */
QAbstractItemView QLineEdit, QAbstractItemView QAbstractSpinBox, QAbstractItemView QComboBox {
    min-height: 0px;
    border-radius: 4px;
}
QComboBox QLineEdit, QAbstractSpinBox QLineEdit {
    background-color: transparent;
    border: none;
    border-radius: 0px;
    padding: 0px;
    min-height: 0px;
}
QTextEdit, QPlainTextEdit {
    background-color: @base@;
    color: @text@;
    border: 1px solid @border@;
    border-radius: 10px;
    padding: 4px;
    selection-background-color: @textSelection@;
    selection-color: @text@;
}
QTextEdit:focus, QPlainTextEdit:focus {
    border-color: @accent@;
}
QTextEdit[frameShape="0"], QTextEdit[frameShape="NoFrame"], QPlainTextEdit[frameShape="0"], QPlainTextEdit[frameShape="NoFrame"] {
    border: none;
    padding: 0px;
    background-color: transparent;
}

/* ---------- Combo box ---------- */
QComboBox {
    padding-right: 28px;
}
QComboBox::drop-down {
    subcontrol-origin: padding;
    subcontrol-position: top right;
    width: 26px;
    border: none;
    background-color: transparent;
}
QComboBox::down-arrow {
    image: url(@assets@/chevron-down.svg);
    width: 12px;
    height: 12px;
}
QComboBox::down-arrow:on {
    image: url(@assets@/chevron-up.svg);
}
QComboBoxPrivateContainer {
    background-color: transparent;
    border: none;
}
QComboBox QAbstractItemView {
    background-color: @surface@;
    color: @text@;
    border: 1px solid @border@;
    border-radius: 10px;
    padding: 4px;
    outline: 0px;
    selection-background-color: @selection@;
    selection-color: @text@;
}
QComboBox QAbstractItemView::item {
    min-height: 28px;
    padding: 0px 8px;
    /* the view's padding doesn't apply to the popup list */
    margin: 1px 4px;
    border-radius: 6px;
}
QComboBox QAbstractItemView::item:hover {
    background-color: @surfaceHover@;
    color: @text@;
}
QComboBox QAbstractItemView::item:selected {
    background-color: @selection@;
    color: @text@;
}

)qss"
                                       R"qss(
/* ---------- Spin boxes ---------- */
/* PrismStyle::subElementRect adds the editor's left inset. */
QAbstractSpinBox {
    padding-left: 0px;
    padding-right: 24px;
}
QAbstractSpinBox::up-button, QAbstractSpinBox::down-button {
    subcontrol-origin: padding;
    width: 22px;
    border: none;
    background-color: transparent;
}
QAbstractSpinBox::up-button {
    subcontrol-position: top right;
    border-top-right-radius: 7px;
}
QAbstractSpinBox::down-button {
    subcontrol-position: bottom right;
    border-bottom-right-radius: 7px;
}
QAbstractSpinBox::up-button:hover, QAbstractSpinBox::down-button:hover {
    background-color: @surfaceHover@;
}
QAbstractSpinBox::up-button:pressed, QAbstractSpinBox::down-button:pressed {
    background-color: @surfacePressed@;
}
QAbstractSpinBox::up-arrow {
    image: url(@assets@/chevron-up.svg);
    width: 10px;
    height: 10px;
}
QAbstractSpinBox::down-arrow {
    image: url(@assets@/chevron-down.svg);
    width: 10px;
    height: 10px;
}

/* ---------- Check boxes and radio buttons ---------- */
QCheckBox, QRadioButton {
    spacing: 8px;
}
QCheckBox::indicator, QRadioButton::indicator, QGroupBox::indicator, QAbstractItemView::indicator {
    width: 16px;
    height: 16px;
    background-color: @base@;
    border: 1px solid @textFaint@;
}
QCheckBox::indicator, QGroupBox::indicator, QAbstractItemView::indicator {
    border-radius: 5px;
}
QAbstractItemView::indicator {
    width: 12px;
    height: 12px;
    border-radius: 4px;
}
QRadioButton::indicator {
    border-radius: 9px;
}
QCheckBox::indicator:hover, QRadioButton::indicator:hover, QGroupBox::indicator:hover, QAbstractItemView::indicator:hover {
    border-color: @textMuted@;
}
QCheckBox::indicator:checked, QGroupBox::indicator:checked, QAbstractItemView::indicator:checked {
    background-color: @accent@;
    border-color: @accent@;
    image: url(@assets@/check.svg);
}
QCheckBox::indicator:indeterminate, QAbstractItemView::indicator:indeterminate {
    background-color: @accent@;
    border-color: @accent@;
    image: url(@assets@/indeterminate.svg);
}
QRadioButton::indicator:checked {
    background-color: @accent@;
    border-color: @accent@;
    image: url(@assets@/radio-dot.svg);
}
QCheckBox::indicator:checked:hover, QCheckBox::indicator:indeterminate:hover, QRadioButton::indicator:checked:hover,
QGroupBox::indicator:checked:hover, QAbstractItemView::indicator:checked:hover {
    background-color: @accentHover@;
    border-color: @accentHover@;
}
QCheckBox::indicator:disabled, QRadioButton::indicator:disabled, QGroupBox::indicator:disabled, QAbstractItemView::indicator:disabled {
    background-color: @window@;
    border-color: @borderSubtle@;
}
QCheckBox::indicator:checked:disabled, QCheckBox::indicator:indeterminate:disabled, QRadioButton::indicator:checked:disabled,
QGroupBox::indicator:checked:disabled, QAbstractItemView::indicator:checked:disabled {
    background-color: @accentDisabled@;
    border-color: @accentDisabled@;
}

/* ---------- Group boxes (cards) ---------- */
QGroupBox {
    background-color: @alternateBase@;
    border: 1px solid @borderSubtle@;
    border-radius: 10px;
    margin-top: 1.8em;
    padding: 8px;
}
/* PrismStyle::polish sets this property because attribute selectors never match a null title. */
QGroupBox[prismUntitled="true"] {
    margin-top: 0px;
}
QGroupBox::title {
    subcontrol-origin: margin;
    subcontrol-position: top left;
    left: 6px;
    /* The top padding leaves room for the border of a checkable group's indicator. */
    padding: 2px 4px 4px 4px;
    color: @textMuted@;
}
QGroupBox[flat="true"] {
    background-color: transparent;
    border: none;
    border-top: 1px solid @borderSubtle@;
    border-radius: 0px;
}

/* ---------- Tabs (segmented control) ---------- */
QTabWidget::tab-bar {
    alignment: center;
}
/* The pane has no frame because most pages draw their own. */
QTabWidget::pane {
    background-color: transparent;
    border: none;
    padding: 8px 0px 0px 0px;
}
QTabBar {
    background-color: @tabTrack@;
    border-radius: 9px;
}
QTabBar::tab {
    background-color: transparent;
    color: @textMuted@;
    border: none;
    border-radius: 7px;
    padding: 5px 14px;
    margin: 2px;
}
QTabBar::tab:hover {
    color: @text@;
}
QTabBar::tab:selected {
    background-color: @tabSelected@;
    color: @text@;
}
QTabBar::tab:disabled {
    color: @textFaint@;
}

/* ---------- Item views ---------- */
QListView, QTreeView, QTableView {
    background-color: @base@;
    alternate-background-color: @alternateBase@;
    color: @text@;
    border: 1px solid @borderSubtle@;
    border-radius: 10px;
    padding: 3px;
    outline: 0px;
    selection-background-color: @selection@;
    selection-color: @text@;
    show-decoration-selected: 1;
}
QListView[frameShape="0"], QListView[frameShape="NoFrame"], QTreeView[frameShape="0"], QTreeView[frameShape="NoFrame"],
QTableView[frameShape="0"], QTableView[frameShape="NoFrame"] {
    border: none;
    padding: 0px;
}
QListView::item {
    border-radius: 6px;
}
QListView::item:hover, QTreeView::item:hover, QTableView::item:hover {
    background-color: @surfaceHover@;
}
QListView::item:selected, QTreeView::item:selected, QTableView::item:selected {
    background-color: @selection@;
    color: @text@;
}
QListView::item:selected:hover, QTreeView::item:selected:hover, QTableView::item:selected:hover {
    background-color: @selectionHover@;
}
QTreeView::branch {
    background-color: transparent;
}
QTreeView::branch:selected {
    background-color: @selection@;
}
QTreeView::branch:closed:has-children {
    border-image: none;
    image: url(@assets@/chevron-right.svg);
}
QTreeView::branch:open:has-children {
    border-image: none;
    image: url(@assets@/chevron-down.svg);
}
QTableView {
    gridline-color: @borderSubtle@;
}
QHeaderView {
    background-color: transparent;
    border: none;
}
QHeaderView::section {
    background-color: @base@;
    color: @textMuted@;
    font-weight: 600;
    border: none;
    border-bottom: 1px solid @borderSubtle@;
    padding: 6px 8px;
}
QHeaderView::section:hover {
    color: @text@;
}
QHeaderView::up-arrow {
    image: url(@assets@/chevron-up.svg);
    width: 10px;
    height: 10px;
    subcontrol-position: center right;
    padding-right: 6px;
}
QHeaderView::down-arrow {
    image: url(@assets@/chevron-down.svg);
    width: 10px;
    height: 10px;
    subcontrol-position: center right;
    padding-right: 6px;
}
QTableCornerButton::section {
    background-color: @base@;
    border: none;
}
QAbstractScrollArea::corner {
    background-color: transparent;
}

)qss"
                                       R"qss(
/* ---------- Scroll bars ---------- */
QScrollBar:vertical {
    background-color: transparent;
    width: 10px;
    margin: 0px;
    border: none;
}
QScrollBar:horizontal {
    background-color: transparent;
    height: 10px;
    margin: 0px;
    border: none;
}
QScrollBar::handle:vertical {
    background-color: @textFaint@;
    border-radius: 3px;
    min-height: 32px;
    margin: 2px;
}
QScrollBar::handle:horizontal {
    background-color: @textFaint@;
    border-radius: 3px;
    min-width: 32px;
    margin: 2px;
}
QScrollBar::handle:hover, QScrollBar::handle:pressed {
    background-color: @textMuted@;
}
QScrollBar::add-line, QScrollBar::sub-line {
    width: 0px;
    height: 0px;
    border: none;
    background: none;
}
QScrollBar::add-page, QScrollBar::sub-page {
    background: none;
}

/* ---------- Progress bars and sliders ---------- */
QProgressBar {
    background-color: @base@;
    color: @text@;
    border: 1px solid @borderSubtle@;
    border-radius: 7px;
    text-align: center;
}
QProgressBar::chunk {
    background-color: @accent@;
    border-radius: 6px;
}
QSlider::groove:horizontal {
    height: 4px;
    background-color: @border@;
    border-radius: 2px;
}
QSlider::groove:vertical {
    width: 4px;
    background-color: @border@;
    border-radius: 2px;
}
QSlider::sub-page:horizontal {
    background-color: @accent@;
    border-radius: 2px;
}
QSlider::add-page:vertical {
    background-color: @accent@;
    border-radius: 2px;
}
QSlider::handle:horizontal {
    background-color: @knob@;
    border: 1px solid @knobBorder@;
    width: 14px;
    height: 14px;
    margin: -6px 0px;
    border-radius: 8px;
}
QSlider::handle:vertical {
    background-color: @knob@;
    border: 1px solid @knobBorder@;
    width: 14px;
    height: 14px;
    margin: 0px -6px;
    border-radius: 8px;
}
QSlider::handle:hover {
    border-color: @accent@;
}
QSlider::sub-page:horizontal:disabled, QSlider::add-page:vertical:disabled {
    background-color: @accentDisabled@;
}

/* ---------- Menus ---------- */
QMenu {
    background-color: @surface@;
    color: @text@;
    border: 1px solid @border@;
    border-radius: 12px;
    padding: 6px;
}
QMenu::item {
    background-color: transparent;
    padding: 6px 12px;
    border-radius: 6px;
}
QMenu::item:selected {
    background-color: @surfaceHover@;
    color: @text@;
}
QMenu::item:disabled {
    color: @textFaint@;
}
QMenu::separator {
    height: 1px;
    background-color: @borderSubtle@;
    margin: 5px 6px;
}
QMenu::indicator {
    /* Qt indents the item text by this width and draws the check glyph centered in it. */
    width: 18px;
    height: 14px;
    left: 8px;
}
QMenu::indicator:checked {
    image: url(@assets@/menu-check.svg);
}
QMenu::right-arrow {
    image: url(@assets@/chevron-right.svg);
    width: 12px;
    height: 12px;
}
QMenuBar {
    background-color: transparent;
}
QMenuBar::item {
    background-color: transparent;
    padding: 4px 10px;
    border-radius: 6px;
}
QMenuBar::item:selected {
    background-color: @surfaceHover@;
}
QMenuBar::item:pressed {
    background-color: @surfacePressed@;
}

/* ---------- Tool tips ---------- */
QToolTip {
    background-color: @tooltipBase@;
    color: @tooltipText@;
    border: 1px solid @tooltipBorder@;
    border-radius: 6px;
    padding: 6px;
}

/* ---------- Window chrome ---------- */
QStatusBar {
    background-color: transparent;
}
QStatusBar::item {
    border: none;
}
QSplitter::handle {
    background-color: @borderSubtle@;
}
QSplitter::handle:horizontal {
    width: 1px;
}
QSplitter::handle:vertical {
    height: 1px;
}
QToolBar {
    background-color: transparent;
    border: none;
    spacing: 4px;
    padding: 4px;
}
QToolBar::separator {
    background-color: @borderSubtle@;
    width: 1px;
    height: 1px;
    margin: 6px 4px;
}
QMessageBox QLabel#qt_msgbox_label {
    min-width: 280px;
}

/* ---------- Page navigation (PageContainer) ---------- */
QListView#pageNav {
    background-color: transparent;
    border: none;
    padding: 0px;
}
QListView#pageNav::item {
    color: @text@;
    padding: 0px 8px;
    border-radius: 8px;
}
QListView#pageNav::item:hover {
    background-color: @surface@;
}
QListView#pageNav::item:selected {
    background-color: @selection@;
    color: @text@;
}
QListView#pageNav::item:selected:hover {
    background-color: @selectionHover@;
}
QLabel#pageHeader {
    color: @text@;
}
)qss";

QString buildStyleSheet(const PrismTokens& t)
{
    const QColor accentDisabled = Rainbow::mix(t.accent, t.window, 0.5);
    const QHash<QString, QString> values{
        { "assets", t.assetDir },
        { "window", t.window.name() },
        { "base", t.base.name() },
        { "alternateBase", t.alternateBase.name() },
        { "surface", t.surface.name() },
        { "surfaceHover", t.surfaceHover.name() },
        { "surfacePressed", t.surfacePressed.name() },
        { "border", t.border.name() },
        { "borderSubtle", t.borderSubtle.name() },
        { "text", t.text.name() },
        { "textMuted", t.textMuted.name() },
        { "textFaint", t.textFaint.name() },
        { "accent", t.accent.name() },
        { "accentHover", t.accentHover.name() },
        { "accentPressed", t.accentPressed.name() },
        { "accentDisabled", accentDisabled.name() },
        { "onAccent", t.onAccent.name() },
        { "onAccentDisabled", Rainbow::mix(t.onAccent, accentDisabled, 0.5).name() },
        { "tooltipBase", t.tooltipBase.name() },
        { "tooltipText", t.tooltipText.name() },
        { "tooltipBorder", t.tooltipBorder.name() },
        { "tabTrack", t.tabTrack.name() },
        { "tabSelected", t.tabSelected.name() },
        { "knob", t.knob.name() },
        { "knobBorder", t.knobBorder.name() },
        { "selection", rgba(t.accent, 56) },
        { "selectionHover", rgba(t.accent, 80) },
        { "textSelection", rgba(t.accent, 96) },
    };

    QString styleSheet = QString::fromUtf8(styleSheetTemplate);
    for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
        const QString placeholder = QStringLiteral("@%1@").arg(it.key());
        styleSheet.replace(placeholder, it.value());
    }

    static const QRegularExpression leftover(QStringLiteral("@[A-Za-z0-9_]+@"));
    const auto match = leftover.match(styleSheet);
    if (match.hasMatch()) {
        qWarning() << "PrismTheme: unresolved stylesheet placeholder" << match.captured(0);
    }
    Q_ASSERT_X(!match.hasMatch(), "PrismTheme", "unresolved stylesheet placeholder");
    return styleSheet;
}

constexpr auto translucentMarker = "_prism_translucent";
constexpr auto untitledMarker = "prismUntitled";

bool wantsTranslucentPopup(const QWidget* widget)
{
    return qobject_cast<const QMenu*>(widget) || widget->inherits("QComboBoxPrivateContainer") || widget->inherits("QTipLabel");
}

}  // namespace

const PrismTokens& PrismTokens::darkTokens()
{
    static const PrismTokens tokens = makeTokens(true);
    return tokens;
}

const PrismTokens& PrismTokens::lightTokens()
{
    static const PrismTokens tokens = makeTokens(false);
    return tokens;
}

PrismStyle::PrismStyle(QStyle* style) : HintOverrideProxyStyle(style) {}

int PrismStyle::pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const
{
    switch (metric) {
        case PM_ScrollBarExtent:
            return 10;
        case PM_ToolTipLabelFrameWidth:
            return 6;
        case PM_LayoutHorizontalSpacing:
        case PM_LayoutVerticalSpacing:
            return 8;
        case PM_LayoutLeftMargin:
        case PM_LayoutTopMargin:
        case PM_LayoutRightMargin:
        case PM_LayoutBottomMargin:
            if (widget && widget->isWindow())
                return 16;
            break;
        case PM_SmallIconSize:
            // On macOS, QMenu reserves an icon column even when menu icons are hidden.
            if (const auto* menu = qobject_cast<const QMenu*>(widget)) {
                const auto actions = menu->actions();
                const bool showsIcons = std::any_of(actions.cbegin(), actions.cend(), [](const QAction* action) {
                    return action->isIconVisibleInMenu() && !action->icon().isNull();
                });
                if (!showsIcons)
                    return 0;
            }
            break;
        default:
            break;
    }
    return HintOverrideProxyStyle::pixelMetric(metric, option, widget);
}

QRect PrismStyle::subElementRect(SubElement element, const QStyleOption* option, const QWidget* widget) const
{
    QRect rect = HintOverrideProxyStyle::subElementRect(element, option, widget);
    // Style sheet rules don't apply to the editor inside a spin box, and Qt 6.12.0 also ignores the spin box's left
    // padding when it places the editor.
    if (element == SE_LineEditContents && widget && qobject_cast<const QAbstractSpinBox*>(widget->parentWidget())) {
        constexpr int inset = 8;
        if (option->direction == Qt::RightToLeft)
            rect.setRight(rect.right() - inset);
        else
            rect.setLeft(rect.left() + inset);
    }
    return rect;
}

int PrismStyle::styleHint(StyleHint hint, const QStyleOption* option, const QWidget* widget, QStyleHintReturn* returnData) const
{
#ifdef Q_OS_MACOS
    // macOS doesn't use mnemonics
    if (hint == SH_UnderlineShortcut) {
        return 0;
    }
#endif
    return HintOverrideProxyStyle::styleHint(hint, option, widget, returnData);
}

void PrismStyle::polish(QWidget* widget)
{
    HintOverrideProxyStyle::polish(widget);
    if (!widget)
        return;

    // Popups need a translucent window for rounded QSS corners. The stylesheet paints the panel.
    if (wantsTranslucentPopup(widget) && !widget->testAttribute(Qt::WA_TranslucentBackground)) {
        widget->setAttribute(Qt::WA_TranslucentBackground, true);
        widget->setProperty(translucentMarker, true);
    }

    if (widget->inherits("QComboBoxPrivateContainer"))
        widget->installEventFilter(this);

    // The stylesheet can only paint the tab bar's track when WA_StyledBackground is set.
    if (qobject_cast<QTabBar*>(widget))
        widget->setAttribute(Qt::WA_StyledBackground, true);

    // Item :hover rules only work when the viewport gets hover events.
    if (auto* view = qobject_cast<QAbstractItemView*>(widget))
        view->viewport()->setAttribute(Qt::WA_Hover, true);

    if (auto* box = qobject_cast<QGroupBox*>(widget))
        box->setProperty(untitledMarker, box->title().isEmpty());
}

void PrismStyle::unpolish(QWidget* widget)
{
    if (widget) {
        if (widget->property(translucentMarker).toBool()) {
            widget->setAttribute(Qt::WA_TranslucentBackground, false);
            widget->setProperty(translucentMarker, QVariant());
        }
        if (qobject_cast<QTabBar*>(widget))
            widget->setAttribute(Qt::WA_StyledBackground, false);
        if (widget->inherits("QComboBoxPrivateContainer"))
            widget->removeEventFilter(this);
        if (qobject_cast<QGroupBox*>(widget))
            widget->setProperty(untitledMarker, QVariant());
    }
    HintOverrideProxyStyle::unpolish(widget);
}

bool PrismStyle::eventFilter(QObject* watched, QEvent* event)
{
    // On macOS, the popup opens over the combo box. It doesn't touch the box's edges there, so it isn't moved.
    if (event->type() == QEvent::Show) {
        auto* popup = qobject_cast<QWidget*>(watched);
        if (auto* combo = popup ? qobject_cast<QComboBox*>(popup->parentWidget()) : nullptr) {
            constexpr int gap = 6;
            const int below = combo->mapToGlobal(QPoint(0, combo->height())).y();
            const int above = combo->mapToGlobal(QPoint(0, 0)).y();
            if (qAbs(popup->y() - below) <= 2) {
                popup->move(popup->x(), popup->y() + gap);
            } else if (qAbs(popup->geometry().bottom() + 1 - above) <= 2) {
                popup->move(popup->x(), popup->y() - gap);
            }
        }
    }
    return HintOverrideProxyStyle::eventFilter(watched, event);
}

PrismTheme::PrismTheme(bool dark) : m_tokens(dark ? PrismTokens::darkTokens() : PrismTokens::lightTokens()) {}

QStyle* PrismTheme::createStyle()
{
    return new PrismStyle(QStyleFactory::create(qtTheme()));
}

QString PrismTheme::id()
{
    return m_tokens.dark ? "prism_dark" : "prism_light";
}

QString PrismTheme::name()
{
    return m_tokens.dark ? QObject::tr("Prism Dark") : QObject::tr("Prism Light");
}

QString PrismTheme::tooltip()
{
    return QString();
}

bool PrismTheme::hasStyleSheet()
{
    return true;
}

QString PrismTheme::appStyleSheet()
{
    return buildStyleSheet(m_tokens);
}

QPalette PrismTheme::colorScheme()
{
    const PrismTokens& t = m_tokens;
    QPalette palette;
    palette.setColor(QPalette::Window, t.window);
    palette.setColor(QPalette::WindowText, t.text);
    palette.setColor(QPalette::Base, t.base);
    palette.setColor(QPalette::AlternateBase, t.alternateBase);
    palette.setColor(QPalette::Button, t.surface);
    palette.setColor(QPalette::ButtonText, t.text);
    palette.setColor(QPalette::Text, t.text);
    palette.setColor(QPalette::BrightText, t.danger);
    palette.setColor(QPalette::Highlight, t.accent);
    palette.setColor(QPalette::HighlightedText, t.onAccent);
    palette.setColor(QPalette::Accent, t.accent);
    palette.setColor(QPalette::Link, t.accentText);
    palette.setColor(QPalette::LinkVisited, t.accentPressed);
    palette.setColor(QPalette::PlaceholderText, t.textFaint);
    palette.setColor(QPalette::ToolTipBase, t.tooltipBase);
    palette.setColor(QPalette::ToolTipText, t.tooltipText);
    palette.setColor(QPalette::Light, t.border);
    palette.setColor(QPalette::Midlight, t.surfaceHover);
    palette.setColor(QPalette::Mid, t.borderSubtle);
    palette.setColor(QPalette::Dark, t.surfacePressed);
    palette.setColor(QPalette::Shadow, QColor(0, 0, 0));
    return fadeInactive(palette, fadeAmount(), fadeColor());
}

double PrismTheme::fadeAmount()
{
    return 0.5;
}

QColor PrismTheme::fadeColor()
{
    return m_tokens.window;
}

bool PrismTheme::wantsGlassBackground()
{
    return true;
}

LogColors PrismTheme::logColorScheme()
{
    const PrismTokens& t = m_tokens;
    LogColors result;
    result.foreground[MessageLevel::Launcher] = t.logLauncher;
    result.foreground[MessageLevel::Debug] = t.accentText;
    result.foreground[MessageLevel::Warning] = t.warning;
    result.foreground[MessageLevel::Error] = t.danger;
    result.foreground[MessageLevel::Fatal] = t.danger;
    result.background[MessageLevel::Fatal] = Rainbow::mix(t.base, t.danger, 0.18);
    return result;
}
