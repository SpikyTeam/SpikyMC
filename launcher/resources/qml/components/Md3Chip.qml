import SpikyMC 1.0
import QtQuick

/*!
    Material 3 filter chip.  Used for groups and quick filters.
*/
Item {
    id: root

    property string text: ""
    property string icon: ""
    property bool selected: false
    property bool interactive: true

    signal clicked()

    implicitWidth: chipContent.implicitWidth + 28
    implicitHeight: 32
    opacity: enabled ? 1.0 : 0.38
    activeFocusOnTab: interactive && enabled

    Accessible.role: Accessible.Button
    Accessible.name: root.text
    Accessible.focusable: root.activeFocusOnTab
    Accessible.checkable: true
    Accessible.checked: root.selected
    Accessible.onPressAction: { if (root.interactive && root.enabled) root.clicked() }

    Rectangle {
        anchors.fill: parent
        radius: Md3.shapeSmall
        color: root.selected ? Md3.secondaryContainer : "transparent"
        border.width: 1
        border.color: root.selected ? "transparent" : Md3.outline
    }

    Rectangle {
        anchors.fill: parent
        radius: Md3.shapeSmall
        color: root.selected ? Md3.primary : Md3.onSurface
        opacity: root.interactive && !root.selected ? (mouse.containsMouse ? 0.08 : 0) : 0
        Behavior on opacity { NumberAnimation { duration: 120 } }
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: -2
        radius: Md3.shapeSmall + 2
        color: "transparent"
        border.width: root.activeFocus ? 2 : 0
        border.color: Md3.primary
    }

    Row {
        id: chipContent
        anchors.centerIn: parent
        spacing: 8

        Md3Icon {
            name: root.selected ? "check" : root.icon
            size: 18
            color: root.selected ? Md3.onSecondaryContainer : Md3.onSurfaceVariant
            visible: root.selected || root.icon.length > 0
            anchors.verticalCenter: parent.verticalCenter
        }

        Text {
            text: root.text
            color: root.selected ? Md3.onSecondaryContainer : Md3.onSurfaceVariant
            font.family: Md3.fontFamily
            font.pixelSize: Md3.labelLarge
            font.weight: Font.Medium
            anchors.verticalCenter: parent.verticalCenter
        }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        enabled: root.enabled && root.interactive
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: {
            root.forceActiveFocus();
            root.clicked();
        }
    }

    Keys.onReturnPressed: if (root.interactive && root.enabled) root.clicked()
    Keys.onEnterPressed: if (root.interactive && root.enabled) root.clicked()
    Keys.onSpacePressed: if (root.interactive && root.enabled) root.clicked()
}
