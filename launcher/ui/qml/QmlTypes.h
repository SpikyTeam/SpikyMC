// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Shared QML module registration for every window that hosts the Material 3
 * interface.
 */

#pragma once

class Md3Theme;
class QQmlEngine;
class QDialog;
class QObject;
class QString;

/*! Registers the SpikyMC QML module types.  Safe to call once per process. */
void registerMd3Types();

/*! Installs the image providers needed by the Material 3 components. */
void configureMd3Engine(QQmlEngine* engine);

/*! Refreshes translated strings in every live QML engine. */
void retranslateQmlEngines();

void setupMd3Dialog(QDialog* dialog, const QString& file, const QString& contextName, QObject* controller);

/*! Applies the user's ThemeMode preference to one theme instance. */
void applyMd3ThemeFromSettings(Md3Theme* theme);

/*! Applies the user's ThemeMode preference to every live theme instance
 *  (one per QML engine / window). */
void applyMd3ThemeFromSettings();
