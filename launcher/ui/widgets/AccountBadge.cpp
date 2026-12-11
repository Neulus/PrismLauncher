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

#include "AccountBadge.h"

#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>
#include <QtMath>

#include <vector>

#include "rainbow.h"
#include "ui/widgets/ChromeButton.h"

namespace {
constexpr int g_bustSize = 60;
constexpr int g_pillHeight = 24;
constexpr int g_pillOverlap = 3;
constexpr int g_pillPadding = 30;  // text margins plus the chevron

struct Vec3 {
    qreal x;
    qreal y;
    qreal z;
};

/// An orthographic camera. The model is turned a little to the viewer's right and seen slightly from above, so the face
/// is still easy to recognize at avatar size.
struct Camera {
    qreal cosYaw = qCos(qDegreesToRadians(12.0));
    qreal sinYaw = qSin(qDegreesToRadians(12.0));
    qreal cosPitch = qCos(qDegreesToRadians(10.0));
    qreal sinPitch = qSin(qDegreesToRadians(10.0));

    QPointF project(const Vec3& p) const
    {
        return { p.x * cosYaw + p.z * sinYaw, -p.y * cosPitch - p.x * sinYaw * sinPitch + p.z * cosYaw * sinPitch };
    }
};

enum class Shade { Front, Side, Top };

/// One visible face of a cuboid: where it sits, which texture region covers it and how it is lit.
struct Face {
    Vec3 origin;  // texture top-left corner
    Vec3 uSpan;   // spans the whole face along the texture's x axis
    Vec3 vSpan;   // spans the whole face along the texture's y axis
    QRect texture;
    Shade shade;
    bool mirrored = false;
    bool outer = false;  // the second skin layer: hat, jacket and sleeves
};

/// An axis-aligned cuboid in skin texel units. Y points up and z points toward the front.
struct Box {
    qreal x0, x1, y0, y1, z0, z1;

    Box inflated(qreal amount) const { return { x0 - amount, x1 + amount, y0 - amount, y1 + amount, z0 - amount, z1 + amount }; }

    Face front(QRect texture) const { return { { x0, y1, z1 }, { x1 - x0, 0, 0 }, { 0, y0 - y1, 0 }, texture, Shade::Front }; }
    /// The side facing the model's right. The camera sees this side.
    Face right(QRect texture) const { return { { x0, y1, z0 }, { 0, 0, z1 - z0 }, { 0, y0 - y1, 0 }, texture, Shade::Side }; }
    Face top(QRect texture) const { return { { x0, y1, z0 }, { x1 - x0, 0, 0 }, { 0, 0, z1 - z0 }, texture, Shade::Top }; }
};

QImage shadedTexture(const QImage& skin, const Face& face, int textureScale)
{
    constexpr int upscale = 8;  // the texture is upscaled with nearest-neighbour first so the texels stay sharp
    const QRect region(face.texture.topLeft() * textureScale, face.texture.size() * textureScale);
    QImage texture = skin.copy(region).scaled(face.texture.size() * upscale, Qt::IgnoreAspectRatio, Qt::FastTransformation);
    texture = texture.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    if (face.mirrored) {
        texture = texture.mirrored(true, false);
    }
    QPainter painter(&texture);
    painter.setCompositionMode(QPainter::CompositionMode_SourceAtop);
    switch (face.shade) {
        case Shade::Side:
            painter.fillRect(texture.rect(), QColor(0, 0, 0, 72));
            break;
        case Shade::Top:
            painter.fillRect(texture.rect(), QColor(255, 255, 255, 22));
            break;
        case Shade::Front:
            break;
    }
    return texture;
}

QTransform faceTransform(const Face& face, const Camera& camera, qreal unitsPerTexelU, qreal unitsPerTexelV)
{
    const QPointF origin = camera.project(face.origin);
    const QPointF u = camera.project(face.uSpan) / unitsPerTexelU;
    const QPointF v = camera.project(face.vSpan) / unitsPerTexelV;
    return { u.x(), u.y(), v.x(), v.y(), origin.x(), origin.y() };
}
}  // namespace

