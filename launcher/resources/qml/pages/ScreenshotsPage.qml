import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Gallery of the screenshots the game saved for this instance.
*/
Item {
    id: page

    readonly property var shotModel: instanceWindow.screenshots
    readonly property bool dialogOpen: shotMenu.opened || deleteDialog.opened
    readonly property int columns: Math.max(1, Math.floor((grid.width - 24) / 216))

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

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
                    name: "photo_camera"
                    size: 22
                    color: Md3.onSecondaryContainer
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Screenshots")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.titleLarge
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }

                Text {
                    Layout.fillWidth: true
                    text: page.shotModel.count === 1 ? qsTr("1 screenshot") : qsTr("%1 screenshots").arg(page.shotModel.count)
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                }
            }

            Md3IconButton {
                icon: "folder_open"
                tooltip: qsTr("Open screenshots folder")
                accessibleName: tooltip
                variant: "outlined"
                onClicked: page.shotModel.openFolder()
            }

            Md3IconButton {
                icon: "refresh"
                tooltip: qsTr("Refresh")
                accessibleName: tooltip
                variant: "outlined"
                onClicked: page.shotModel.refresh()
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 8

            GridView {
                id: grid
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 8
                anchors.bottomMargin: 16
                clip: true
                cellWidth: page.columns > 0 ? Math.max(140, (grid.width - 24) / page.columns) : 216
                cellHeight: 196
                model: page.shotModel
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                delegate: Item {
                    id: cell

                    required property int index
                    required property string fileName
                    required property string url
                    required property string size
                    required property var modified

                    width: grid.cellWidth
                    height: grid.cellHeight
                    activeFocusOnTab: true

                    Keys.onReturnPressed: page.shotModel.open(cell.index)
                    Keys.onEnterPressed: page.shotModel.open(cell.index)
                    Keys.onSpacePressed: page.shotModel.open(cell.index)

                    Accessible.role: Accessible.ListItem
                    Accessible.name: cell.fileName
                    Accessible.description: cell.modified && cell.modified.toLocaleString
                                                 ? cell.modified.toLocaleString() : ""
                    Accessible.focusable: true
                    Accessible.onPressAction: page.shotModel.open(cell.index)

                    Rectangle {
                        id: card
                        anchors.fill: parent
                        anchors.margins: 8
                        radius: Md3.shapeMedium
                        color: cellMouse.containsMouse ? Md3.surfaceContainerHigh : Md3.surfaceContainerLow
                        border.width: cell.activeFocus ? 2 : 1
                        border.color: cell.activeFocus ? Md3.primary : Md3.outlineVariant
                        clip: true
                        Behavior on color { ColorAnimation { duration: 120 } }

                        Image {
                            id: thumb
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            height: parent.height - 52
                            source: cell.url
                            sourceSize: Qt.size(400, 260)
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: false
                            cache: true
                            smooth: true
                            clip: true
                        }

                        Rectangle {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: thumb.bottom
                            height: 52
                            color: "transparent"

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 8
                                anchors.topMargin: 4
                                spacing: 0

                                Text {
                                    Layout.fillWidth: true
                                    text: cell.fileName
                                    color: Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodySmall
                                    font.weight: Font.Medium
                                    elide: Text.ElideMiddle
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: (cell.modified && cell.modified.toLocaleString
                                           ? cell.modified.toLocaleString(Qt.locale(), Locale.ShortFormat) : "")
                                          + (cell.size.length > 0 ? " · " + cell.size : "")
                                    color: Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.labelSmall
                                    elide: Text.ElideRight
                                }
                            }

                            Md3IconButton {
                                id: cellMenuButton
                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                implicitWidth: 32
                                implicitHeight: 32
                                icon: "more_vert"
                                tooltip: qsTr("Actions")
                                accessibleName: tooltip
                                onClicked: {
                                    shotMenu.row = cell.index;
                                    shotMenu.fileName = cell.fileName;
                                    shotMenu.openAnchored(cellMenuButton);
                                }
                            }
                        }

                        MouseArea {
                            id: cellMouse
                            anchors.fill: parent
                            anchors.bottomMargin: 52
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onPressed: (mouse) => {
                                if (mouse.button === Qt.LeftButton)
                                    cell.forceActiveFocus();
                            }
                            onClicked: page.shotModel.open(cell.index)
                        }
                    }
                }
            }

            EmptyState {
                anchors.centerIn: parent
                width: Math.min(parent.width - 48, 440)
                visible: page.shotModel.count === 0
                icon: "photo_camera"
                title: qsTr("No screenshots yet")
                description: qsTr("Press F2 in game to take a screenshot. The newest ones show up here.")
                actionText: qsTr("Open screenshots folder")
                actionIcon: "folder_open"
                onActionClicked: page.shotModel.openFolder()
            }
        }
    }

    Md3Menu {
        id: shotMenu
        property int row: -1
        property string fileName: ""

        items: [
            { text: qsTr("Open"), icon: "open_in_new" },
            { text: qsTr("Copy file name"), icon: "content_copy" },
            { text: qsTr("Open folder"), icon: "folder_open" },
            { separator: true },
            { text: qsTr("Delete"), icon: "delete", destructive: true }
        ]

        onTriggered: (index) => {
            if (index === 0)
                page.shotModel.open(shotMenu.row);
            else if (index === 1)
                instanceWindow.copyText(shotMenu.fileName);
            else if (index === 2)
                page.shotModel.openFolder();
            else if (index === 4) {
                deleteDialog.fileName = shotMenu.fileName;
                deleteDialog.row = shotMenu.row;
                deleteDialog.open();
            }
        }
    }

    Md3Dialog {
        id: deleteDialog
        property int row: -1
        property string fileName: ""

        title: qsTr("Delete “%1”?").arg(fileName)
        description: qsTr("The screenshot file will be permanently removed from disk.")
        confirmText: qsTr("Delete")
        destructive: true
        onConfirmed: {
            if (row >= 0)
                page.shotModel.remove(row);
            row = -1;
        }
    }
}
