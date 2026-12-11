// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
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
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "InstanceDelegate.h"
#include <QApplication>
#include <QDebug>
#include <QPainter>
#include <QTextLayout>
#include <QTextOption>
#include <QtMath>

#include <QIcon>
#include <QPainterPath>
#include <QTextEdit>
#include "BaseInstance.h"
#include "InstanceList.h"
#include "ui/widgets/ChromeButton.h"

namespace {
constexpr int g_iconSize = 42;
constexpr int g_itemWidth = 88;
constexpr int g_topPadding = 4;
constexpr int g_iconTextGap = 6;
constexpr int g_textMargin = 4;
constexpr int g_bottomPadding = 8;

QFont labelFont(const QFont& base)
{
    QFont font = base;
    font.setPointSizeF(base.pointSizeF() - 1);
    return font;
}
}  // namespace

// Origin: Qt
static void viewItemTextLayout(QTextLayout& textLayout, int lineWidth, qreal& height, qreal& widthUsed)
{
    height = 0;
    widthUsed = 0;
    textLayout.beginLayout();
    QString str = textLayout.text();
    while (true) {
        QTextLine line = textLayout.createLine();
        if (!line.isValid())
            break;
        if (line.textLength() == 0)
            break;
        line.setLineWidth(lineWidth);
        line.setPosition(QPointF(0, height));
        height += line.height();
        widthUsed = qMax(widthUsed, line.naturalTextWidth());
    }
    textLayout.endLayout();
}

ListViewDelegate::ListViewDelegate(QObject* parent) : QStyledItemDelegate(parent) {}

namespace {
void drawStatusDot(QPainter* painter, const QStyleOptionViewItem& option, const QRect& iconRect, BaseInstance* instance)
{
    QColor color;
    if (instance->isRunning()) {
        color = option.palette.color(QPalette::Highlight);
    } else if (instance->hasCrashed() || instance->hasVersionBroken()) {
        color = Chrome::dangerColor(option.palette);
    } else {
        return;
    }
    const QPointF center(iconRect.right() - 2, iconRect.top() + 4);
    const QPalette& windowPalette = option.widget != nullptr ? option.widget->window()->palette() : option.palette;
    painter->setPen(QPen(windowPalette.color(QPalette::Window), 2.5));
    painter->setBrush(color);
    painter->drawEllipse(center, 5.0, 5.0);
}

QRect textArea(const QRect& itemRect)
{
    return itemRect.adjusted(g_textMargin, g_topPadding + g_iconSize + g_iconTextGap, -g_textMargin, 0);
}

QSize viewItemTextSize(const QStyleOptionViewItem* option)
{
    QTextOption textOption;
    textOption.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    QTextLayout textLayout;
    textLayout.setTextOption(textOption);
    textLayout.setFont(labelFont(option->font));
    textLayout.setText(option->text);
    qreal height = 0;
    qreal widthUsed = 0;
    viewItemTextLayout(textLayout, g_itemWidth - 2 * g_textMargin, height, widthUsed);
    return { qCeil(widthUsed), qCeil(height) };
}
}  // namespace

void ListViewDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    painter->save();
    painter->setClipRect(opt.rect);
    painter->setRenderHint(QPainter::Antialiasing);

    opt.text = index.data().toString();
    const bool selected = opt.state.testFlag(QStyle::State_Selected);
    const bool hovered = opt.state.testFlag(QStyle::State_MouseOver);
    const QPalette& pal = opt.palette;

    if (hovered) {
        QPainterPath tile;
        tile.addRoundedRect(QRectF(opt.rect).adjusted(1.5, 0.5, -1.5, -0.5), 10, 10);
        painter->fillPath(tile, Chrome::overlay(pal, 0.05));
    }

    QIcon::Mode mode = QIcon::Normal;
    if (!(opt.state & QStyle::State_Enabled)) {
        mode = QIcon::Disabled;
    }
    QIcon::State state = opt.state & QStyle::State_Open ? QIcon::On : QIcon::Off;

    QRect iconRect(0, 0, g_iconSize, g_iconSize);
    iconRect.moveCenter(QPoint(opt.rect.center().x(), opt.rect.top() + g_topPadding + g_iconSize / 2));
    opt.icon.paint(painter, iconRect, Qt::AlignCenter, mode, state);

    const QRect textRect = textArea(opt.rect);
    QTextOption textOption;
    textOption.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    textOption.setTextDirection(opt.direction);
    textOption.setAlignment(QStyle::visualAlignment(opt.direction, Qt::AlignTop | Qt::AlignHCenter));
    QTextLayout textLayout;
    textLayout.setTextOption(textOption);
    textLayout.setFont(labelFont(opt.font));
    textLayout.setText(opt.text);
    qreal width = 0;
    qreal height = 0;
    viewItemTextLayout(textLayout, textRect.width(), height, width);
    const QPointF position = textRect.topLeft();

    QPalette::ColorGroup group = opt.state & QStyle::State_Enabled ? QPalette::Normal : QPalette::Disabled;
    if (group == QPalette::Normal && !(opt.state & QStyle::State_Active)) {
        group = QPalette::Inactive;
    }
    if (selected) {
        QRectF linesRect;
        for (int i = 0; i < textLayout.lineCount(); ++i) {
            linesRect = linesRect.united(textLayout.lineAt(i).naturalTextRect().translated(position));
        }
        QPainterPath pill;
        const QRectF pillRect = linesRect.adjusted(-6, -2, 6, 2);
        pill.addRoundedRect(pillRect, 6, 6);
        painter->fillPath(pill, pal.color(group, QPalette::Highlight));
        painter->setPen(pal.color(group, QPalette::HighlightedText));
    } else {
        painter->setPen(pal.color(group, QPalette::Text));
    }
    for (int i = 0; i < textLayout.lineCount(); ++i) {
        textLayout.lineAt(i).draw(painter, position);
    }

    // FIXME: this really has no business of being here. Make generic.
    if (auto* instance = static_cast<BaseInstance*>(index.data(InstanceList::InstancePointerRole).value<void*>())) {
        drawStatusDot(painter, opt, iconRect, instance);
    }

    painter->restore();
}

QSize ListViewDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    opt.text = index.data().toString();
    const int textHeight = viewItemTextSize(&opt).height();
    return { g_itemWidth, g_topPadding + g_iconSize + g_iconTextGap + textHeight + g_bottomPadding };
}

class NoReturnTextEdit : public QTextEdit {
    Q_OBJECT
   public:
    explicit NoReturnTextEdit(QWidget* parent) : QTextEdit(parent)
    {
        setTextInteractionFlags(Qt::TextEditorInteraction);
        setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
    }
    bool event(QEvent* event) override
    {
        auto eventType = event->type();
        if (eventType == QEvent::KeyPress || eventType == QEvent::KeyRelease) {
            QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
            auto key = keyEvent->key();
            if ((key == Qt::Key_Return || key == Qt::Key_Enter) && eventType == QEvent::KeyPress) {
                emit editingDone();
                return true;
            }
            if (key == Qt::Key_Tab) {
                return true;
            }
        }
        return QTextEdit::event(event);
    }
   signals:
    void editingDone();
};

void ListViewDelegate::updateEditorGeometry(QWidget* editor,
                                            const QStyleOptionViewItem& option,
                                            [[maybe_unused]] const QModelIndex& index) const
{
    QRect textRect = textArea(option.rect).adjusted(-4, -2, 4, 0);
    editor->setGeometry(textRect);
}

void ListViewDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const
{
    auto text = index.data(Qt::EditRole).toString();
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    realEditor->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
    realEditor->append(text);
    realEditor->selectAll();
    realEditor->document()->clearUndoRedoStacks();
}

void ListViewDelegate::setModelData(QWidget* editor, QAbstractItemModel* model, const QModelIndex& index) const
{
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    QString text = realEditor->toPlainText();
    const auto before = model->data(index).toString();
    if (model->setData(index, text)) {
        emit textChanged(before, model->data(index).toString());
    }
}

QWidget* ListViewDelegate::createEditor(QWidget* parent,
                                        [[maybe_unused]] const QStyleOptionViewItem& option,
                                        [[maybe_unused]] const QModelIndex& index) const
{
    auto editor = new NoReturnTextEdit(parent);
    connect(editor, &NoReturnTextEdit::editingDone, this, &ListViewDelegate::editingDone);
    return editor;
}

void ListViewDelegate::editingDone()
{
    NoReturnTextEdit* editor = qobject_cast<NoReturnTextEdit*>(sender());
    emit commitData(editor);
    emit closeEditor(editor);
}

#include "InstanceDelegate.moc"
