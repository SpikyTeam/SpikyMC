// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Image providers used by the QML interface for instance icons and account faces.
 */

#include "ImageProviders.h"

#include <algorithm>
#include <QHash>
#include <QMutex>
#include <QMutexLocker>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QRegularExpression>
#include <QUrlQuery>
#include <QSvgRenderer>
#include <QtMath>

#include "qrencode.h"

#include "Application.h"
#include "icons/IconList.h"
#include "InstanceList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"

namespace {
QSize targetSize(const QSize& requestedSize)
{
    if (requestedSize.isValid() && requestedSize.width() > 0)
        return requestedSize.expandedTo(QSize(16, 16));
    return QSize(128, 128);
}

QPixmap emptyPixmap(const QSize& size)
{
    QPixmap pixmap(size);
    pixmap.fill(Qt::transparent);
    return pixmap;
}

QHash<QString, QImage>& skinImageRegistry()
{
    static QHash<QString, QImage> images;
    return images;
}

QMutex& skinImageMutex()
{
    static QMutex mutex;
    return mutex;
}
}  // namespace

void SkinImageStore::setImage(const QString& key, const QImage& image)
{
    QMutexLocker locker(&skinImageMutex());
    skinImageRegistry().insert(key, image);
}

void SkinImageStore::removeImage(const QString& key)
{
    QMutexLocker locker(&skinImageMutex());
    skinImageRegistry().remove(key);
}

QImage SkinImageStore::image(const QString& key)
{
    QMutexLocker locker(&skinImageMutex());
    return skinImageRegistry().value(key);
}

InstanceIconProvider::InstanceIconProvider() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}

QPixmap InstanceIconProvider::requestPixmap(const QString& id, QSize* size, const QSize& requestedSize)
{
    const QSize outSize = targetSize(requestedSize);
    if (size)
        *size = outSize;

    // "key/<iconKey>" addresses an icon by its theme key (used by the new
    // instance and icon picker dialogs), plain ids address an instance.
    if (id.startsWith(QStringLiteral("key/"))) {
        const QString key = id.mid(4).section(QLatin1Char('?'), 0, 0);
        const QPixmap pixmap = APPLICATION->icons()->getIcon(key).pixmap(outSize);
        return pixmap.isNull() ? emptyPixmap(outSize) : pixmap;
    }

    const QString instanceId = id.section(QLatin1Char('?'), 0, 0);
    auto* instance = APPLICATION->instances()->getInstanceById(instanceId);
    if (!instance)
        return emptyPixmap(outSize);

    const QIcon icon = APPLICATION->icons()->getIcon(instance->iconKey());
    const QPixmap pixmap = icon.pixmap(outSize);
    if (pixmap.isNull())
        return emptyPixmap(outSize);
    return pixmap;
}

AccountFaceProvider::AccountFaceProvider() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}

