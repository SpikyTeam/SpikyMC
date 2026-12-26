import SpikyMC 1.0
import QtQuick
import QtQuick.Layouts

/*!
    Friendly empty state with an icon, headline, supporting text and an
    optional primary action.
*/
Item {
    id: root

    property string icon: "inventory_2"
    property string title: ""
    property string description: ""
    property string actionText: ""
    property string actionIcon: ""
    property bool compact: false

    signal actionClicked()

    implicitWidth: 360
    implicitHeight: content.implicitHeight

    ColumnLayout {
        id: content
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 420)
        spacing: root.compact ? 8 : 12

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            width: root.compact ? 64 : 88
            height: width
            radius: width / 2
            color: Md3.surfaceContainerHigh

            Md3Icon {
                anchors.centerIn: parent
                name: root.icon
                size: Math.round(parent.width * 0.45)
                color: Md3.onSurfaceVariant
            }
        }

        Item { Layout.preferredHeight: 4; Layout.fillWidth: true }

        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: root.title
            color: Md3.onSurface
            font.family: Md3.fontFamily
            font.pixelSize: root.compact ? Md3.titleMedium : Md3.titleLarge
            font.weight: Font.DemiBold
            wrapMode: Text.Wrap
        }

        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            visible: root.description.length > 0
            text: root.description
            color: Md3.onSurfaceVariant
            font.family: Md3.fontFamily
            font.pixelSize: Md3.bodyMedium
            lineHeight: 1.35
            wrapMode: Text.Wrap
        }

        Item { Layout.preferredHeight: 8; Layout.fillWidth: true; visible: root.actionText.length > 0 }

        Md3Button {
            Layout.alignment: Qt.AlignHCenter
            visible: root.actionText.length > 0
            text: root.actionText
            icon: root.actionIcon
            onClicked: root.actionClicked()
        }
    }
}
