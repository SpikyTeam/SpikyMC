// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Lightweight software 3D preview of a Minecraft skin and cape.
 */

#include "SkinPreview3D.h"

#include <QImage>
#include <QMatrix4x4>
#include <QMouseEvent>
#include <QPainter>
#include <QQuickWindow>
#include <QVector2D>
#include <QVector3D>
#include <QVector4D>
#include <QWheelEvent>
#include <QtMath>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

#include "ImageProviders.h"

namespace {
constexpr float kBaseDistance = 52.0f;
constexpr float kMinPitch = -55.0f;
constexpr float kMaxPitch = 55.0f;
constexpr float kMinZoom = 0.55f;
constexpr float kMaxZoom = 1.85f;
constexpr float kDefaultYaw = 65.0f;
constexpr float kDefaultPitch = 10.0f;

struct BoxFace {
    QVector3D normal;
    std::array<QVector3D, 4> corners;
    std::array<QVector2D, 4> uvs;
};

// Builds the six faces of a Minecraft cuboid together with their texture
// rectangles.  Texture coordinates are kept in source texels, which also
// lets legacy 22x17 capes use the same atlas coordinates as 64x32 capes.
std::array<BoxFace, 6> buildBoxFaces(const QVector3D& dim, int u, int v)
{
    const float w = dim.x();
    const float h = dim.y();
    const float d = dim.z();

    const float frontX1 = u + d;
    const float frontX2 = u + d + w;
    const float plusX1 = u + w + d;
    const float plusX2 = u + w + 2.0f * d;
    const float backX1 = u + w + 2.0f * d;
    const float backX2 = u + 2.0f * w + 2.0f * d;
    const float minusX1 = u;
    const float minusX2 = u + d;
    const float bottomX1 = u + w + d;
    const float bottomX2 = u + 2.0f * w + d;
    const float topX1 = u + d;
    const float topX2 = u + w + d;
    const float sideY1 = v + d;
    const float sideY2 = v + d + h;
    const float capY1 = v;
    const float capY2 = v + d;

    std::array<BoxFace, 6> faces;
    int index = 0;

    // +Z (front)
    faces[index].normal = QVector3D(0, 0, 1);
    faces[index].corners = { QVector3D(-0.5f, -0.5f, 0.5f), QVector3D(0.5f, -0.5f, 0.5f),
                             QVector3D(-0.5f, 0.5f, 0.5f), QVector3D(0.5f, 0.5f, 0.5f) };
    faces[index].uvs = { QVector2D(frontX1, sideY2), QVector2D(frontX2, sideY2),
                         QVector2D(frontX1, sideY1), QVector2D(frontX2, sideY1) };
    ++index;

    // +X
    faces[index].normal = QVector3D(1, 0, 0);
    faces[index].corners = { QVector3D(0.5f, -0.5f, 0.5f), QVector3D(0.5f, -0.5f, -0.5f),
                             QVector3D(0.5f, 0.5f, 0.5f), QVector3D(0.5f, 0.5f, -0.5f) };
    faces[index].uvs = { QVector2D(plusX1, sideY2), QVector2D(plusX2, sideY2),
                         QVector2D(plusX1, sideY1), QVector2D(plusX2, sideY1) };
    ++index;

    // -Z (back)
    faces[index].normal = QVector3D(0, 0, -1);
    faces[index].corners = { QVector3D(0.5f, -0.5f, -0.5f), QVector3D(-0.5f, -0.5f, -0.5f),
                             QVector3D(0.5f, 0.5f, -0.5f), QVector3D(-0.5f, 0.5f, -0.5f) };
    faces[index].uvs = { QVector2D(backX1, sideY2), QVector2D(backX2, sideY2),
                         QVector2D(backX1, sideY1), QVector2D(backX2, sideY1) };
    ++index;

    // -X
    faces[index].normal = QVector3D(-1, 0, 0);
    faces[index].corners = { QVector3D(-0.5f, -0.5f, -0.5f), QVector3D(-0.5f, -0.5f, 0.5f),
                             QVector3D(-0.5f, 0.5f, -0.5f), QVector3D(-0.5f, 0.5f, 0.5f) };
    faces[index].uvs = { QVector2D(minusX1, sideY2), QVector2D(minusX2, sideY2),
                         QVector2D(minusX1, sideY1), QVector2D(minusX2, sideY1) };
    ++index;

    // -Y (bottom)
    faces[index].normal = QVector3D(0, -1, 0);
    faces[index].corners = { QVector3D(-0.5f, -0.5f, -0.5f), QVector3D(0.5f, -0.5f, -0.5f),
                             QVector3D(-0.5f, -0.5f, 0.5f), QVector3D(0.5f, -0.5f, 0.5f) };
    faces[index].uvs = { QVector2D(bottomX1, capY1), QVector2D(bottomX2, capY1),
                         QVector2D(bottomX1, capY2), QVector2D(bottomX2, capY2) };
    ++index;

    // +Y (top)
    faces[index].normal = QVector3D(0, 1, 0);
    faces[index].corners = { QVector3D(-0.5f, 0.5f, 0.5f), QVector3D(0.5f, 0.5f, 0.5f),
                             QVector3D(-0.5f, 0.5f, -0.5f), QVector3D(0.5f, 0.5f, -0.5f) };
    faces[index].uvs = { QVector2D(topX1, capY2), QVector2D(topX2, capY2),
                         QVector2D(topX1, capY1), QVector2D(topX2, capY1) };

    return faces;
}

struct ProjectedVertex {
    QVector2D screen;
    QVector2D uv;
    float invW = 0.0f;
    float depth = 0.0f;
    bool valid = false;
};

struct RenderContext {
    int width = 0;
    int height = 0;
    QImage* image = nullptr;
    std::vector<float>* depth = nullptr;
    QMatrix4x4 mvp;
    QVector3D eye;
};

float edgeFunction(const QVector2D& a, const QVector2D& b, const QVector2D& c)
{
    return (b.x() - a.x()) * (c.y() - a.y()) - (b.y() - a.y()) * (c.x() - a.x());
}

void rasterizeTriangle(const RenderContext& ctx, const ProjectedVertex& v0, const ProjectedVertex& v1,
                       const ProjectedVertex& v2, const QImage& texture, float brightness)
{
    if (!v0.valid || !v1.valid || !v2.valid || !ctx.image || !ctx.depth)
        return;

    const float area = edgeFunction(v0.screen, v1.screen, v2.screen);
    if (std::fabs(area) < 1e-6f)
        return;
    const float invArea = 1.0f / area;

    const float minXf = std::min({ v0.screen.x(), v1.screen.x(), v2.screen.x() });
    const float maxXf = std::max({ v0.screen.x(), v1.screen.x(), v2.screen.x() });
    const float minYf = std::min({ v0.screen.y(), v1.screen.y(), v2.screen.y() });
    const float maxYf = std::max({ v0.screen.y(), v1.screen.y(), v2.screen.y() });

    const int minX = std::max(0, static_cast<int>(std::floor(minXf)));
    const int maxX = std::min(ctx.width - 1, static_cast<int>(std::ceil(maxXf)));
    const int minY = std::max(0, static_cast<int>(std::floor(minYf)));
    const int maxY = std::min(ctx.height - 1, static_cast<int>(std::ceil(maxYf)));
    if (minX > maxX || minY > maxY)
        return;

    const int texW = texture.width();
    const int texH = texture.height();
    if (texW <= 0 || texH <= 0)
        return;
    const uchar* texBits = texture.constBits();
    const qsizetype texStride = texture.bytesPerLine();
    if (!texBits)
        return;

    // Barycentric edge functions are linear in screen space, so evaluate them
    // once at the top-left sample and step them across each row.  This avoids
    // three multiplications per pixel while producing identical coverage.
    const float px0 = static_cast<float>(minX) + 0.5f;
    const float py0 = static_cast<float>(minY) + 0.5f;
    const auto edgeAt = [&](const QVector2D& a, const QVector2D& b, float px, float py) {
        return ((b.x() - a.x()) * (py - a.y()) - (b.y() - a.y()) * (px - a.x())) * invArea;
    };
    const float dw0dx = -(v2.screen.y() - v1.screen.y()) * invArea;
    const float dw0dy = (v2.screen.x() - v1.screen.x()) * invArea;
    const float dw1dx = -(v0.screen.y() - v2.screen.y()) * invArea;
    const float dw1dy = (v0.screen.x() - v2.screen.x()) * invArea;
    float rowW0 = edgeAt(v1.screen, v2.screen, px0, py0);
    float rowW1 = edgeAt(v2.screen, v0.screen, px0, py0);

    const float u2 = v2.uv.x() * v2.invW;
    const float v2y = v2.uv.y() * v2.invW;
    const float du0 = v0.uv.x() * v0.invW - u2;
    const float dv0 = v0.uv.y() * v0.invW - v2y;
    const float du1 = v1.uv.x() * v1.invW - u2;
    const float dv1 = v1.uv.y() * v1.invW - v2y;

    const float depth2 = v2.depth;
    const float dd0 = v0.depth - depth2;
    const float dd1 = v1.depth - depth2;
    const float invW2 = v2.invW;
    const float di0 = v0.invW - invW2;
    const float di1 = v1.invW - invW2;

    float* const depthBase = ctx.depth->data();
    uchar* const dstBits = ctx.image->bits();
    const qsizetype dstStride = ctx.image->bytesPerLine();

    for (int y = minY; y <= maxY; ++y) {
        QRgb* dstLine = reinterpret_cast<QRgb*>(dstBits + static_cast<qsizetype>(y) * dstStride);
        float* depthRow = depthBase + static_cast<size_t>(y) * static_cast<size_t>(ctx.width);
        float w0 = rowW0;
        float w1 = rowW1;

        for (int x = minX; x <= maxX; ++x, w0 += dw0dx, w1 += dw1dx) {
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f)
                continue;

            const float depth = depth2 + w0 * dd0 + w1 * dd1;
            if (depth >= depthRow[x])
                continue;

            const float invW = invW2 + w0 * di0 + w1 * di1;
            if (invW <= 0.0f)
                continue;
            const float tu = (u2 + w0 * du0 + w1 * du1) / invW;
            const float tv = (v2y + w0 * dv0 + w1 * dv1) / invW;

            int texX = static_cast<int>(std::floor(tu));
            int texY = static_cast<int>(std::floor(tv));
            texX = std::clamp(texX, 0, texW - 1);
            texY = std::clamp(texY, 0, texH - 1);

            const QRgb src = *reinterpret_cast<const QRgb*>(texBits + static_cast<qsizetype>(texY) * texStride
                                                              + static_cast<qsizetype>(texX) * 4);
            const int alpha = qAlpha(src);
            if (alpha < 25)
                continue;

            const int red = std::min(255, static_cast<int>(qRed(src) * brightness + 0.5f));
            const int green = std::min(255, static_cast<int>(qGreen(src) * brightness + 0.5f));
            const int blue = std::min(255, static_cast<int>(qBlue(src) * brightness + 0.5f));

            QRgb& dst = dstLine[x];
            const int dstA = qAlpha(dst);
            const int invAlpha = 255 - alpha;
            const int outR = std::min(255, (red * alpha) / 255 + (qRed(dst) * invAlpha) / 255);
            const int outG = std::min(255, (green * alpha) / 255 + (qGreen(dst) * invAlpha) / 255);
            const int outB = std::min(255, (blue * alpha) / 255 + (qBlue(dst) * invAlpha) / 255);
            const int outA = std::min(255, alpha + (dstA * invAlpha) / 255);
            dst = qRgba(outR, outG, outB, outA);
            depthRow[x] = depth;
        }

        rowW0 += dw0dy;
        rowW1 += dw1dy;
    }
}

