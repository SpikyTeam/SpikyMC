// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-facing controller for the skin and cape manager.
 */

#include "SkinController.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QSet>
#include <QTimer>
#include <QUuid>
#include <QUrl>

#include <utility>

#include "Application.h"
#include "DesktopServices.h"
#include "FileSystem.h"
#include "ImageProviders.h"
#include "SkinListModel.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/Parsers.h"
#include "minecraft/skins/SkinList.h"
#include "minecraft/skins/SkinModel.h"
#include "minecraft/skins/SkinRequests.h"
#include "net/Request.h"
#include "settings/SettingsObject.h"
#include "tasks/Task.h"

namespace {
MinecraftAccountPtr findAccount(const QString& internalId)
{
    auto* accounts = APPLICATION->accounts();
    for (int i = 0; i < accounts->count(); ++i) {
        const auto account = accounts->at(i);
        if (account && account->internalId() == internalId)
            return account;
    }
    return MinecraftAccountPtr();
}

QString providerName(AccountType type)
{
    switch (type) {
        case AccountType::MSA:
            return QStringLiteral("msa");
        case AccountType::Ely:
            return QStringLiteral("ely");
        case AccountType::Offline:
            return QStringLiteral("offline");
    }
    return QStringLiteral("unknown");
}
}  // namespace

SkinController::SkinController(QWidget* parentWidget, QObject* parent)
    : QObject(parent), m_parentWidget(parentWidget), m_model(new SkinListModel(this))
{
    connect(m_model, &SkinListModel::changed, this, &SkinController::onSkinsChanged);
}

SkinController::~SkinController()
{
    if (m_job) {
        m_job->disconnect(this);
        m_job->abort();
        m_job.reset();
    }
    if (m_capeJob) {
        m_capeJob->disconnect(this);
        m_capeJob->abort();
        m_capeJob.reset();
    }
    if (m_model) {
        delete m_model;
        m_model = nullptr;
    }
    clearCapeImages();
    if (m_skinList) {
        m_skinList->disconnect(this);
        m_skinList->stopWatching();
        delete m_skinList;
        m_skinList = nullptr;
    }
}

QString SkinController::skinsDirectory() const
{
    QString configured = APPLICATION->settings()->get("SkinsDir").toString();
    if (configured.isEmpty())
        configured = QStringLiteral("skins");
    const QDir dir(configured);
    if (dir.isAbsolute())
        return QDir::cleanPath(configured);
    return QDir::cleanPath(QDir::current().absoluteFilePath(configured));
}

void SkinController::clearCapeImages()
{
    for (const QString& key : std::as_const(m_registeredCapeKeys))
        SkinImageStore::removeImage(key);
    m_registeredCapeKeys.clear();
}

void SkinController::registerCapeImage(const QString& id, const QImage& image)
{
    if (id.isEmpty() || image.isNull())
        return;
    const QString rawKey = QStringLiteral("cape/") + id;
    const QString previewKey = QStringLiteral("capepreview/") + id;
    SkinImageStore::setImage(rawKey, image);
    SkinImageStore::setImage(previewKey, image);
    if (!m_registeredCapeKeys.contains(rawKey))
        m_registeredCapeKeys.append(rawKey);
    if (!m_registeredCapeKeys.contains(previewKey))
        m_registeredCapeKeys.append(previewKey);
}

