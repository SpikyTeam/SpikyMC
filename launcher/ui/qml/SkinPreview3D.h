// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Lightweight software 3D preview of a Minecraft skin and cape.
 */

#pragma once

#include <QImage>
#include <QPointF>
#include <QQuickPaintedItem>
#include <QString>
#include <vector>

/*!
 * Renders the selected skin texture as a small 3D player model using a CPU
 * rasterizer.  It works with the Qt Quick software backend as well as with
 * hardware backends, needs no OpenGL context and is intentionally much
 * lighter than a full Qt Quick 3D scene.
 */
class SkinPreview3D : public QQuickPaintedItem {
    Q_OBJECT

    Q_PROPERTY(QString skinKey READ skinKey WRITE setSkinKey NOTIFY skinKeyChanged)
    Q_PROPERTY(QString skinModel READ skinModel WRITE setSkinModel NOTIFY skinModelChanged)
    Q_PROPERTY(QString capeId READ capeId WRITE setCapeId NOTIFY capeIdChanged)
    Q_PROPERTY(int revision READ revision WRITE setRevision NOTIFY revisionChanged)

   public:
    explicit SkinPreview3D(QQuickItem* parent = nullptr);
    ~SkinPreview3D() override = default;

    QString skinKey() const { return m_skinKey; }
    void setSkinKey(const QString& key);

    QString skinModel() const { return m_skinModel; }
    void setSkinModel(const QString& model);

    QString capeId() const { return m_capeId; }
    void setCapeId(const QString& id);

    int revision() const { return m_revision; }
    void setRevision(int revision);

    void paint(QPainter* painter) override;

    Q_INVOKABLE void resetView();

   signals:
    void skinKeyChanged();
    void skinModelChanged();
    void capeIdChanged();
    void revisionChanged();

   protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

   private:
    void reloadTextures();
    void invalidate();
    void renderScene(QImage& target);

    QString m_skinKey;
    QString m_skinModel = QStringLiteral("classic");
    QString m_capeId;
    int m_revision = 0;

    QImage m_skinTexture;
    QImage m_capeTexture;
    QImage m_frame;
    std::vector<float> m_depthBuffer;
    bool m_frameDirty = true;

    float m_yaw = 65.0f;
    float m_pitch = 10.0f;
    float m_zoom = 1.0f;
    QPointF m_lastMousePosition;
    bool m_dragging = false;
};
