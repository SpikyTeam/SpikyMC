import SpikyMC 1.0
import QtQuick
import QtQuick.Layouts

/*!
    A single instance in the home list.  Shows the instance icon, name,
    version/loader chips and playtime, and exposes launch, stop and a context
    menu.  Selection is driven by the parent.
*/
Item {
    id: root

    property string instanceId: ""
    property string name: ""
    property string group: ""
    property string minecraftVersion: ""
    property string loader: ""
    property string iconKey: ""
    property bool running: false
    property bool canLaunch: true
    property bool broken: false
    property string description: ""
    property real lastPlayed: 0
    property real playtime: 0
    property bool selected: false
    property bool busy: false
    readonly property bool launching: launcher.launchBusy && launcher.launchInstanceId === root.instanceId

    signal playClicked()
    signal stopClicked()
    signal activated()
    signal doubleActivated()
    signal menuClicked()

    implicitHeight: 76
    implicitWidth: 320
    activeFocusOnTab: true

    Rectangle {
        id: surface
        anchors.fill: parent
        radius: Md3.shapeMedium
        color: root.selected ? Md3.secondaryContainer
                             : (hover.hovered ? Md3.surfaceContainerHigh : "transparent")
        border.width: root.activeFocus ? 2 : (root.selected ? 0 : 1)
        border.color: root.activeFocus ? Md3.primary : Md3.outlineVariant
        Behavior on color { ColorAnimation { duration: 140 } }
    }

    Rectangle {
        visible: root.running
        anchors.left: parent.left
        anchors.leftMargin: 0
        anchors.verticalCenter: parent.verticalCenter
        width: 4
        height: 32
        radius: 2
        color: Md3.success
    }

    Rectangle {
        id: iconBox
        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        width: 48
        height: 48
        radius: Md3.shapeMedium
        color: Md3.surfaceContainerHighest
        clip: true

        Image {
            id: icon
            anchors.fill: parent
            source: root.instanceId.length > 0
                    ? "image://spikyicon/" + encodeURIComponent(root.instanceId)
                      + "?k=" + encodeURIComponent(root.iconKey)
                      + "&r=" + launcher.iconRevision
                    : ""
            sourceSize: Qt.size(96, 96)
            fillMode: Image.PreserveAspectFit
            smooth: true
            mipmap: true
            visible: status === Image.Ready
        }

        Md3Icon {
            visible: !icon.visible
            anchors.centerIn: parent
            name: "sports_esports"
            size: 26
            color: Md3.onSurfaceVariant
        }
    }

    ColumnLayout {
        anchors.left: iconBox.right
        anchors.leftMargin: 12
        anchors.right: actions.left
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        spacing: 3

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                Layout.fillWidth: true
                text: root.name
                color: Md3.onSurface
                font.family: Md3.fontFamily
                font.pixelSize: Md3.titleMedium
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }

            Rectangle {
                visible: root.running
                implicitWidth: runningRow.implicitWidth + 14
                implicitHeight: 20
                radius: 10
                color: Md3.primaryContainer

                Row {
                    id: runningRow
                    anchors.centerIn: parent
                    spacing: 4

                    Rectangle {
                        width: 6
                        height: 6
                        radius: 3
                        color: Md3.success
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        text: qsTr("Running")
                        color: Md3.onPrimaryContainer
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.labelSmall
                        font.weight: Font.Medium
                    }
                }
            }

            Rectangle {
                visible: root.launching && !root.running
                implicitWidth: launchingRow.implicitWidth + 14
                implicitHeight: 20
                radius: 10
                color: Md3.primaryContainer

                Row {
                    id: launchingRow
                    anchors.centerIn: parent
                    spacing: 4

                    Md3Icon {
                        name: "rocket_launch"
                        size: 12
                        color: Md3.onPrimaryContainer
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        text: qsTr("Launching")
                        color: Md3.onPrimaryContainer
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.labelSmall
                        font.weight: Font.Medium
                    }
                }
            }

            Rectangle {
                visible: root.broken && !root.running && !root.launching
                implicitWidth: brokenRow.implicitWidth + 14
                implicitHeight: 20
                radius: 10
                color: Md3.errorContainer

                Row {
                    id: brokenRow
                    anchors.centerIn: parent
                    spacing: 4

                    Md3Icon {
                        name: "warning"
                        size: 12
                        color: Md3.onErrorContainer
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        text: qsTr("Broken")
                        color: Md3.onErrorContainer
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.labelSmall
                        font.weight: Font.Medium
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Rectangle {
                visible: root.minecraftVersion.length > 0
                implicitWidth: versionText.implicitWidth + 12
                implicitHeight: 20
                radius: 6
                color: Md3.surfaceContainerHighest

                Text {
                    id: versionText
                    anchors.centerIn: parent
                    text: root.minecraftVersion
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.labelSmall
                    font.weight: Font.Medium
                }
            }

            Rectangle {
                visible: root.loader.length > 0
                implicitWidth: loaderText.implicitWidth + 12
                implicitHeight: 20
                radius: 6
                color: Md3.tertiaryContainer

                Text {
                    id: loaderText
                    anchors.centerIn: parent
                    text: root.loader
                    color: Md3.onTertiaryContainer
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.labelSmall
                    font.weight: Font.Medium
                }
            }

            Item { Layout.fillWidth: true }

            Text {
                visible: root.playtime > 0
                text: launcher.formatPlaytime(root.playtime)
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.labelMedium
                elide: Text.ElideRight
            }
        }
    }

    Row {
        id: actions
        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2

        Md3Button {
            visible: root.running
            width: 44
            height: 44
            text: ""
            variant: "tonal"
            icon: "stop"
            accessibleName: qsTr("Stop %1").arg(root.name)
            onClicked: root.stopClicked()
        }

        Md3Button {
            readonly property bool launchable: root.canLaunch && !root.broken

            visible: !root.running
            width: 44
            height: 44
            text: ""
            variant: launchable ? "filled" : "tonal"
            icon: root.launching ? "rocket_launch" : (launchable ? "play_arrow" : "build")
            enabled: !root.busy && !root.launching && (!launcher.launchBusy || !launchable)
            accessibleName: root.launching ? qsTr("Launching %1").arg(root.name)
                                           : (launchable ? qsTr("Play %1").arg(root.name)
                                                         : qsTr("Edit %1").arg(root.name))
            onClicked: root.playClicked()
        }

        Md3IconButton {
            icon: "more_vert"
            accessibleName: qsTr("More options for %1").arg(root.name)
            implicitWidth: 40
            implicitHeight: 40
            onClicked: root.menuClicked()
        }
    }

    HoverHandler {
        id: hover
        cursorShape: Qt.ArrowCursor
    }

    MouseArea {
        anchors.fill: parent
        anchors.rightMargin: actions.width + 8
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onPressed: (mouse) => {
            if (mouse.button === Qt.LeftButton)
                root.forceActiveFocus();
        }
        onClicked: (mouse) => {
            if (mouse.button === Qt.RightButton)
                root.menuClicked();
            else
                root.activated();
        }
        onDoubleClicked: (mouse) => {
            if (mouse.button === Qt.LeftButton)
                root.doubleActivated();
        }
    }

    Keys.onReturnPressed: root.activated()
    Keys.onEnterPressed: root.activated()
    Keys.onSpacePressed: root.activated()
    Keys.onMenuPressed: root.menuClicked()

    Accessible.role: Accessible.ListItem
    Accessible.name: root.running && root.broken ? qsTr("%1, running, broken").arg(root.name)
                    : root.running ? qsTr("%1, running").arg(root.name)
                    : root.broken ? qsTr("%1, broken").arg(root.name)
                    : root.name
    Accessible.focusable: true
    Accessible.onPressAction: root.activated()
}