void SkinController::openFor(const QString& internalId)
{
    auto account = findAccount(internalId);
    if (!account)
        return;
    if (account->accountType() == AccountType::Offline) {
        emit errorOccurred(tr("Skins unavailable"),
                           tr("Offline accounts cannot change their skin or cape online."));
        return;
    }
    if (account->isActive()) {
        emit errorOccurred(tr("Account busy"),
                           tr("Wait for the current account operation to finish before managing skins."));
        return;
    }

    if (m_job) {
        m_job->disconnect(this);
        m_job->abort();
        releaseCurrentJob();
    }
    if (m_capeJob) {
        m_capeJob->disconnect(this);
        m_capeJob->abort();
        releaseCapeJob();
    }
    setBusy(false);

    m_account = account;
    m_accountId = account->internalId();
    m_accountName = account->profileName();
    m_provider = providerName(account->accountType());
    m_selectedKey.clear();
    m_selectedName.clear();
    m_selectedModel = QStringLiteral("classic");
    m_selectedCapeId.clear();

    if (m_skinList) {
        m_model->setSkinList(nullptr);
        m_skinList->disconnect(this);
        m_skinList->stopWatching();
        delete m_skinList;
        m_skinList = nullptr;
    }

    const QString dir = skinsDirectory();
    m_skinList = new SkinList(this, dir, account);
    m_skinList->startWatching();
    m_model->setSkinList(m_skinList);
    m_model->setCurrentSkinUrl(account->accountData()->minecraftProfile.skin.url);

    emit accountChanged();
    setupCapes(true);
    ensureSelection();
    m_revision++;
    emit revisionChanged();
    emit openRequested();
}

void SkinController::close()
{
    if (m_skinList) {
        m_skinList->save();
        m_skinList->stopWatching();
    }
}

void SkinController::setupCapes(bool allowDownload)
{
    clearCapeImages();
    m_capes.clear();
    m_capeImages.clear();
    m_pendingCapeIds.clear();
    if (!m_skinList || !m_account)
        return;

    auto& profile = m_account->accountData()->minecraftProfile;
    const QString capesDir = FS::PathCombine(m_skinList->getDir(), QStringLiteral("capes"));
    FS::ensureFolderPathExists(capesDir);

    QVariantMap noCape;
    noCape.insert(QStringLiteral("id"), QString());
    noCape.insert(QStringLiteral("alias"), tr("No cape"));
    noCape.insert(QStringLiteral("hasImage"), false);
    m_capes.append(noCape);

    NetJob::Ptr job;
    for (auto it = profile.capes.constBegin(); it != profile.capes.constEnd(); ++it) {
        const Cape& cape = it.value();
        if (cape.id.isEmpty())
            continue;
        const QString path = FS::PathCombine(capesDir, cape.id + QStringLiteral(".png"));
        QImage image;
        if (!cape.data.isEmpty()) {
            if (image.loadFromData(cape.data, "PNG")) {
                if (!QFileInfo::exists(path))
                    image.save(path);
            }
        }
        if (image.isNull() && QFileInfo::exists(path))
            image.load(path);

        if (image.isNull() && allowDownload && !cape.url.isEmpty()) {
            if (!job) {
                job = makeShared<NetJob>(tr("Download capes"), APPLICATION->network());
                job->setAskRetry(false);
            }
            job->addNetAction(Net::Request::makeFile(QUrl(cape.url), path));
            m_pendingCapeIds.append(cape.id);
        }

        if (!image.isNull()) {
            m_capeImages.insert(cape.id, image);
            registerCapeImage(cape.id, image);
        }

        QVariantMap entry;
        entry.insert(QStringLiteral("id"), cape.id);
        entry.insert(QStringLiteral("alias"), cape.alias.isEmpty() ? cape.id : cape.alias);
        entry.insert(QStringLiteral("hasImage"), !image.isNull());
        m_capes.append(entry);
    }

    emit capesChanged();

    if (job) {
        m_capeJob = job;
        connect(job.get(), &Task::finished, this, [this] {
            releaseCapeJob();
            // Reload cape images from disk; do not schedule another download.
            setupCapes(false);
            if (m_skinList)
                m_model->refresh();
        });
        job->start();
    } else {
        m_capeJob.reset();
    }
}

void SkinController::setBusy(bool busy, const QString& text)
{
    if (m_busy == busy && m_busyText == text)
        return;
    m_busy = busy;
    m_busyText = text;
    emit busyChanged();
}

void SkinController::releaseCurrentJob()
{
    auto old = m_job;
    m_job.reset();
    if (old) {
        QTimer::singleShot(0, this, [old]() mutable { old.reset(); });
    }
}