QImage AccountBadge::renderBust(const QImage& skin, bool slim, const QSize& size, qreal devicePixelRatio, const QPalette& palette)
{
    const bool hasSkin = !skin.isNull() && skin.width() >= 64 && (skin.height() == skin.width() || skin.height() * 2 == skin.width());
    const bool legacy = hasSkin && skin.height() * 2 == skin.width();
    const int textureScale = hasSkin ? skin.width() / 64 : 1;
    const int armWidth = slim ? 3 : 4;
    constexpr qreal cut = 5.0;  // texels of the torso left out below the bust
    const int visibleRows = 12 - static_cast<int>(cut);

    const Box head{ -4, 4, 12, 20, -4, 4 };
    const Box body{ -4, 4, cut, 12, -2, 2 };
    const Box rightArm{ -4.0 - armWidth, -4, cut, 12, -2, 2 };
    const Box leftArm{ 4, 4.0 + armWidth, cut, 12, -2, 2 };

    // the faces are painted back to front
    std::vector<Face> faces;
    auto add = [&faces](Face face, bool outer, bool mirrored = false) {
        face.outer = outer;
        face.mirrored = mirrored;
        faces.push_back(face);
    };
    auto addArm = [&](const Box& box, QPoint origin, bool withSide, bool outer, bool mirrored) {
        if (withSide) {
            add(box.right({ origin.x(), origin.y() + 4, 4, visibleRows }), outer);
        }
        add(box.top({ origin.x() + 4, origin.y(), armWidth, 4 }), outer, mirrored);
        add(box.front({ origin.x() + 4, origin.y() + 4, armWidth, visibleRows }), outer, mirrored);
    };
    // The left arm is on the far side. Legacy skins have no left arm texture, so they use the mirrored right arm.
    if (legacy) {
        addArm(leftArm, { 40, 16 }, false, false, true);
    } else {
        addArm(leftArm, { 32, 48 }, false, false, false);
        addArm(leftArm.inflated(0.25), { 48, 48 }, false, true, false);
    }
    add(body.front({ 20, 20, 8, visibleRows }), false);
    if (!legacy) {
        add(body.inflated(0.25).front({ 20, 36, 8, visibleRows }), true);
    }
    // the right arm is on the near side
    addArm(rightArm, { 40, 16 }, true, false, false);
    if (!legacy) {
        addArm(rightArm.inflated(0.25), { 40, 32 }, true, true, false);
    }
    const std::size_t headStart = faces.size();
    add(head.right({ 0, 8, 8, 8 }), false);
    add(head.top({ 8, 0, 8, 8 }), false);
    add(head.front({ 8, 8, 8, 8 }), false);
    const Box hat = head.inflated(0.5);
    add(hat.right({ 32, 8, 8, 8 }), true);
    add(hat.top({ 40, 0, 8, 8 }), true);
    add(hat.front({ 40, 8, 8, 8 }), true);

    // Scale the bust so the shoulders fill the width and the head touches the top. The torso is cut off at the bottom.
    const Camera camera;
    QRectF bounds;
    for (const Box& box : { head.inflated(0.5), body, rightArm, leftArm }) {
        for (qreal x : { box.x0, box.x1 }) {
            for (qreal y : { box.y0, box.y1 }) {
                for (qreal z : { box.z0, box.z1 }) {
                    const QRectF point(camera.project({ x, y, z }), QSizeF(0.001, 0.001));
                    bounds = bounds.isNull() ? point : bounds.united(point);
                }
            }
        }
    }
    const qreal scale = size.width() / bounds.width();
    const QTransform view = QTransform::fromTranslate(-bounds.center().x(), -bounds.top()) * QTransform::fromScale(scale, scale) *
                            QTransform::fromTranslate(size.width() / 2.0, 0.0);

    QImage image(size * devicePixelRatio, QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(devicePixelRatio);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    const QColor window = palette.color(QPalette::Window);
    const QColor ink = palette.color(QPalette::WindowText);
    QPainterPath card;
    card.addRoundedRect(QRectF(0, size.height() * 0.3, size.width(), size.height() * 0.7), 9, 9);
    painter.fillPath(card, Rainbow::mix(window, ink, 0.08));
    painter.setClipPath(card);

    for (std::size_t i = 0; i < faces.size(); ++i) {
        const Face& face = faces[i];
        if (i == headStart) {
            painter.setClipping(false);
        }
        if (!hasSkin && face.outer) {
            continue;  // the mannequin has no outer layer
        }
        const qreal unitsU = face.texture.width();
        const qreal unitsV = face.texture.height();
        const QTransform transform = faceTransform(face, camera, unitsU, unitsV) * view;
        if (hasSkin) {
            constexpr qreal upscale = 8.0;
            painter.setTransform(QTransform::fromScale(1.0 / upscale, 1.0 / upscale) * transform);
            painter.drawImage(QPointF(0, 0), shadedTexture(skin, face, textureScale));
        } else {
            qreal amount = 0.20;
            if (face.shade == Shade::Side) {
                amount = 0.13;
            } else if (face.shade == Shade::Top) {
                amount = 0.27;
            }
            painter.setTransform(transform);
            painter.fillRect(QRectF(0, 0, unitsU, unitsV), Rainbow::mix(window, ink, amount));
        }
    }
    return image;
}

AccountBadge::AccountBadge(QWidget* parent) : QWidget(parent), m_hover(new QVariantAnimation(this))
{
    setObjectName(QStringLiteral("accountBadge"));
    setAttribute(Qt::WA_Hover);
    setFocusPolicy(Qt::TabFocus);
    setCursor(Qt::PointingHandCursor);
    m_hover->setStartValue(0.0);
    m_hover->setEndValue(1.0);
    m_hover->setDuration(160);
    m_hover->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_hover, &QVariantAnimation::valueChanged, this, qOverload<>(&QWidget::update));
}

