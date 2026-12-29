import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Save games of this instance, with quick actions to open, copy and delete.
*/
Item {
    id: page

    readonly property var worldModel: instanceWindow.worlds
    readonly property bool dialogOpen: worldMenu.opened || deleteDialog.opened

    function lastPlayedText(value) {
        if (!value || !value.getTime || value.getTime() <= 0)
            return qsTr("Never");
        return value.toLocaleString(Qt.locale(), Locale.ShortFormat);
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ---- Header ---------------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 16
            Layout.topMargin: 12
            spacing: 12

            Rectangle {
                width: 44
                height: 44
                radius: 22
                color: Md3.secondaryContainer

                Md3Icon {
                    anchors.centerIn: parent
                    name: "map"
                    size: 22
                    color: Md3.onSecondaryContainer
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Worlds")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.titleLarge
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }

                Text {
                    Layout.fillWidth: true
                    text: page.worldModel.count === 1 ? qsTr("1 world") : qsTr("%1 worlds").arg(page.worldModel.count)
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                }
            }

            Md3IconButton {
                icon: "folder_open"
                tooltip: qsTr("Open saves folder")
                accessibleName: tooltip
                variant: "outlined"
                onClicked: page.worldModel.openFolder()
            }

            Md3IconButton {
                icon: "refresh"
                tooltip: qsTr("Refresh")
                accessibleName: tooltip
                variant: "outlined"
                onClicked: page.worldModel.refresh()
            }
        }

        // ---- List -----------------------------------------------------------
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 8

            ListView {
                id: list
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                anchors.bottomMargin: 16
                clip: true
                spacing: 8
                model: page.worldModel
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                delegate: Rectangle {
                    id: row

                    required property int index
                    required property string name
                    required property string folderName
                    required property string gameMode
                    required property var lastPlayed
                    required property string size
                    required property string iconUrl
                    required property var seed

                    width: list.width
                    height: 76
                    radius: Md3.shapeMedium
                    color: rowMouse.containsMouse ? Md3.surfaceContainerHigh : Md3.surfaceContainerLow
                    border.width: activeFocus ? 2 : 1
                    border.color: activeFocus ? Md3.primary : Md3.outlineVariant
                    activeFocusOnTab: true
                    Behavior on color { ColorAnimation { duration: 120 } }

                    Keys.onReturnPressed: page.worldModel.openFolder()
                    Keys.onEnterPressed: page.worldModel.openFolder()
                    Keys.onSpacePressed: page.worldModel.openFolder()

                    Accessible.role: Accessible.ListItem
                    Accessible.name: row.name
                    Accessible.description: qsTr("%1 · %2 · last played %3")
                                                 .arg(row.gameMode).arg(row.size)
                                                 .arg(page.lastPlayedText(row.lastPlayed))
                    Accessible.focusable: true
                    Accessible.onPressAction: page.worldModel.openFolder()

                    Rectangle {
                        anchors.left: parent.left
                        anchors.leftMargin: 14
                        anchors.verticalCenter: parent.verticalCenter
                        width: 48
                        height: 48
                        radius: Md3.shapeSmall
                        color: Md3.surfaceContainerHighest
                        clip: true

                        Image {
                            id: worldIcon
                            anchors.fill: parent
                            source: row.iconUrl
                            sourceSize: Qt.size(96, 96)
                            fillMode: Image.PreserveAspectCrop
                            visible: row.iconUrl.length > 0
                            smooth: true
                        }

                        Md3Icon {
                            visible: !worldIcon.visible
                            anchors.centerIn: parent
                            name: "map"
                            size: 22
                            color: Md3.onSurfaceVariant
                        }
                    }

                    ColumnLayout {
                        anchors.left: parent.left
                        anchors.leftMargin: 76
                        anchors.right: menuButton.left
                        anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 2

                        Text {
                            Layout.fillWidth: true
                            text: row.name
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodyLarge
                            font.weight: Font.Medium
                            elide: Text.ElideRight
                        }

                        Text {
                            Layout.fillWidth: true
                            text: row.gameMode + " · " + row.size
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            elide: Text.ElideRight
                        }

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Last played %1").arg(page.lastPlayedText(row.lastPlayed))
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.labelSmall
                            elide: Text.ElideRight
                        }
                    }

                    Md3IconButton {
                        id: menuButton
                        anchors.right: parent.right
                        anchors.rightMargin: 10
                        anchors.verticalCenter: parent.verticalCenter
                        icon: "more_vert"
                        tooltip: qsTr("Actions")
                        accessibleName: tooltip
                        onClicked: {
                            worldMenu.row = row.index;
                            worldMenu.worldName = row.name;
                            worldMenu.folderName = row.folderName;
                            worldMenu.openAnchored(menuButton);
                        }
                    }

                    MouseArea {
                        id: rowMouse
                        anchors.fill: parent
                        anchors.rightMargin: 64
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onPressed: (mouse) => {
                            if (mouse.button === Qt.LeftButton)
                                row.forceActiveFocus();
                        }
                        onClicked: page.worldModel.openFolder()
                    }
                }
            }

            EmptyState {
                anchors.centerIn: parent
                width: Math.min(parent.width - 48, 440)
                visible: page.worldModel.count === 0
                icon: "map"
                title: qsTr("No worlds yet")
                description: qsTr("Start the game and create a new world, or drop existing world folders into the saves directory.")
                actionText: qsTr("Open saves folder")
                actionIcon: "folder_open"
                onActionClicked: page.worldModel.openFolder()
            }
        }
    }

    Md3Menu {
        id: worldMenu
        property int row: -1
        property string worldName: ""
        property string folderName: ""

        items: [
            { text: qsTr("Open saves folder"), icon: "folder_open" },
            { text: qsTr("Copy folder name"), icon: "content_copy" },
            { text: qsTr("Duplicate world"), icon: "content_copy" },
            { separator: true },
            { text: qsTr("Delete world"), icon: "delete", destructive: true }
        ]

        onTriggered: (index) => {
            if (index === 0)
                page.worldModel.openFolder();
            else if (index === 1)
                instanceWindow.copyText(worldMenu.folderName);
            else if (index === 2)
                page.worldModel.copy(worldMenu.row);
            else if (index === 4) {
                deleteDialog.worldName = worldMenu.worldName;
                deleteDialog.worldRow = worldMenu.row;
                deleteDialog.open();
            }
        }
    }

    Md3Dialog {
        id: deleteDialog
        property int worldRow: -1
        property string worldName: ""

        title: qsTr("Delete “%1”?").arg(worldName)
        description: qsTr("The world folder and every save in it will be permanently removed. This cannot be undone.")
        confirmText: qsTr("Delete")
        destructive: true
        onConfirmed: {
            if (worldRow >= 0)
                page.worldModel.remove(worldRow);
            worldRow = -1;
        }
    }
}
