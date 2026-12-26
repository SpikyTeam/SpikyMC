// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-facing controller for choosing one of the detected Java installations.
 */

#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

#include "java/JavaInstall.h"
#include "tasks/Task.h"

class JavaSelectController : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString title READ title CONSTANT)
    Q_PROPERTY(bool detecting READ detecting NOTIFY changed)
    Q_PROPERTY(QString statusText READ statusText NOTIFY changed)
    Q_PROPERTY(QString errorText READ errorText NOTIFY changed)
    Q_PROPERTY(QVariantList installations READ installations NOTIFY installationsChanged)
    Q_PROPERTY(int selectedIndex READ selectedIndex NOTIFY changed)
    Q_PROPERTY(bool confirmEnabled READ confirmEnabled NOTIFY changed)

   public:
    explicit JavaSelectController(const QString& title, QObject* parent = nullptr);

    QString title() const { return m_title; }
    bool detecting() const { return m_detecting; }
    QString statusText() const { return m_statusText; }
    QString errorText() const { return m_errorText; }
    QVariantList installations() const { return m_installations; }
    int selectedIndex() const { return m_selectedIndex; }
    bool confirmEnabled() const { return m_selectedIndex >= 0 && m_selectedIndex < m_installations.size(); }

    JavaInstallPtr selectedInstall() const;

    Q_INVOKABLE void start();
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void select(int index);
    Q_INVOKABLE void confirm();
    Q_INVOKABLE void cancel();

   signals:
    void changed();
    void installationsChanged();
    void acceptRequested();
    void cancelRequested();

   private:
    void load(bool forceReload);
    void rebuild(const QString& preferredPath = QString());

    QString m_title;
    bool m_detecting = false;
    bool m_started = false;
    QString m_statusText;
    QString m_errorText;
    QVariantList m_installations;
    QList<JavaInstallPtr> m_detected;
    int m_selectedIndex = -1;
    Task::Ptr m_task;
};