void SkinController::releaseCapeJob()
{
    auto old = m_capeJob;
    m_capeJob.reset();
    if (old) {
        QTimer::singleShot(0, this, [old]() mutable { old.reset(); });
    }
}

void SkinController::reportFailure(const QString& title, const QString& message)
{
    setBusy(false);
    emit errorOccurred(title, message);
}

void SkinController::ensureSelection()
{
    if (!m_skinList)
        return;
    if (!m_selectedKey.isEmpty() && m_skinList->skin(m_selectedKey))
        return;

    int row = m_skinList->getSelectedAccountSkin();
    if (row < 0 && m_skinList->rowCount() > 0)
        row = 0;
    if (row < 0) {
        setSelection({});
        return;
    }
    const QString key = m_skinList->data(m_skinList->index(row, 0), Qt::DisplayRole).toString();
    setSelection(key);
}

void SkinController::setSelection(const QString& key)
{
    QString newName;
    QString newModel = QStringLiteral("classic");
    QString newCape;
    if (m_skinList && !key.isEmpty()) {
        if (const SkinModel* skin = m_skinList->skin(key)) {
            newName = skin->name();
            newModel = skin->getModel() == SkinModel::SLIM ? QStringLiteral("slim") : QStringLiteral("classic");
            newCape = skin->getCapeId();
        }
    }
    if (m_selectedKey == key && m_selectedName == newName && m_selectedModel == newModel &&
        m_selectedCapeId == newCape)
        return;
    m_selectedKey = key;
    m_selectedName = newName;
    m_selectedModel = newModel;
    m_selectedCapeId = newCape;
    m_revision++;
    emit selectionChanged();
    emit revisionChanged();
}

void SkinController::refreshSelectionFromSkin()
{
    if (m_selectedKey.isEmpty()) {
        ensureSelection();
        return;
    }
    const SkinModel* skin = m_skinList ? m_skinList->skin(m_selectedKey) : nullptr;
    if (!skin) {
        ensureSelection();
        return;
    }
    const QString newName = skin->name();
    const QString newModel = skin->getModel() == SkinModel::SLIM ? QStringLiteral("slim") : QStringLiteral("classic");
    const QString newCape = skin->getCapeId();
    if (m_selectedName == newName && m_selectedModel == newModel && m_selectedCapeId == newCape)
        return;
    m_selectedName = newName;
    m_selectedModel = newModel;
    m_selectedCapeId = newCape;
    m_revision++;
    emit selectionChanged();
    emit revisionChanged();
}

void SkinController::onSkinsChanged()
{
    m_revision++;
    emit revisionChanged();
    if (!m_skinList)
        return;
    if (!m_selectedKey.isEmpty() && !m_skinList->skin(m_selectedKey))
        ensureSelection();
    else if (m_selectedKey.isEmpty())
        ensureSelection();
    else
        refreshSelectionFromSkin();
}

void SkinController::selectSkin(const QString& key)
{
    if (!m_skinList || !m_skinList->skin(key))
        return;
    setSelection(key);
}

void SkinController::setSkinModel(const QString& model)
{
    if (!m_skinList)
        return;
    SkinModel* skin = m_skinList->skin(m_selectedKey);
    if (!skin)
        return;
    const bool slim = model == QStringLiteral("slim");
    skin->setModel(slim ? SkinModel::SLIM : SkinModel::CLASSIC);
    m_selectedModel = slim ? QStringLiteral("slim") : QStringLiteral("classic");
    m_skinList->save();
    m_model->refresh();
    emit selectionChanged();
}

void SkinController::setSkinCape(const QString& capeId)
{
    if (!m_skinList)
        return;
    SkinModel* skin = m_skinList->skin(m_selectedKey);
    if (!skin)
        return;
    skin->setCapeId(capeId);
    m_selectedCapeId = capeId;
    m_skinList->save();
    m_model->refresh();
    emit selectionChanged();
}

