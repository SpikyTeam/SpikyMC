import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Multiplayer servers saved in servers.dat.  A row can be joined directly,
    which launches the game and connects to the address.
*/
Item {
    id: page

    readonly property var serverModel: instanceWindow.servers
    readonly property bool dialogOpen: addDialog.opened || removeDialog.opened || serverMenu.opened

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
                    name: "lan"
                    size: 22
                    color: Md3.onSecondaryContainer
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Servers")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.titleLarge
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }

                Text {
                    Layout.fillWidth: true
                    text: page.serverModel.count === 1 ? qsTr("1 server") : qsTr("%1 servers").arg(page.serverModel.count)
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                }
            }

            Md3Button {
                text: qsTr("Add server")
                icon: "add"
                variant: "filled"
                onClicked: {
                    nameField.text = "";
                    addressField.text = "";
                    addDialog.open();
                }
            }

            Md3IconButton {
                icon: "folder_open"
                tooltip: qsTr("Open .minecraft folder")
                accessibleName: tooltip
                variant: "outlined"
                onClicked: page.serverModel.openFolder()
            }

            Md3IconButton {
                icon: "refresh"
                tooltip: qsTr("Reload server list")
                accessibleName: tooltip
                variant: "outlined"
                onClicked: page.serverModel.reload()
            }
        }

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
                model: page.serverModel
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                delegate: Rectangle {
                    id: row

                    required property int index
                    required property string name
                    required property string address
                    required property bool hasIcon

                    width: list.width
                    height: 72
                    radius: Md3.shapeMedium
                    color: rowMouse.containsMouse ? Md3.surfaceContainerHigh : Md3.surfaceContainerLow
                    border.width: activeFocus ? 2 : 1
                    border.color: activeFocus ? Md3.primary : Md3.outlineVariant
                    activeFocusOnTab: true
                    Behavior on color { ColorAnimation { duration: 120 } }

                    readonly property bool canJoin: instanceWindow.canLaunch && !instanceWindow.running && !instanceWindow.launching

                    Keys.onReturnPressed: if (canJoin) instanceWindow.joinServer(row.index)
                    Keys.onEnterPressed: if (canJoin) instanceWindow.joinServer(row.index)
                    Keys.onSpacePressed: if (canJoin) instanceWindow.joinServer(row.index)

                    Accessible.role: Accessible.ListItem
                    Accessible.name: row.name
                    Accessible.description: row.address
                    Accessible.focusable: true
                    Accessible.onPressAction: if (canJoin) instanceWindow.joinServer(row.index)

                    Rectangle {
                        anchors.left: parent.left
                        anchors.leftMargin: 14
                        anchors.verticalCenter: parent.verticalCenter
                        width: 40
                        height: 40
                        radius: 20
                        color: Md3.tertiaryContainer

                        Text {
                            anchors.centerIn: parent
                            text: row.name.length > 0 ? row.name.charAt(0).toUpperCase() : "?"
                            color: Md3.onTertiaryContainer
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.titleMedium
                            font.weight: Font.Bold
                        }
                    }

                    ColumnLayout {
                        anchors.left: parent.left
                        anchors.leftMargin: 68
                        anchors.right: joinButton.left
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
                            text: row.address
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            elide: Text.ElideRight
                        }
                    }

                    Md3Button {
                        id: joinButton
                        anchors.right: menuButton.left
                        anchors.rightMargin: 4
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("Join")
                        icon: "play_arrow"
                        variant: "tonal"
                        enabled: row.canJoin
                        onClicked: instanceWindow.joinServer(row.index)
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
                            serverMenu.row = row.index;
                            serverMenu.serverName = row.name;
                            serverMenu.address = row.address;
                            serverMenu.openAnchored(menuButton);
                        }
                    }

                    MouseArea {
                        id: rowMouse
                        anchors.fill: parent
                        anchors.rightMargin: 152
                        hoverEnabled: true
                        enabled: row.canJoin
                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onPressed: (mouse) => {
                            if (mouse.button === Qt.LeftButton)
                                row.forceActiveFocus();
                        }
                        onClicked: instanceWindow.joinServer(row.index)
                    }
                }
            }

            EmptyState {
                anchors.centerIn: parent
                width: Math.min(parent.width - 48, 440)
                visible: page.serverModel.count === 0
                icon: "lan"
                title: qsTr("No servers saved")
                description: qsTr("Add a server address to keep it one click away. You can also add servers from inside the game.")
                actionText: qsTr("Add server")
                actionIcon: "add"
                onActionClicked: {
                    nameField.text = "";
                    addressField.text = "";
                    addDialog.open();
                }
            }
        }
    }

    Md3Dialog {
        id: addDialog

        title: qsTr("Add a server")
        description: qsTr("The address is what you would normally type on the Minecraft multiplayer screen.")
        confirmText: qsTr("Add")
        confirmEnabled: addressField.text.trim().length > 0
        onOpened: addressField.forceInputFocus()
        onClosed: {
            addressField.text = "";
            nameField.text = "";
        }
        onConfirmed: {
            page.serverModel.add(nameField.text, addressField.text);
            addressField.text = "";
            nameField.text = "";
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 12

            Md3TextField {
                id: nameField
                Layout.fillWidth: true
                label: qsTr("Name")
                containerColor: Md3.surfaceContainerHigh
                placeholderText: qsTr("My favourite server")
                onAccepted: {
                    if (addDialog.confirmEnabled)
                        addDialog.confirm();
                    else
                        addressField.forceInputFocus();
                }
            }

            Md3TextField {
                id: addressField
                Layout.fillWidth: true
                label: qsTr("Address")
                containerColor: Md3.surfaceContainerHigh
                placeholderText: qsTr("play.example.com")
                onAccepted: if (addDialog.confirmEnabled) addDialog.confirm()
            }
        }
    }

    Md3Menu {
        id: serverMenu
        property int row: -1
        property string serverName: ""
        property string address: ""

        items: [
            {
                text: qsTr("Join server"),
                icon: "play_arrow",
                enabled: instanceWindow.canLaunch && !instanceWindow.running && !instanceWindow.launching
            },
            { text: qsTr("Copy address"), icon: "content_copy" },
            { separator: true },
            { text: qsTr("Remove"), icon: "delete", destructive: true }
        ]

        onTriggered: (index) => {
            if (index === 0)
                instanceWindow.joinServer(serverMenu.row);
            else if (index === 1)
                instanceWindow.copyText(serverMenu.address);
            else if (index === 3) {
                removeDialog.serverName = serverMenu.serverName;
                removeDialog.row = serverMenu.row;
                removeDialog.open();
            }
        }
    }

    Md3Dialog {
        id: removeDialog
        property int row: -1
        property string serverName: ""

        title: qsTr("Remove “%1”?").arg(serverName)
        description: qsTr("The server is only removed from this instance's saved list. Your world is not affected.")
        confirmText: qsTr("Remove")
        destructive: true
        onConfirmed: {
            if (row >= 0)
                page.serverModel.remove(row);
            row = -1;
        }
    }
}
