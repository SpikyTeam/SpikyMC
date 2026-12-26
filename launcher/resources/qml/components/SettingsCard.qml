import SpikyMC 1.0
import QtQuick
import QtQuick.Layouts

/*!
    A Material 3 settings card with an icon, title and a column of rows.
*/
Rectangle {
    id: root

    property string icon: "settings"
    property string title: ""
    property string description: ""

    default property alias body: bodyColumn.data

    implicitWidth: 480
    implicitHeight: layout.implicitHeight + 32
    radius: Md3.shapeLarge
    color: Md3.surfaceContainerLow
    border.width: 1
    border.color: Md3.outlineVariant

    ColumnLayout {
        id: layout
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Rectangle {
                width: 40
                height: 40
                radius: 20
                color: Md3.secondaryContainer

                Md3Icon {
                    anchors.centerIn: parent
                    name: root.icon
                    size: 20
                    color: Md3.onSecondaryContainer
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                Text {
                    Layout.fillWidth: true
                    text: root.title
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.titleMedium
                    font.weight: Font.DemiBold
                }

                Text {
                    Layout.fillWidth: true
                    visible: root.description.length > 0
                    text: root.description
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    elide: Text.ElideRight
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: Md3.outlineVariant
        }

        ColumnLayout {
            id: bodyColumn
            Layout.fillWidth: true
            spacing: 12
        }
    }
}
