import SpikyMC 1.0
import QtQuick

/*!
    Round account avatar.  Loads the Minecraft skin face through the
    `spikyface` image provider and falls back to the player's initial.
*/
Item {
    id: root

    property string accountId: ""
    property string name: ""
    property string iconName: ""
    property bool hasFace: true
    property int revision: 0
    property real size: 40

    implicitWidth: size
    implicitHeight: size

    Rectangle {
        id: background
        anchors.fill: parent
        radius: width / 2
        color: Md3.primaryContainer
        clip: true

        Image {
            id: face
            anchors.fill: parent
            visible: root.hasFace && root.accountId.length > 0 && status === Image.Ready
            source: root.hasFace && root.accountId.length > 0 ? "image://spikyface/" + encodeURIComponent(root.accountId) + "?s=" + Math.round(root.size) + "&v=" + root.revision : ""
            sourceSize: Qt.size(Math.round(root.size * 2), Math.round(root.size * 2))
            fillMode: Image.PreserveAspectCrop
            smooth: true
            mipmap: true
        }

        Text {
            visible: !face.visible && root.iconName.length === 0 && root.name.length > 0
            anchors.centerIn: parent
            text: root.name.charAt(0).toUpperCase()
            color: Md3.onPrimaryContainer
            font.family: Md3.fontFamily
            font.pixelSize: Math.round(root.size * 0.42)
            font.weight: Font.DemiBold
        }

        Md3Icon {
            visible: !face.visible && root.name.length === 0 && root.iconName.length === 0
            anchors.centerIn: parent
            name: "person_add"
            size: root.size * 0.55
            color: Md3.onPrimaryContainer
        }

        Md3Icon {
            visible: !face.visible && root.iconName.length > 0
            anchors.centerIn: parent
            name: root.iconName
            size: root.size * 0.6
            color: Md3.onPrimaryContainer
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: "transparent"
        border.width: 1
        border.color: Md3.outlineVariant
    }
}
