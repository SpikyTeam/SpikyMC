import SpikyMC 1.0
import QtQuick
import QtQuick.Layouts

/*!
    One labelled setting row.  The control is supplied as the default child and
    is vertically centred on the right.
*/
Item {
    id: root

    property string title: ""
    property string description: ""

    default property alias control: controlHolder.data

    implicitHeight: Math.max(48, Math.max(textColumn.implicitHeight, controlHolder.childrenRect.height))

    RowLayout {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        spacing: 16

        ColumnLayout {
            id: textColumn
            Layout.fillWidth: true
            spacing: 2

            Text {
                Layout.fillWidth: true
                text: root.title
                color: Md3.onSurface
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodyLarge
                font.weight: Font.Medium
                wrapMode: Text.Wrap
            }

            Text {
                Layout.fillWidth: true
                visible: root.description.length > 0
                text: root.description
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
                lineHeight: 1.3
                wrapMode: Text.Wrap
            }
        }

        Item {
            id: controlHolder
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: childrenRect.width
            Layout.preferredHeight: childrenRect.height
        }
    }
}