void SkinController::browseAndInstallSkin()
{
    if (m_busy || !m_skinList)
        return;
    const QString path = QFileDialog::getOpenFileName(m_parentWidget, tr("Select Skin Texture"), QString(),
                                                      tr("PNG images (*.png)"));
    if (path.isEmpty())
        return;
    installSkinFile(path);
}

void SkinController::installSkinFile(const QString& path, const QString& preferredName)
{
    if (!m_skinList)
        return;
    if (!SkinModel(path).isValid()) {
        emit errorOccurred(tr("Selected file is not a valid skin"),
                           tr("Skin images must be 64x64 or 64x32 pixel PNG files."));
        return;
    }

    QSet<QString> existing;
    for (int row = 0; row < m_skinList->rowCount(); ++row)
        existing.insert(m_skinList->data(m_skinList->index(row, 0), Qt::DisplayRole).toString());

    const QString error = m_skinList->installSkin(path, preferredName);
    if (!error.isEmpty()) {
        emit errorOccurred(tr("Selected file is not a valid skin"), error);
        return;
    }
    m_skinList->reload();
    for (int row = 0; row < m_skinList->rowCount(); ++row) {
        const QString key = m_skinList->data(m_skinList->index(row, 0), Qt::DisplayRole).toString();
        if (!existing.contains(key)) {
            setSelection(key);
            break;
        }
    }
    m_model->refresh();
    emit toastRequested(tr("Skin added to the library"));
}

void SkinController::downloadSkinFromUrl(const QString& rawUrl)
{
    if (m_busy || !m_skinList)
        return;
    const QString text = rawUrl.trimmed();
    const QUrl url(text);
    if (!url.isValid() || url.scheme().isEmpty() ||
        (url.scheme() != QStringLiteral("http") && url.scheme() != QStringLiteral("https"))) {
        emit errorOccurred(tr("Invalid URL"), tr("Enter a valid http or https link to a PNG skin."));
        return;
    }

    const QString tempPath = FS::PathCombine(
        m_skinList->getDir(), QStringLiteral(".download-%1.tmp").arg(QUuid::createUuid().toString(QUuid::Id128)));
    NetJob::Ptr job = makeShared<NetJob>(tr("Download skin"), APPLICATION->network());
    job->setAskRetry(false);
    auto request = Net::Request::makeFile(url, tempPath);
    Net::Request::Ptr requestRef = request;
    job->addNetAction(request);

    setBusy(true, tr("Downloading skin…"));
    m_job = job;
    connect(job.get(), &Task::finished, this, [this, requestRef, tempPath, url] {
        const bool failed = !m_job || !m_job->wasSuccessful() || requestRef->error() != QNetworkReply::NoError;
        const QString reason = m_job ? m_job->failReason() : QString();
        releaseCurrentJob();
        if (failed) {
            QFile::remove(tempPath);
            reportFailure(tr("Skin download failed"),
                          reason.isEmpty() ? tr("Unable to download the skin from %1.").arg(url.toString()) : reason);
            return;
        }
        SkinModel check(tempPath);
        if (!check.isValid()) {
            QFile::remove(tempPath);
            reportFailure(tr("URL is not a valid skin"),
                          tr("Skin images must be 64x64 or 64x32 pixel PNG files."));
            return;
        }
        QString suggested = QFileInfo(url.path()).completeBaseName();
        if (suggested.isEmpty())
            suggested = QStringLiteral("downloaded-skin");
        QSet<QString> existing;
        for (int row = 0; row < m_skinList->rowCount(); ++row)
            existing.insert(m_skinList->data(m_skinList->index(row, 0), Qt::DisplayRole).toString());
        const QString installError = m_skinList ? m_skinList->installSkin(tempPath, suggested + QStringLiteral(".png"))
                                                : tr("No skin library is open.");
        QFile::remove(tempPath);
        if (!installError.isEmpty()) {
            reportFailure(tr("Could not add skin"), installError);
            return;
        }
        m_skinList->reload();
        for (int row = 0; row < m_skinList->rowCount(); ++row) {
            const QString key = m_skinList->data(m_skinList->index(row, 0), Qt::DisplayRole).toString();
            if (!existing.contains(key)) {
                setSelection(key);
                break;
            }
        }
        m_model->refresh();
        setBusy(false);
        emit toastRequested(tr("Skin downloaded and added to the library"));
    });
    job->start();
}