void renderBox(const RenderContext& ctx, const QVector3D& size, const QVector3D& position, const QPoint& uv,
               const QVector3D& textureDim, const QImage& texture, const QMatrix4x4& transform)
{
    if (texture.isNull())
        return;

    const std::array<BoxFace, 6> faces =
        buildBoxFaces(textureDim, uv.x(), uv.y());
    const QVector3D lightDir = QVector3D(0.30f, 0.60f, 0.75f).normalized();

    for (const BoxFace& face : faces) {
        QVector3D world[4];
        QVector3D center(0, 0, 0);
        for (int i = 0; i < 4; ++i) {
            const QVector3D local(face.corners[i].x() * size.x() + position.x(),
                                  face.corners[i].y() * size.y() + position.y(),
                                  face.corners[i].z() * size.z() + position.z());
            world[i] = transform.map(local);
            center += world[i];
        }
        center /= 4.0f;

        const QVector3D normal = transform.mapVector(face.normal).normalized();
        if (QVector3D::dotProduct(normal, ctx.eye - center) <= 0.0f)
            continue;

        const float brightness = 0.86f + 0.14f * std::max(0.0f, QVector3D::dotProduct(normal, lightDir));

        ProjectedVertex projected[4];
        for (int i = 0; i < 4; ++i) {
            const QVector4D clip = ctx.mvp * QVector4D(world[i], 1.0f);
            if (clip.w() <= 0.0001f) {
                projected[i].valid = false;
                continue;
            }
            const float invW = 1.0f / clip.w();
            const float ndcX = clip.x() * invW;
            const float ndcY = clip.y() * invW;
            const float ndcZ = clip.z() * invW;
            projected[i].screen = QVector2D((ndcX * 0.5f + 0.5f) * ctx.width,
                                            (0.5f - ndcY * 0.5f) * ctx.height);
            projected[i].uv = face.uvs[i];
            projected[i].invW = invW;
            projected[i].depth = ndcZ;
            projected[i].valid = true;
        }

        // Corners are stored as bottom-left, bottom-right, top-left, top-right.
        rasterizeTriangle(ctx, projected[0], projected[1], projected[3], texture, brightness);
        rasterizeTriangle(ctx, projected[0], projected[3], projected[2], texture, brightness);
    }
}
}  // namespace

