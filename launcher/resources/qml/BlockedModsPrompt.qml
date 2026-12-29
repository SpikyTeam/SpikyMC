import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"

/*!
    Material 3 dialog shown while installing modpacks that contain files which
    cannot be downloaded automatically.  Files are located in the downloads
    folder, central mods folder, user-added folders or via drag and drop.
*/
Rectangle {
    id: root

    color: Md3.surface
    property int tab: 0
    property bool dragActive: false

    Shortcut {
        sequence: "Esc"
        enabled: !blockedMods.busy
        onActivated: blockedMods.cancel()
    }

    DropArea {
        anchors.fill: parent
        enabled: !blockedMods.busy
        onEntered: (drag) => {
            if (blockedMods.busy)
                return;
            root.dragActive = true;
            drag.acceptProposedAction();
        }
        onExited: root.dragActive = false
        onDropped: (drop) => {
            root.dragActive = false;
            if (blockedMods.busy)
                return;
            blockedMods.addDroppedUrls(drop.urls);
            drop.acceptProposedAction();
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 12

        Text {
            Layout.fillWidth: true
            visible: blockedMods.description.length > 0
            text: blockedMods.description
            textFormat: Text.RichText
            color: Md3.onSurface
            font.family: Md3.fontFamily
            font.pixelSize: Md3.titleMedium
            wrapMode: Text.Wrap
        }

        Text {
            Layout.fillWidth: true
            textFormat: Text.RichText
            text: qsTr("Your configured global mods folder and default downloads folder are checked automatically for the missing mods and they will be copied to the instance if found." +
                       "<br/><br/>You may also drag and drop the downloaded mods onto this dialog or add another folder to watch.")
            color: Md3.onSurfaceVariant
            font.family: Md3.fontFamily
            font.pixelSize: Md3.bodySmall
            lineHeight: 1.3
            wrapMode: Text.Wrap
        }

        Md3Progress {
            Layout.fillWidth: true
            visible: blockedMods.busy
            value: -1
            thickness: 3
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Md3Chip {
                text: qsTr("Blocked Mods")
                icon: "block"
                selected: root.tab === 0
                onClicked: root.tab = 0
            }

            Md3Chip {
                text: qsTr("Watched Folders")
                icon: "folder_open"
                selected: root.tab === 1
                onClicked: root.tab = 1
            }

            Item { Layout.fillWidth: true }

            Text {
                visible: blockedMods.missingCount > 0
                text: blockedMods.missingCount === 1
                      ? qsTr("%1 mod still missing").arg(blockedMods.missingCount)
                      : qsTr("%1 mods still missing").arg(blockedMods.missingCount)
                color: Md3.error
                font.family: Md3.fontFamily
                font.pixelSize: Md3.labelMedium
            }
        }

        // ---- Blocked mods list --------------------------------------------
        ListView {
            id: modList
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.tab === 0
            clip: true
            spacing: 8
            boundsBehavior: Flickable.StopAtBounds
            model: blockedMods.mods
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            delegate: Rectangle {
                id: modCard
                required property var modelData

                readonly property bool matched: modelData.matched === true

                width: modList.width
                height: cardColumn.implicitHeight + 28
                radius: Md3.shapeMedium
                color: Md3.surfaceContainerLow
                border.width: 1
                border.color: matched ? Md3.outlineVariant : Md3.error

                ColumnLayout {
                    id: cardColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 14
                    spacing: 5

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Md3Icon {
                            name: modCard.matched ? "check_circle" : "error"
                            size: 22
                            color: modCard.matched ? Md3.primary : Md3.error
                        }

                        Text {
                            Layout.fillWidth: true
                            text: modCard.modelData.name || ""
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.titleSmall
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }

                        Text {
                            text: modCard.matched ? qsTr("Found") : qsTr("Missing")
                            color: modCard.matched ? Md3.primary : Md3.error
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.labelMedium
                            font.weight: Font.DemiBold
                        }
                    }

                    Item {
                        id: urlItem
                        Layout.fillWidth: true
                        visible: (modCard.modelData.websiteUrl || "").length > 0
                        implicitHeight: urlRow.implicitHeight
                        activeFocusOnTab: visible && !blockedMods.busy
                        enabled: !blockedMods.busy
                        opacity: blockedMods.busy ? 0.38 : 1.0
                        Accessible.role: Accessible.Link
                        Accessible.name: modCard.modelData.websiteUrl || ""
                        Accessible.focusable: !blockedMods.busy
                        Accessible.onPressAction: blockedMods.openUrl(modCard.modelData.websiteUrl || "")
                        Keys.onReturnPressed: (event) => {
                            if (!blockedMods.busy)
                                blockedMods.openUrl(modCard.modelData.websiteUrl || "");
                            event.accepted = true;
                        }
                        Keys.onEnterPressed: (event) => {
                            if (!blockedMods.busy)
                                blockedMods.openUrl(modCard.modelData.websiteUrl || "");
                            event.accepted = true;
                        }
                        Keys.onSpacePressed: (event) => {
                            if (!blockedMods.busy)
                                blockedMods.openUrl(modCard.modelData.websiteUrl || "");
                            event.accepted = true;
                        }

                        RowLayout {
                            id: urlRow
                            anchors.left: parent.left
                            anchors.right: parent.right
                            spacing: 6

                            Md3Icon {
                                name: "open_in_new"
                                size: 16
                                color: Md3.primary
                            }

                            Text {
                                Layout.fillWidth: true
                                text: modCard.modelData.websiteUrl || ""
                                color: Md3.primary
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.bodySmall
                                font.underline: !blockedMods.busy
                                                && (urlMouse.containsMouse || urlItem.activeFocus)
                                elide: Text.ElideMiddle
                            }
                        }

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: -2
                            radius: 4
                            color: "transparent"
                            visible: urlItem.activeFocus
                            border.width: 2
                            border.color: Md3.primary
                        }

                        MouseArea {
                            id: urlMouse
                            anchors.fill: parent
                            enabled: !blockedMods.busy
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                urlItem.forceActiveFocus();
                                blockedMods.openUrl(modCard.modelData.websiteUrl || "");
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        visible: (modCard.modelData.hash || "").length > 0
                        text: qsTr("Hash: %1").arg(modCard.modelData.hash || "")
                        color: Md3.onSurfaceVariant
                        font.family: "monospace"
                        font.pixelSize: Md3.bodySmall
                        elide: Text.ElideMiddle
                    }

                    Text {
                        Layout.fillWidth: true
                        text: modCard.matched
                              ? qsTr("Found at %1").arg(modCard.modelData.localPath || "")
                              : qsTr("Not found yet. Download it and place it in a watched folder.")
                        color: modCard.matched ? Md3.onSurfaceVariant : Md3.error
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodySmall
                        wrapMode: Text.Wrap
                    }
                }
            }
        }

        // ---- Watched folders ----------------------------------------------
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.tab === 1
            spacing: 10

            ListView {
                id: folderList
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 6
                boundsBehavior: Flickable.StopAtBounds
                model: blockedMods.watchedFolders
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                delegate: Rectangle {
                    id: folderRow
                    required property var modelData

                    width: folderList.width
                    height: 48
                    radius: Md3.shapeSmall
                    color: Md3.surfaceContainerLow
                    border.width: 1
                    border.color: Md3.outlineVariant

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 10

                        Md3Icon {
                            name: "folder"
                            size: 20
                            color: Md3.onSurfaceVariant
                        }

                        Text {
                            Layout.fillWidth: true
                            text: folderRow.modelData || ""
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodyMedium
                            elide: Text.ElideMiddle
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Md3Button {
                    text: qsTr("Add Download Folder")
                    icon: "folder_open"
                    variant: "tonal"
                    enabled: !blockedMods.busy
                    onClicked: blockedMods.addDownloadFolder()
                }

                Item { Layout.fillWidth: true }
            }
        }

        // ---- Actions -------------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                Layout.fillWidth: true
                text: blockedMods.missingCount > 0
                      ? qsTr("Please download the missing mods.")
                      : qsTr("All mods found.")
                color: blockedMods.missingCount > 0 ? Md3.onSurfaceVariant : Md3.primary
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
                elide: Text.ElideRight
            }

            Md3Button {
                text: qsTr("Open Missing")
                icon: "open_in_new"
                variant: "tonal"
                enabled: !blockedMods.busy && blockedMods.missingCount > 0
                onClicked: blockedMods.openAll(true)
            }

            Md3Button {
                text: qsTr("Cancel")
                variant: "text"
                enabled: !blockedMods.busy
                onClicked: blockedMods.cancel()
            }

            Md3Button {
                text: blockedMods.allMatched ? qsTr("OK") : qsTr("Skip")
                variant: "filled"
                enabled: !blockedMods.busy
                onClicked: blockedMods.confirm()
            }
        }
    }

    // ---- Drag and drop overlay ---------------------------------------------
    Rectangle {
        visible: root.dragActive && !blockedMods.busy
        anchors.fill: parent
        anchors.margins: 10
        radius: Md3.shapeLarge
        color: Qt.rgba(Md3.primary.r, Md3.primary.g, Md3.primary.b, 0.10)
        border.width: 2
        border.color: Md3.primary
        z: 10

        Md3Icon {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -18
            name: "download"
            size: 48
            color: Md3.primary
        }

        Text {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: 32
            text: qsTr("Drop downloaded mod files here")
            color: Md3.primary
            font.family: Md3.fontFamily
            font.pixelSize: Md3.titleMedium
            font.weight: Font.DemiBold
        }
    }
}
