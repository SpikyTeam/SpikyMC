// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Image providers used by the QML interface for instance icons and account faces.
 */

#pragma once

#include <QHash>
#include <QImage>
#include <QPixmap>
#include <QQuickImageProvider>
#include <QSize>

/*!
 * Process-wide image registry for the QML skin manager.  The controller parses
 * skin textures and capes on the main thread and publishes the resulting
 * images here; the image provider then serves them to Qt Quick without
 * touching SkinList from the render thread.
 */
class SkinImageStore {
   public:
    static void setImage(const QString& key, const QImage& image);
    static void removeImage(const QString& key);
    static QImage image(const QString& key);
};

class InstanceIconProvider : public QQuickImageProvider {
   public:
    InstanceIconProvider();

    QPixmap requestPixmap(const QString& id, QSize* size, const QSize& requestedSize) override;
};

class AccountFaceProvider : public QQuickImageProvider {
   public:
    AccountFaceProvider();

    QPixmap requestPixmap(const QString& id, QSize* size, const QSize& requestedSize) override;
};

/*!
 * Renders a bundled Material Symbols SVG and tints it with the requested
 * colour.  Doing the tint server-side keeps the QML interface free of
 * shader-based effects, so it renders identically with every Qt Quick
 * backend (including the software fallback).
 */
class SvgIconProvider : public QQuickImageProvider {
   public:
    SvgIconProvider();

    QPixmap requestPixmap(const QString& id, QSize* size, const QSize& requestedSize) override;

   private:
    QHash<QString, QPixmap> m_cache;
};

/*!
 * Renders QR codes for the device-code sign-in flow.  The image id is the
 * percent-encoded payload, optionally followed by a query string.
 */
class QrCodeProvider : public QQuickImageProvider {
   public:
    QrCodeProvider();

    QPixmap requestPixmap(const QString& id, QSize* size, const QSize& requestedSize) override;
};

/*!
 * Serves skin previews, textures and capes that were published to
 * SkinImageStore.  Image ids use the form "preview/<name>",
 * "texture/<name>", "cape/<id>" or "capepreview/<id>", with the name part
 * percent-encoded.
 */
class SkinImageProvider : public QQuickImageProvider {
   public:
    SkinImageProvider();

    QPixmap requestPixmap(const QString& id, QSize* size, const QSize& requestedSize) override;
};
