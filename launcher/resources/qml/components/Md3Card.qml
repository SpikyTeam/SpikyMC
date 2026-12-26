import SpikyMC 1.0
import QtQuick

/*!
    Material 3 card.  Children are placed inside a padded content area.
*/
Rectangle {
    id: root

    default property alias content: contentItem.data
    property color containerColor: Md3.surfaceContainerLow
    property real padding: 16
    property bool interactive: false
    property bool selected: false

    implicitWidth: 320
    implicitHeight: contentItem.childrenRect.height + padding * 2
    radius: Md3.shapeMedium
    color: interactive
           ? (mouse.containsMouse ? Md3.surfaceContainerHigh : containerColor)
           : containerColor
    border.width: selected ? 2 : 1
    border.color: selected ? Md3.primary : Md3.outlineVariant
    Behavior on color { ColorAnimation { duration: 150 } }

    Item {
        id: contentItem
        anchors.fill: parent
        anchors.margins: root.padding
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        z: -1
        enabled: root.interactive
        hoverEnabled: root.interactive
        acceptedButtons: Qt.NoButton
    }
}
