#!/usr/bin/env bash
set -euo pipefail

install_dir="${1:?usage: deploy-qml.sh <install-dir>}"
qt_root="${QT_ROOT_DIR:?QT_ROOT_DIR is not set}"
qt_qml_src="$qt_root/qml"
# sharun/lib4bin keeps the Qt installation layout under shared/lib, so Qt finds
# its QML imports relative to the bundled Qt libraries without extra env vars.
qt_prefix_dst="$install_dir/shared/lib$qt_root"

copy_module_dir() {
    local rel="$1"
    mkdir -p "$qt_prefix_dst/qml/$(dirname "$rel")"
    cp -a "$qt_qml_src/$rel/." "$qt_prefix_dst/qml/$rel/"
}

copy_module_dir QML
copy_module_dir QtQml/Models
copy_module_dir QtQml/WorkerScript
copy_module_dir QtQuick/Controls/Basic
copy_module_dir QtQuick/Controls/impl
copy_module_dir QtQuick/Templates
copy_module_dir QtQuick/Layouts
copy_module_dir QtQuick/Window
copy_module_dir QtQuick/Shapes

mkdir -p "$qt_prefix_dst/qml/QtQuick/Controls"
cp -a \
    "$qt_qml_src/QtQuick/Controls/qmldir" \
    "$qt_qml_src/QtQuick/Controls/plugins.qmltypes" \
    "$qt_qml_src/QtQuick/Controls"/libqtquickcontrols2plugin.so* \
    "$qt_prefix_dst/qml/QtQuick/Controls/"

mkdir -p "$qt_prefix_dst/qml/QtQuick" "$qt_prefix_dst/qml/QtQml"
cp -a \
    "$qt_qml_src/QtQuick/qmldir" \
    "$qt_qml_src/QtQuick/plugins.qmltypes" \
    "$qt_qml_src/QtQuick"/libqtquick2plugin.so* \
    "$qt_prefix_dst/qml/QtQuick/"
cp -a \
    "$qt_qml_src/QtQml/qmldir" \
    "$qt_qml_src/QtQml/plugins.qmltypes" \
    "$qt_qml_src/QtQml"/libqmlplugin.so* \
    "$qt_prefix_dst/qml/QtQml/"

# Libraries needed by the QML plugins above that are not linked directly by
# the launcher binary, and therefore not already bundled by lib4bin.
mkdir -p "$qt_prefix_dst/lib"
cp -a \
    "$qt_root"/lib/libQt6QuickLayouts.so* \
    "$qt_root"/lib/libQt6QuickShapes.so* \
    "$qt_root"/lib/libQt6QuickControls2Basic.so* \
    "$qt_root"/lib/libQt6QuickControls2BasicStyleImpl.so* \
    "$qt_root"/lib/libQt6QuickControls2Impl.so* \
    "$qt_prefix_dst/lib/"
