import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Full-page Material 3 settings screen for one instance.

    The view is created on demand by InstanceWindow.qml.  Changes are collected
    by InstanceSettingsController and written atomically when Save is pressed.
*/
Item {
    id: root

    property bool compact: width < 960
    property bool suspended: false
    property int categoryIndex: 0
    readonly property bool dialogOpen: discardDialog.opened

    readonly property var categories: [
        { id: "general", label: qsTr("General"), icon: "tune", source: "InstanceSettingsGeneralPage.qml" },
        { id: "java", label: qsTr("Java & memory"), icon: "memory", source: "InstanceSettingsJavaPage.qml" },
        { id: "commands", label: qsTr("Commands"), icon: "code", source: "InstanceSettingsCommandsPage.qml" },
        { id: "environment", label: qsTr("Environment"), icon: "terminal", source: "InstanceSettingsEnvironmentPage.qml" },
        { id: "performance", label: qsTr("Performance"), icon: "rocket_launch", source: "InstanceSettingsPerformancePage.qml" },
        { id: "advanced", label: qsTr("Advanced"), icon: "settings", source: "InstanceSettingsAdvancedPage.qml" }
    ]

    signal closeRequested()
    signal versionRequested()

    function requestClose() {
        if (instanceSettings.dirty)
            discardDialog.open();
        else
            finishClose();
    }

    function finishClose() {
        instanceSettings.reload();
        root.closeRequested();
    }

    function save() {
        if (!instanceSettings.dirty)
            return;
        instanceSettings.apply();
        root.closeRequested();
    }

    Component.onCompleted: instanceSettings.reload()

    Rectangle {
        anchors.fill: parent
        color: Md3.surface
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ---- Top app bar ---------------------------------------------------
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 72
            color: Md3.surface

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 16
                spacing: 8

                Md3IconButton {
                    icon: "arrow_back"
                    tooltip: qsTr("Back")
                    accessibleName: qsTr("Back")
                    onClicked: root.requestClose()
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Instance settings")
                        color: Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.titleLarge
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }

                    Text {
                        Layout.fillWidth: true
                        text: instanceSettings.instanceName
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodySmall
                        elide: Text.ElideRight
                    }
                }

                Rectangle {
                    visible: instanceSettings.dirty
                    implicitWidth: dirtyLabel.implicitWidth + 20
                    implicitHeight: 28
                    radius: 14
                    color: Md3.tertiaryContainer
                    opacity: 0.95

                    Text {
                        id: dirtyLabel
                        anchors.centerIn: parent
                        text: qsTr("Unsaved")
                        color: Md3.onTertiaryContainer
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.labelMedium
                        font.weight: Font.Medium
                    }
                }

                Md3Button {
                    visible: !root.compact
                    text: qsTr("Global settings")
                    icon: "settings"
                    variant: "text"
                    onClicked: instanceSettings.openGlobalSettings()
                }

                Md3IconButton {
                    visible: root.compact
                    icon: "settings"
                    tooltip: qsTr("Global settings")
                    accessibleName: qsTr("Global settings")
                    onClicked: instanceSettings.openGlobalSettings()
                }

                Md3Button {
                    text: qsTr("Save")
                    icon: "check"
                    variant: "filled"
                    enabled: instanceSettings.dirty
                    onClicked: root.save()
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: Md3.outlineVariant
        }

        // ---- Category switcher (compact) -----------------------------------
        Flickable {
            id: compactTabsFlick
            visible: root.compact
            Layout.fillWidth: true
            Layout.preferredHeight: 56
            contentWidth: compactTabs.width + 24
            contentHeight: height
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            Row {
                id: compactTabs
                anchors.verticalCenter: parent.verticalCenter
                x: 12
                spacing: 8

                Repeater {
                    model: root.categories

                    delegate: Md3Chip {
                        id: tabChip
                        required property var modelData
                        required property int index
                        text: modelData.label
                        icon: modelData.icon
                        selected: root.categoryIndex === index
                        onClicked: root.categoryIndex = index

                        onSelectedChanged: {
                            if (!selected || !root.compact)
                                return;
                            Qt.callLater(function() {
                                const viewLeft = compactTabsFlick.contentX;
                                const viewRight = viewLeft + compactTabsFlick.width;
                                const tabLeft = compactTabs.x + tabChip.x;
                                const tabRight = tabLeft + tabChip.width;
                                if (tabLeft < viewLeft)
                                    compactTabsFlick.contentX = Math.max(0, tabLeft - 12);
                                else if (tabRight > viewRight)
                                    compactTabsFlick.contentX = Math.min(compactTabsFlick.contentWidth - compactTabsFlick.width,
                                                                          tabRight - compactTabsFlick.width + 12);
                            });
                        }
                    }
                }
            }
        }

        // ---- Body ----------------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Wide category sidebar.
            Rectangle {
                visible: !root.compact
                Layout.preferredWidth: 220
                Layout.fillHeight: true
                color: Md3.surfaceContainerLow

                Flickable {
                    anchors.fill: parent
                    contentWidth: width
                    contentHeight: sidebarColumn.implicitHeight + 24
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                    ColumnLayout {
                        id: sidebarColumn
                        x: 12
                        y: 12
                        width: parent.width - 24
                        spacing: 4

                        Repeater {
                            model: root.categories

                            delegate: Rectangle {
                                id: sidebarRow

                                required property var modelData
                                required property int index

                                Layout.fillWidth: true
                                Layout.preferredHeight: 48
                                radius: Md3.shapeFull
                                color: root.categoryIndex === index
                                       ? Md3.secondaryContainer
                                       : (rowMouse.containsMouse ? Md3.surfaceContainerHighest : "transparent")
                                Behavior on color { ColorAnimation { duration: 120 } }

                                activeFocusOnTab: true
                                Accessible.role: Accessible.Button
                                Accessible.name: modelData.label
                                Accessible.focusable: true
                                Accessible.selected: root.categoryIndex === index
                                Accessible.onPressAction: root.categoryIndex = index
                                Keys.onReturnPressed: root.categoryIndex = index
                                Keys.onEnterPressed: root.categoryIndex = index
                                Keys.onSpacePressed: root.categoryIndex = index

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 16
                                    anchors.rightMargin: 16
                                    spacing: 12

                                    Md3Icon {
                                        name: sidebarRow.modelData.icon
                                        size: 20
                                        color: root.categoryIndex === sidebarRow.index
                                               ? Md3.onSecondaryContainer
                                               : Md3.onSurfaceVariant
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: sidebarRow.modelData.label
                                        color: root.categoryIndex === sidebarRow.index
                                               ? Md3.onSecondaryContainer
                                               : Md3.onSurface
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.labelLarge
                                        font.weight: root.categoryIndex === sidebarRow.index ? Font.DemiBold : Font.Medium
                                        elide: Text.ElideRight
                                    }
                                }

                                Rectangle {
                                    anchors.fill: parent
                                    anchors.margins: -2
                                    radius: Md3.shapeFull + 2
                                    color: "transparent"
                                    visible: sidebarRow.activeFocus
                                    border.width: 2
                                    border.color: Md3.primary
                                }

                                MouseArea {
                                    id: rowMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        sidebarRow.forceActiveFocus();
                                        root.categoryIndex = sidebarRow.index;
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Rectangle {
                visible: !root.compact
                Layout.preferredWidth: 1
                Layout.fillHeight: true
                color: Md3.outlineVariant
            }

            Loader {
                id: pageLoader
                Layout.fillWidth: true
                Layout.fillHeight: true
                source: root.categories[root.categoryIndex].source
                asynchronous: false
                onLoaded: {
                    if (item && item.versionRequested !== undefined)
                        item.versionRequested.connect(root.versionRequested)
                }
            }
        }
    }

    Shortcut {
        sequence: "Esc"
        enabled: root.visible && !root.suspended && !root.dialogOpen
        onActivated: root.requestClose()
    }
    Shortcut {
        sequence: "Ctrl+S"
        enabled: root.visible && !root.suspended && !root.dialogOpen
        onActivated: root.save()
    }

    Md3Dialog {
        id: discardDialog
        title: qsTr("Discard changes?")
        description: qsTr("You have unsaved instance settings. Closing now will lose your changes.")
        confirmText: qsTr("Discard")
        cancelText: qsTr("Keep editing")
        destructive: true
        onConfirmed: root.finishClose()
    }
}