void AccountBadge::setAccount(const QString& name, const QImage& skin, bool slim)
{
    m_name = name;
    m_skin = skin;
    m_slim = slim;
    setToolTip(name);
    setAccessibleName(name);
    invalidateBust();
    updateGeometry();
    adjustSize();
}

void AccountBadge::setMenu(QMenu* menu)
{
    m_menu = menu;
}

QSize AccountBadge::sizeHint() const
{
    const int textWidth = fontMetrics().horizontalAdvance(m_name);
    const int pillWidth = qMin(textWidth + g_pillPadding, 220);
    return { qMax(pillWidth, g_bustSize) + 2, g_bustSize + g_pillHeight - g_pillOverlap + 2 };
}

QRectF AccountBadge::pillRect() const
{
    const int textWidth = fontMetrics().horizontalAdvance(m_name);
    const qreal pillWidth = qMin(textWidth + g_pillPadding, width() - 2);
    return { (width() - pillWidth) / 2.0, height() - g_pillHeight - 1.0, pillWidth, static_cast<qreal>(g_pillHeight) };
}

void AccountBadge::invalidateBust()
{
    m_bust = QPixmap();
    update();
}

void AccountBadge::paintEvent([[maybe_unused]] QPaintEvent* event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QPalette& pal = palette();
    const qreal hover = m_hover->currentValue().toReal();

    if (m_bust.isNull()) {
        const qreal dpr = devicePixelRatioF();
        m_bust = QPixmap::fromImage(renderBust(m_skin, m_slim, QSize(g_bustSize, g_bustSize), dpr, pal));
    }
    const QPointF bustOrigin((width() - g_bustSize) / 2.0, height() - g_pillHeight + g_pillOverlap - g_bustSize - 2.0 * hover);
    painter.drawPixmap(bustOrigin, m_bust);

    const QRectF pill = pillRect().adjusted(0.5, 0.5, -0.5, -0.5);
    QPainterPath pillPath;
    pillPath.addRoundedRect(pill, pill.height() / 2.0, pill.height() / 2.0);
    painter.fillPath(pillPath, Chrome::overlay(pal, 0.13));
    if (hover > 0) {
        painter.fillPath(pillPath, Chrome::overlay(pal, 0.06 * hover));
    }
    painter.setPen(QPen(Chrome::overlay(pal, 0.05), 1.0));
    painter.drawPath(pillPath);

    const QRectF textRect = pill.adjusted(10, 0, -18, 0);
    painter.setPen(pal.color(QPalette::ButtonText));
    painter.drawText(textRect, Qt::AlignVCenter | Qt::AlignHCenter,
                     fontMetrics().elidedText(m_name, Qt::ElideRight, static_cast<int>(textRect.width())));

    painter.save();
    painter.translate(pill.right() - 11.0 + 1.5 * hover, pill.center().y());
    painter.rotate(-90);
    Chrome::paintChevron(&painter, QPointF(0, 0), 7.0, Chrome::overlay(pal, 0.6));
    painter.restore();

    if (hasFocus() && window()->testAttribute(Qt::WA_KeyboardFocusChange)) {
        painter.setPen(QPen(pal.color(QPalette::Highlight), 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(pillPath);
    }
}

void AccountBadge::openMenu()
{
    if (m_menu == nullptr) {
        return;
    }
    // the menu opens beside the pill instead of above it, so it doesn't cover the avatar
    constexpr int gap = 6;
    const QRectF pill = pillRect();
    const QSize menuSize = m_menu->sizeHint();
    const QPoint bottomLeft = mapToGlobal(QPoint(static_cast<int>(pill.right()) + gap, static_cast<int>(pill.bottom())));
    m_menu->popup(bottomLeft - QPoint(0, menuSize.height()));
}

void AccountBadge::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        openMenu();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void AccountBadge::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Space || event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        openMenu();
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void AccountBadge::enterEvent(QEnterEvent* event)
{
    m_hover->setDirection(QAbstractAnimation::Forward);
    if (m_hover->state() != QAbstractAnimation::Running) {
        m_hover->start();
    }
    QWidget::enterEvent(event);
}

void AccountBadge::leaveEvent(QEvent* event)
{
    m_hover->setDirection(QAbstractAnimation::Backward);
    if (m_hover->state() != QAbstractAnimation::Running) {
        m_hover->start();
    }
    QWidget::leaveEvent(event);
}

void AccountBadge::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::FontChange || event->type() == QEvent::DevicePixelRatioChange) {
        invalidateBust();
        updateGeometry();
    }
    QWidget::changeEvent(event);
}
