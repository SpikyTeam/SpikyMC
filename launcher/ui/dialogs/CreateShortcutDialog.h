/* Copyright 2013-2021 MultiMC Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <QDialog>
#include <QPointer>
#include <QVariantList>

class MinecraftInstance;

class CreateShortcutDialog : public QDialog {
    Q_OBJECT
    Q_PROPERTY(QString instanceName MEMBER m_name CONSTANT)
    Q_PROPERTY(QString iconKey MEMBER m_icon CONSTANT)
    Q_PROPERTY(QObject* icons MEMBER m_icons CONSTANT)
    Q_PROPERTY(QVariantList destinations MEMBER m_destinations CONSTANT)
    Q_PROPERTY(QVariantList worlds MEMBER m_worlds CONSTANT)
    Q_PROPERTY(QVariantList accounts MEMBER m_accounts CONSTANT)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)

   public:
    explicit CreateShortcutDialog(MinecraftInstance* instance, QWidget* parent = nullptr);
    ~CreateShortcutDialog() override;
    QString errorText() const { return m_errorText; }
    Q_INVOKABLE void createShortcut(const QString& name, const QString& icon, int destination, int account,
                                    int world, const QString& server);
    Q_INVOKABLE void clearError();

   signals:
    void errorTextChanged();

   private:
    void setError(const QString& error);
    QPointer<MinecraftInstance> m_instance;
    QString m_name;
    QString m_icon;
    QObject* m_icons;
    QVariantList m_destinations;
    QVariantList m_worlds;
    QVariantList m_accounts;
    QString m_errorText;
};
