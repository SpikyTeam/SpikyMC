import SpikyMC 1.0
import QtQuick

/*!
    Material 3 switch with an animated thumb, checkmark and keyboard support.
*/
Item {
    id: root

    property bool checked: false
    property string accessibleName: ""

    signal toggled(bool checked)

    implicitWidth: 52
    implicitHeight: 32
    opacity: enabled ? 1.0 : 0.38
    activeFocusOnTab: enabled

    Accessible.role: Accessible.CheckBox
    Accessible.name: root.accessibleName
    Accessible.focusable: true
    Accessible.checkable: true
    Accessible.checked: root.checked
    Accessible.onToggleAction: root.toggle()
    Accessible.onPressAction: root.toggle()

    function toggle() {
        if (!root.enabled)
            return;
        // The switch is controlled: emit the requested state and let the
        // owner update `checked`, keeping any property binding alive.
        root.toggled(!root.checked);
    }

    Rectangle {
        anchors.centerIn: parent
        width: 52
        height: 32
        radius: 16
        color: root.checked ? Md3.primary : Md3.surfaceContainerHighest
        border.width: root.checked ? 0 : 2
        border.color: Md3.outline
        Behavior on color { ColorAnimation { duration: 180 } }
    }

    Rectangle {
        anchors.centerIn: parent
        width: 48
        height: 48
        radius: 24
        color: "transparent"
        border.width: root.activeFocus ? 2 : 0
        border.color: Md3.primary
    }

    Rectangle {
        id: thumb
        width: root.checked ? 24 : 16
        height: width
        radius: width / 2
        color: root.checked ? Md3.onPrimary : Md3.outline
        x: root.checked ? 52 - width - 4 : 8
        anchors.verticalCenter: parent.verticalCenter
        Behavior on width { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
        Behavior on x { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
        Behavior on color { ColorAnimation { duration: 180 } }

        Md3Icon {
            anchors.centerIn: parent
            name: "check"
            size: 16
            color: Md3.primary
            visible: root.checked
            opacity: root.checked ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: 120 } }
        }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        anchors.margins: -8
        enabled: root.enabled
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: {
            root.forceActiveFocus();
            root.toggle();
        }
    }

    Keys.onReturnPressed: root.toggle()
    Keys.onEnterPressed: root.toggle()
    Keys.onSpacePressed: root.toggle()
}