SkinPreview3D::SkinPreview3D(QQuickItem* parent) : QQuickPaintedItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton);
    setCursor(Qt::OpenHandCursor);
    setOpaquePainting(false);
    setRenderTarget(QQuickPaintedItem::Image);
    setAntialiasing(false);
    setFlag(ItemHasContents, true);
}

void SkinPreview3D::setSkinKey(const QString& key)
{
    if (m_skinKey == key)
        return;
    m_skinKey = key;
    emit skinKeyChanged();
    reloadTextures();
}

void SkinPreview3D::setSkinModel(const QString& model)
{
    const QString normalized = model.compare(QStringLiteral("slim"), Qt::CaseInsensitive) == 0
                                   ? QStringLiteral("slim")
                                   : QStringLiteral("classic");
    if (m_skinModel == normalized)
        return;
    m_skinModel = normalized;
    emit skinModelChanged();
    invalidate();
}

void SkinPreview3D::setCapeId(const QString& id)
{
    if (m_capeId == id)
        return;
    m_capeId = id;
    emit capeIdChanged();
    reloadTextures();
}

void SkinPreview3D::setRevision(int revision)
{
    if (m_revision == revision)
        return;
    m_revision = revision;
    emit revisionChanged();
    reloadTextures();
}

void SkinPreview3D::reloadTextures()
{
    QImage skinImage;
    if (!m_skinKey.isEmpty())
        skinImage = SkinImageStore::image(QStringLiteral("texture/") + m_skinKey);
    m_skinTexture = skinImage.isNull() ? QImage() : skinImage.convertToFormat(QImage::Format_ARGB32);

    QImage capeImage;
    if (!m_capeId.isEmpty())
        capeImage = SkinImageStore::image(QStringLiteral("cape/") + m_capeId);
    // Capes can be either 64x32 or the legacy 22x17 layout; both use the same
    // pixel coordinates for the cape faces, so no rescaling is necessary.
    m_capeTexture = capeImage.isNull() ? QImage() : capeImage.convertToFormat(QImage::Format_ARGB32);

    invalidate();
}