void SkinController::downloadSkinByUsername(const QString& rawUsername)
{
    if (m_busy || !m_skinList)
        return;
    const QString username = rawUsername.trimmed();
    static const QRegularExpression validName(QStringLiteral("^[A-Za-z0-9_]{3,16}$"));
    if (!validName.match(username).hasMatch()) {
        emit errorOccurred(tr("Invalid username"),
                           tr("Minecraft usernames must be 3-16 characters and contain only letters, numbers and underscores."));
        return;
    }

    setBusy(true, tr("Looking up %1…").arg(username));
    NetJob::Ptr job = makeShared<NetJob>(tr("Look up Minecraft profile"), APPLICATION->network());
    job->setAskRetry(false);
    const QUrl lookupUrl(QStringLiteral("https://api.minecraftservices.com/minecraft/profile/lookup/name/") +
                         QString::fromLatin1(QUrl::toPercentEncoding(username)));
    auto [request, response] = Net::Request::makeByteArray(lookupUrl);
    Net::Request::Ptr requestRef = request;
    QByteArray* responseRef = response;
    job->addNetAction(request);
    m_job = job;
    connect(job.get(), &Task::finished, this, [this, requestRef, responseRef, username] {
        const bool failed = !m_job || !m_job->wasSuccessful() || requestRef->error() != QNetworkReply::NoError;
        const QString reason = m_job ? m_job->failReason() : QString();
        releaseCurrentJob();
        if (failed) {
            reportFailure(tr("Username not found"),
                          tr("Could not look up the Minecraft profile for \"%1\"%2.")
                              .arg(username, reason.isEmpty() ? QString() : QStringLiteral(": ") + reason));
            return;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(*responseRef);
        const QString id = doc.isObject() ? doc.object().value(QStringLiteral("id")).toString() : QString();
        if (id.isEmpty()) {
            reportFailure(tr("Username not found"),
                          tr("No Minecraft profile was found for \"%1\".").arg(username));
            return;
        }

        NetJob::Ptr profileJob = makeShared<NetJob>(tr("Download Minecraft profile"), APPLICATION->network());
        profileJob->setAskRetry(false);
        const QUrl profileUrl(QStringLiteral("https://sessionserver.mojang.com/session/minecraft/profile/") + id);
        auto [profileRequest, profileResponse] = Net::Request::makeByteArray(profileUrl);
        Net::Request::Ptr profileRequestRef = profileRequest;
        QByteArray* profileResponseRef = profileResponse;
        profileJob->addNetAction(profileRequest);
        m_job = profileJob;
        connect(profileJob.get(), &Task::finished, this, [this, profileRequestRef, profileResponseRef, username] {
            const bool profileFailed = !m_job || !m_job->wasSuccessful() ||
                                       profileRequestRef->error() != QNetworkReply::NoError;
            const QString reason = m_job ? m_job->failReason() : QString();
            releaseCurrentJob();
            if (profileFailed) {
                reportFailure(tr("Username not found"),
                              tr("Could not load the Minecraft profile for \"%1\"%2.")
                                  .arg(username, reason.isEmpty() ? QString() : QStringLiteral(": ") + reason));
                return;
            }
            MinecraftProfile mcProfile;
            if (!Parsers::parseMinecraftProfileMojang(*profileResponseRef, mcProfile) ||
                mcProfile.skin.url.isEmpty()) {
                reportFailure(tr("Username not found"),
                              tr("The Minecraft profile for \"%1\" has no skin.").arg(username));
                return;
            }

            const QString path = FS::PathCombine(m_skinList ? m_skinList->getDir() : QString(),
                                                 username + QStringLiteral(".png"));
            NetJob::Ptr downloadJob = makeShared<NetJob>(tr("Download user skin"), APPLICATION->network());
            downloadJob->setAskRetry(false);
            auto downloadRequest = Net::Request::makeFile(QUrl(mcProfile.skin.url), path);
            Net::Request::Ptr downloadRequestRef = downloadRequest;
            downloadJob->addNetAction(downloadRequest);
            m_job = downloadJob;
            connect(downloadJob.get(), &Task::finished, this,
                    [this, downloadRequestRef, username, mcProfile, path] {
                        const bool downloadFailed = !m_job || !m_job->wasSuccessful() ||
                                                    downloadRequestRef->error() != QNetworkReply::NoError;
                        const QString reason = m_job ? m_job->failReason() : QString();
                        releaseCurrentJob();
                        if (downloadFailed) {
                            reportFailure(tr("Could not download skin"),
                                          reason.isEmpty() ? tr("Unable to download the skin for \"%1\".").arg(username)
                                                           : reason);
                            return;
                        }
                        if (!m_skinList) {
                            reportFailure(tr("Could not add skin"), tr("No skin library is open."));
                            return;
                        }
                        m_skinList->reload();
                        SkinModel* skin = m_skinList->skin(username);
                        if (!skin || !skin->isValid()) {
                            QFile::remove(path);
                            m_skinList->reload();
                            reportFailure(tr("Username not found"),
                                          tr("The downloaded file for \"%1\" is not a valid Minecraft skin.").arg(username));
                            return;
                        }
                        skin->setModel(mcProfile.skin.variant.toUpper() == QStringLiteral("SLIM") ? SkinModel::SLIM
                                                                                                    : SkinModel::CLASSIC);
                        skin->setURL(mcProfile.skin.url);
                        if (!mcProfile.currentCape.isEmpty() && m_capeImages.contains(mcProfile.currentCape))
                            skin->setCapeId(mcProfile.currentCape);
                        m_skinList->save();
                        m_model->refresh();
                        setSelection(username);
                        setBusy(false);
                        emit toastRequested(tr("Skin added from %1").arg(username));
                    });
            downloadJob->start();
            setBusy(true, tr("Downloading skin…"));
        });
        profileJob->start();
        setBusy(true, tr("Loading profile…"));
    });
    job->start();
}

void SkinController::renameSkin(const QString& key, const QString& rawName)
{
    if (!m_skinList)
        return;
    const QString newName = rawName.trimmed();
    if (newName.isEmpty()) {
        emit errorOccurred(tr("Invalid name"), tr("Enter a name for the skin."));
        return;
    }
    if (newName.contains(QLatin1Char('/')) || newName.contains(QLatin1Char('\\'))) {
        emit errorOccurred(tr("Invalid name"), tr("Skin names cannot contain path separators."));
        return;
    }
    const int row = m_skinList->getSkinIndex(key);
    if (row < 0)
        return;
    if (!m_skinList->setData(m_skinList->index(row, 0), newName, Qt::EditRole)) {
        emit errorOccurred(tr("Rename failed"), tr("A skin named \"%1\" already exists.").arg(newName));
        return;
    }
    if (m_selectedKey == key) {
        m_selectedKey = newName;
        m_selectedName = newName;
        emit selectionChanged();
    }
    m_skinList->reload();
    refreshSelectionFromSkin();
    m_model->refresh();
    emit toastRequested(tr("Skin renamed to %1").arg(newName));
}

void SkinController::deleteSkin(const QString& key)
{
    if (!m_skinList)
        return;
    if (key.isEmpty() || !m_skinList->skin(key))
        return;
    const int index = m_skinList->getSkinIndex(key);
    if (index == m_skinList->getSelectedAccountSkin()) {
        emit errorOccurred(tr("Cannot delete skin"), tr("The skin that is currently in use cannot be deleted."));
        return;
    }
    if (!m_skinList->deleteSkin(key, true) && !m_skinList->deleteSkin(key, false)) {
        emit errorOccurred(tr("Delete failed"), tr("The skin file could not be deleted."));
        return;
    }
    if (m_selectedKey == key) {
        m_selectedKey.clear();
        m_selectedName.clear();
    }
    m_model->refresh();
    ensureSelection();
    emit toastRequested(tr("Skin deleted"));
}

void SkinController::applySelectedSkin()
{
    if (m_busy || !m_skinList || !m_account)
        return;
    SkinModel* skin = m_skinList->skin(m_selectedKey);
    if (!skin) {
        emit errorOccurred(tr("Skin upload"), tr("Select a skin to apply first."));
        return;
    }
    if (!QFileInfo::exists(skin->getPath())) {
        emit errorOccurred(tr("Skin upload"), tr("Skin file does not exist!"));
        return;
    }
    if (m_account->isActive()) {
        emit errorOccurred(tr("Account busy"),
                           tr("Wait for the current account operation to finish before changing the skin."));
        return;
    }
    if (m_account->accessToken().isEmpty()) {
        emit errorOccurred(tr("Session expired"),
                           tr("Refresh this account or sign in again before changing the skin."));
        return;
    }

    NetJob::Ptr job = makeShared<NetJob>(tr("Change skin"), APPLICATION->network(), 1);
    job->addNetAction(makeSkinUploadRequest(m_account->accessToken(), skin->getPath(), skin->getModelString()));
    const QString selectedCape = skin->getCapeId();
    if (selectedCape != m_account->accountData()->minecraftProfile.currentCape)
        job->addNetAction(makeCapeChangeRequest(m_account->accessToken(), selectedCape));
    job->addTask(m_account->refresh().staticCast<Task>());

    setBusy(true, tr("Saving skin…"));
    m_job = job;
    connect(job.get(), &Task::finished, this, [this] {
        const bool failed = !m_job || !m_job->wasSuccessful();
        const QString reason = m_job ? m_job->failReason() : QString();
        releaseCurrentJob();
        if (failed) {
            reportFailure(tr("Skin upload failed"),
                          reason.isEmpty() ? tr("Failed to upload the skin.") : reason);
            return;
        }
        if (m_skinList && m_account) {
            if (SkinModel* skin = m_skinList->skin(m_selectedKey)) {
                skin->setURL(m_account->accountData()->minecraftProfile.skin.url);
                m_skinList->save();
            }
            m_model->setCurrentSkinUrl(m_account->accountData()->minecraftProfile.skin.url);
            m_skinList->reload();
        }
        setBusy(false);
        emit toastRequested(tr("Skin updated"));
        emit applied();
    });
    job->start();
}

void SkinController::resetCurrentSkin()
{
    if (m_busy || !m_account)
        return;
    if (m_account->isActive()) {
        emit errorOccurred(tr("Account busy"),
                           tr("Wait for the current account operation to finish before resetting the skin."));
        return;
    }
    if (m_account->accessToken().isEmpty()) {
        emit errorOccurred(tr("Session expired"),
                           tr("Refresh this account or sign in again before resetting the skin."));
        return;
    }

    NetJob::Ptr job = makeShared<NetJob>(tr("Reset skin"), APPLICATION->network(), 1);
    job->addNetAction(makeSkinDeleteRequest(m_account->accessToken()));
    job->addTask(m_account->refresh().staticCast<Task>());

    setBusy(true, tr("Resetting skin…"));
    m_job = job;
    connect(job.get(), &Task::finished, this, [this] {
        const bool failed = !m_job || !m_job->wasSuccessful();
        const QString reason = m_job ? m_job->failReason() : QString();
        releaseCurrentJob();
        if (failed) {
            reportFailure(tr("Reset skin failed"),
                          reason.isEmpty() ? tr("Failed to reset the current skin.") : reason);
            return;
        }
        if (m_skinList && m_account) {
            m_model->setCurrentSkinUrl(m_account->accountData()->minecraftProfile.skin.url);
            m_skinList->reload();
        }
        setBusy(false);
        emit toastRequested(tr("Current skin reset"));
        emit applied();
    });
    job->start();
}

void SkinController::openSkinFolder()
{
    if (!m_skinList)
        return;
    DesktopServices::openPath(m_skinList->getDir(), true);
}