QPixmap AccountFaceProvider::requestPixmap(const QString& id, QSize* size, const QSize& requestedSize)
{
    const QSize outSize = targetSize(requestedSize);
    if (size)
        *size = outSize;

    const QString accountId = id.section(QLatin1Char('?'), 0, 0);
    auto* accounts = APPLICATION->accounts();
    for (int i = 0; i < accounts->count(); i++) {
        const auto account = accounts->at(i);
        if (!account || account->internalId() != accountId)
            continue;

        const QPixmap face = account->getFace(outSize.width(), outSize.height());
        if (face.isNull())
            return emptyPixmap(outSize);

        // Round the face so it drops straight into Material 3 avatars.
        QPixmap rounded(outSize);
        rounded.fill(Qt::transparent);
        QPainter painter(&rounded);
        painter.setRenderHint(QPainter::Antialiasing);
        QPainterPath path;
        path.addEllipse(0, 0, outSize.width(), outSize.height());
        painter.setClipPath(path);
        painter.drawPixmap(0, 0, face.scaled(outSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        painter.end();
        return rounded;
    }
    return emptyPixmap(outSize);
}

SvgIconProvider::SvgIconProvider() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}

QPixmap SvgIconProvider::requestPixmap(const QString& id, QSize* size, const QSize& requestedSize)
{
    const QString cacheKey = id + QLatin1Char('|') + QString::number(requestedSize.width()) + QLatin1Char('x') +
                             QString::number(requestedSize.height());
    auto cached = m_cache.constFind(cacheKey);
    if (cached != m_cache.constEnd()) {
        if (size)
            *size = cached->size();
        return *cached;
    }

    const QStringList parts = id.split(QLatin1Char('?'));
    QString name = parts.value(0);
    if (name.endsWith(QStringLiteral(".svg")))
        name.chop(4);
    // Guard against path traversal; icon names are simple file stems.
    name.remove(QRegularExpression(QStringLiteral("[^A-Za-z0-9_]")));

    QColor color(Qt::black);
    for (int i = 1; i < parts.size(); i++) {
        const QString query = QUrl::fromPercentEncoding(parts.at(i).toUtf8());
        for (const QString& pair : query.split(QLatin1Char('&'), Qt::SkipEmptyParts)) {
            const int equals = pair.indexOf(QLatin1Char('='));
            if (equals <= 0)
                continue;
            if (pair.left(equals) == QStringLiteral("c"))
                color = QColor(pair.mid(equals + 1));
        }
    }
    if (!color.isValid())
        color = QColor(Qt::black);

    const QSize outSize = targetSize(requestedSize);
    if (size)
        *size = outSize;

    QSvgRenderer renderer(QStringLiteral(":/qml/icons/%1.svg").arg(name));
    if (!renderer.isValid())
        return emptyPixmap(outSize);

    QImage image(outSize, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    renderer.render(&painter, QRectF(QPointF(0, 0), QSizeF(outSize)));
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(image.rect(), color);
    painter.end();

    const QPixmap pixmap = QPixmap::fromImage(image);
    if (m_cache.size() > 256)
        m_cache.clear();
    m_cache.insert(cacheKey, pixmap);
    return pixmap;
}

QrCodeProvider::QrCodeProvider() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}

QPixmap QrCodeProvider::requestPixmap(const QString& id, QSize* size, const QSize& requestedSize)
{
    QSize outSize = targetSize(requestedSize);
    if (outSize.width() > 512 || outSize.height() > 512)
        outSize.scale(512, 512, Qt::KeepAspectRatio);
    if (size)
        *size = outSize;

    QPixmap pixmap(outSize);
    pixmap.fill(Qt::white);

    const QString rawId = id.section(QLatin1Char('?'), 0, 0);
    const QString payload = QUrl::fromPercentEncoding(rawId.toUtf8());
    if (payload.isEmpty())
        return pixmap;

    QRcode* qr = QRcode_encodeString(payload.toUtf8().constData(), 0, QR_ECLEVEL_M, QR_MODE_8, 1);
    if (!qr)
        return pixmap;

    const int quiet = 4;
    const int modules = qr->width + quiet * 2;
    const double scale = std::min(outSize.width(), outSize.height()) / double(modules);
    const double offsetX = (outSize.width() - qr->width * scale) / 2.0;
    const double offsetY = (outSize.height() - qr->width * scale) / 2.0;

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::black);
    for (int y = 0; y < qr->width; ++y) {
        for (int x = 0; x < qr->width; ++x) {
            if (qr->data[y * qr->width + x] & 1) {
                const QRectF module(offsetX + x * scale, offsetY + y * scale, scale + 0.05, scale + 0.05);
                painter.drawRect(module);
            }
        }
    }
    painter.end();
    QRcode_free(qr);
    return pixmap;
}

SkinImageProvider::SkinImageProvider() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}

QPixmap SkinImageProvider::requestPixmap(const QString& id, QSize* size, const QSize& requestedSize)
{
    const QSize outSize = targetSize(requestedSize);
    if (size)
        *size = outSize;

    QString decoded = QUrl::fromPercentEncoding(id.section(QLatin1Char('?'), 0, 0).toUtf8());
    if (decoded.isEmpty())
        return emptyPixmap(outSize);

    QImage image = SkinImageStore::image(decoded);
    if (image.isNull() && decoded != id.section(QLatin1Char('?'), 0, 0)) {
        // The query may have been passed through encoded; try the raw id too.
        decoded = id.section(QLatin1Char('?'), 0, 0);
        image = SkinImageStore::image(decoded);
    }
    if (image.isNull())
        return emptyPixmap(outSize);

    if (decoded.startsWith(QStringLiteral("capepreview/"))) {
        if (image.width() >= 22 && image.height() >= 17)
            image = image.copy(1, 1, 10, 16);
    }

    const QImage scaled = image.scaled(outSize, Qt::KeepAspectRatio, Qt::FastTransformation);
    QPixmap pixmap(outSize);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.drawImage((outSize.width() - scaled.width()) / 2, (outSize.height() - scaled.height()) / 2, scaled);
    painter.end();
    return pixmap;
}