void SkinPreview3D::invalidate()
{
    m_frameDirty = true;
    update();
}

void SkinPreview3D::resetView()
{
    m_yaw = kDefaultYaw;
    m_pitch = kDefaultPitch;
    m_zoom = 1.0f;
    invalidate();
}

void SkinPreview3D::paint(QPainter* painter)
{
    if (!painter)
        return;

    const qreal dpr = window() ? window()->effectiveDevicePixelRatio() : 1.0;
    const QSize targetSize(std::max(1, qRound(width() * dpr)), std::max(1, qRound(height() * dpr)));
    if (m_frameDirty || m_frame.size() != targetSize) {
        const int supersample = (targetSize.width() * targetSize.height() <= 120000) ? 2 : 1;
        QImage canvas(targetSize.width() * supersample, targetSize.height() * supersample,
                      QImage::Format_ARGB32_Premultiplied);
        canvas.fill(Qt::transparent);
        renderScene(canvas);
        m_frame = supersample > 1
                      ? canvas.scaled(targetSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                      : canvas;
        m_frameDirty = false;
    }

    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter->drawImage(QRectF(0.0, 0.0, width(), height()), m_frame);
}

void SkinPreview3D::renderScene(QImage& target)
{
    if (m_skinTexture.isNull() || target.isNull())
        return;

    const int width = target.width();
    const int height = target.height();
    if (width <= 0 || height <= 0)
        return;

    RenderContext ctx;
    ctx.width = width;
    ctx.height = height;
    ctx.image = &target;
    m_depthBuffer.assign(static_cast<size_t>(width) * static_cast<size_t>(height),
                         std::numeric_limits<float>::infinity());
    ctx.depth = &m_depthBuffer;
    ctx.mvp = QMatrix4x4();

    const float yawRad = qDegreesToRadians(m_yaw);
    const float pitchRad = qDegreesToRadians(m_pitch);
    const float distance = kBaseDistance * m_zoom;
    const QVector3D targetPoint(0.0f, -8.0f, 0.0f);
    ctx.eye = QVector3D(distance * std::cos(pitchRad) * std::cos(yawRad),
                        -8.0f + distance * std::sin(pitchRad),
                        distance * std::cos(pitchRad) * std::sin(yawRad));

    QMatrix4x4 view;
    view.lookAt(ctx.eye, targetPoint, QVector3D(0.0f, 1.0f, 0.0f));
    QMatrix4x4 projection;
    projection.perspective(45.0f, static_cast<float>(width) / static_cast<float>(height), 0.5f, 200.0f);
    ctx.mvp = projection * view;

    const QMatrix4x4 identity;
    const bool slim = m_skinModel == QStringLiteral("slim");

    auto drawSkinBox = [&](const QVector3D& size, const QVector3D& position, const QPoint& uv,
                           const QVector3D& textureDim) {
        renderBox(ctx, size, position, uv, textureDim, m_skinTexture, identity);
    };

    // Base body: head, torso, legs and arms.
    drawSkinBox(QVector3D(8, 8, 8), QVector3D(0, 4, 0), QPoint(0, 0), QVector3D(8, 8, 8));
    drawSkinBox(QVector3D(8, 12, 4), QVector3D(0, -6, 0), QPoint(16, 16), QVector3D(8, 12, 4));
    drawSkinBox(QVector3D(4, 12, 4), QVector3D(-1.9f, -18, -0.1f), QPoint(0, 16), QVector3D(4, 12, 4));
    drawSkinBox(QVector3D(4, 12, 4), QVector3D(1.9f, -18, -0.1f), QPoint(16, 48), QVector3D(4, 12, 4));
    if (slim) {
        drawSkinBox(QVector3D(3, 12, 4), QVector3D(-5.5f, -6, 0), QPoint(40, 16), QVector3D(3, 12, 4));
        drawSkinBox(QVector3D(3, 12, 4), QVector3D(5.5f, -6, 0), QPoint(32, 48), QVector3D(3, 12, 4));
    } else {
        drawSkinBox(QVector3D(4, 12, 4), QVector3D(-6, -6, 0), QPoint(40, 16), QVector3D(4, 12, 4));
        drawSkinBox(QVector3D(4, 12, 4), QVector3D(6, -6, 0), QPoint(32, 48), QVector3D(4, 12, 4));
    }

    // Hat, jacket, sleeve and trouser overlay layers.
    drawSkinBox(QVector3D(9, 9, 9), QVector3D(0, 4, 0), QPoint(32, 0), QVector3D(8, 8, 8));
    drawSkinBox(QVector3D(8.5f, 12.5f, 4.5f), QVector3D(0, -6, 0), QPoint(16, 32), QVector3D(8, 12, 4));
    drawSkinBox(QVector3D(4.5f, 12.5f, 4.5f), QVector3D(-1.9f, -18, -0.1f), QPoint(0, 32), QVector3D(4, 12, 4));
    drawSkinBox(QVector3D(4.5f, 12.5f, 4.5f), QVector3D(1.9f, -18, -0.1f), QPoint(0, 48), QVector3D(4, 12, 4));
    if (slim) {
        drawSkinBox(QVector3D(3.5f, 12.5f, 4.5f), QVector3D(-5.5f, -6, 0), QPoint(40, 32), QVector3D(3, 12, 4));
        drawSkinBox(QVector3D(3.5f, 12.5f, 4.5f), QVector3D(5.5f, -6, 0), QPoint(48, 48), QVector3D(3, 12, 4));
    } else {
        drawSkinBox(QVector3D(4.5f, 12.5f, 4.5f), QVector3D(-6, -6, 0), QPoint(40, 32), QVector3D(4, 12, 4));
        drawSkinBox(QVector3D(4.5f, 12.5f, 4.5f), QVector3D(6, -6, 0), QPoint(48, 48), QVector3D(4, 12, 4));
    }

    if (!m_capeTexture.isNull()) {
        QMatrix4x4 capeTransform;
        capeTransform.rotate(10.8f, QVector3D(1, 0, 0));
        capeTransform.rotate(180.0f, QVector3D(0, 1, 0));
        renderBox(ctx, QVector3D(10, 16, 1), QVector3D(0, -8, 2.5f), QPoint(0, 0),
                  QVector3D(10, 16, 1), m_capeTexture, capeTransform);
    }
}

void SkinPreview3D::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        QQuickPaintedItem::mousePressEvent(event);
        return;
    }
    m_lastMousePosition = event->position();
    m_dragging = true;
    setKeepMouseGrab(true);
    setCursor(Qt::ClosedHandCursor);
    event->accept();
}

