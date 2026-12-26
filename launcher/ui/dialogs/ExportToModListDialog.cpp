// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2023 Trial97 <alexandru.tripon97@gmail.com>

#include "ExportToModListDialog.h"

#include <QApplication>
#include <QClipboard>
#include <QFileDialog>
#include <QQuickWidget>

#include "FileSystem.h"
#include "ui/qml/QmlPromptDialog.h"
#include "ui/qml/QmlTypes.h"

ExportToModListDialog::ExportToModListDialog(QString name, QList<Resource::Ptr> mods, QWidget* parent)
    : QDialog(parent), m_snapshot(std::move(mods)), m_name(std::move(name))
{
    // The folder watcher may replace resources while the preview is open.
    for (const auto& resource : std::as_const(m_snapshot))
        if (auto* mod = dynamic_cast<Mod*>(resource.get()))
            m_mods.append(mod);

    setWindowTitle(tr("Export mod list"));
    setMinimumSize(520, 510);
    resize(740, 650);
    setupMd3Dialog(this, "ModListPrompt.qml", "modListExport", this);
}

ExportToModListDialog::~ExportToModListDialog()
{
    delete findChild<QQuickWidget*>(Qt::FindDirectChildrenOnly);
}

QString ExportToModListDialog::render(int format, bool authors, bool url, bool version, bool filename, const QString& pattern) const
{
    using namespace ExportToModList;
    if (format == CUSTOM)
        return pattern.isEmpty() ? QString() : exportToModList(m_mods, pattern);
    if (format < HTML || format > CSV)
        return {};
    OptionalData fields;
    fields.setFlag(Authors, authors);
    fields.setFlag(Url, url);
    fields.setFlag(ExportToModList::Version, version);
    fields.setFlag(FileName, filename);
    return exportToModList(m_mods, static_cast<Formats>(format), fields);
}

void ExportToModListDialog::copy(const QString& text)
{
    QApplication::clipboard()->setText(text);
}

void ExportToModListDialog::save(int format, const QString& text)
{
    static const QStringList extensions{ ".html", ".md", ".txt", ".json", ".csv", ".txt" };
    if (format < 0 || format >= extensions.size() || text.isEmpty())
        return;
    const auto extension = extensions.at(format);
    const auto filename = FS::RemoveInvalidFilenameChars(m_name) + extension;
    const auto output = QFileDialog::getSaveFileName(this, tr("Export %1").arg(m_name), QDir::home().filePath(filename),
                                                     tr("Mod list (*%1);;All files (*)").arg(extension));
    if (output.isEmpty())
        return;
    if (auto result = FS::write(output, text.toUtf8()); !result) {
        QmlPromptDialog::information(this, tr("Export failed"), result.error());
        return;
    }
    accept();
}
