// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Filtering proxy over the launcher's version lists for the QML interface.
 */

#pragma once

#include <QSortFilterProxyModel>
#include <QString>

class VersionListFilterModel : public QSortFilterProxyModel {
    Q_OBJECT

    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY searchChanged)
    Q_PROPERTY(bool showReleases READ showReleases WRITE setShowReleases NOTIFY typeFilterChanged)
    Q_PROPERTY(bool showSnapshots READ showSnapshots WRITE setShowSnapshots NOTIFY typeFilterChanged)
    Q_PROPERTY(bool showOld READ showOld WRITE setShowOld NOTIFY typeFilterChanged)
    Q_PROPERTY(bool showExperiments READ showExperiments WRITE setShowExperiments NOTIFY typeFilterChanged)
    Q_PROPERTY(bool typeFilterEnabled READ typeFilterEnabled WRITE setTypeFilterEnabled NOTIFY typeFilterChanged)
    Q_PROPERTY(bool filterByParent READ filterByParent WRITE setFilterByParent NOTIFY parentFilterChanged)
    Q_PROPERTY(QString parentVersion READ parentVersion WRITE setParentVersion NOTIFY parentFilterChanged)
    Q_PROPERTY(bool parentFilterAllowsEmpty READ parentFilterAllowsEmpty WRITE setParentFilterAllowsEmpty NOTIFY parentFilterChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool empty READ empty NOTIFY countChanged)

   public:
    explicit VersionListFilterModel(QObject* parent = nullptr);

    QString search() const { return m_search; }
    void setSearch(const QString& search);

    bool showReleases() const { return m_showReleases; }
    void setShowReleases(bool value);
    bool showSnapshots() const { return m_showSnapshots; }
    void setShowSnapshots(bool value);
    bool showOld() const { return m_showOld; }
    void setShowOld(bool value);
    bool showExperiments() const { return m_showExperiments; }
    void setShowExperiments(bool value);

    bool typeFilterEnabled() const { return m_typeFilterEnabled; }
    void setTypeFilterEnabled(bool value);

    bool filterByParent() const { return m_filterByParent; }
    void setFilterByParent(bool value);
    QString parentVersion() const { return m_parentVersion; }
    void setParentVersion(const QString& version);
    bool parentFilterAllowsEmpty() const { return m_parentFilterAllowsEmpty; }
    void setParentFilterAllowsEmpty(bool value);

    int count() const { return rowCount(); }
    bool empty() const { return rowCount() == 0; }

    Q_INVOKABLE QString versionAt(int row) const;
    Q_INVOKABLE QString recommendedVersion() const;
    Q_INVOKABLE QString firstVersion() const;
    Q_INVOKABLE bool containsVersion(const QString& version) const;

   signals:
    void searchChanged();
    void typeFilterChanged();
    void parentFilterChanged();
    void countChanged();

   protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

   private:
    void refreshCounters();

    QString m_search;
    bool m_showReleases = true;
    bool m_showSnapshots = false;
    bool m_showOld = false;
    bool m_showExperiments = false;
    bool m_typeFilterEnabled = true;
    bool m_filterByParent = false;
    bool m_parentFilterAllowsEmpty = false;
    QString m_parentVersion;
};