void SkinPreview3D::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_dragging || !(event->buttons() & Qt::LeftButton)) {
        QQuickPaintedItem::mouseMoveEvent(event);
        return;
    }

    const QPointF delta = event->position() - m_lastMousePosition;
    m_lastMousePosition = event->position();
    m_yaw += static_cast<float>(delta.x()) * 0.55f;
    m_pitch = std::clamp(m_pitch + static_cast<float>(delta.y()) * 0.45f, kMinPitch, kMaxPitch);
    if (m_yaw > 360.0f)
        m_yaw -= 360.0f;
    else if (m_yaw < 0.0f)
        m_yaw += 360.0f;

    invalidate();
    event->accept();
}

void SkinPreview3D::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
        setKeepMouseGrab(false);
        setCursor(Qt::OpenHandCursor);
        event->accept();
        return;
    }
    QQuickPaintedItem::mouseReleaseEvent(event);
}

void SkinPreview3D::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        resetView();
        event->accept();
        return;
    }
    QQuickPaintedItem::mouseDoubleClickEvent(event);
}

void SkinPreview3D::wheelEvent(QWheelEvent* event)
{
    const int delta = event->angleDelta().y();
    if (delta == 0) {
        event->ignore();
        return;
    }
    const float steps = static_cast<float>(delta) / 120.0f;
    m_zoom = std::clamp(m_zoom * std::pow(0.88f, steps), kMinZoom, kMaxZoom);
    invalidate();
    event->accept();
}
