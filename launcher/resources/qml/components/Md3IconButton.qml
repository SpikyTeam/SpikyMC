import SpikyMC 1.0
import QtQuick
import QtQuick.Controls

/*!
    Material 3 icon button.  Supports standard, filled, tonal and outlined
    variants, an optional selected state (for toggles) and an integrated
    tooltip with a sensible delay.
*/
Item {
    id: root

    property string icon: "help"
    property string tooltip: ""
    property string variant: "standard"   // standard | filled | tonal | outlined
    property bool selected: false
    property string accessibleName: tooltip.length > 0 ? tooltip : icon

    signal clicked()

    implicitWidth: 44
    implicitHeight: 44
    opacity: enabled ? 1.0 : 0.38
    activeFocusOnTab: enabled

    readonly property color backgroundColor: {
        if (selected)
            return Md3.secondaryContainer;
        switch (variant) {
        case "filled": return Md3.primary
        case "tonal": return Md3.secondaryContainer
        case "outlined": return "transparent"
        default: return "transparent"
        }
    }
    readonly property color foregroundColor: {
        if (selected)
            return Md3.onSecondaryContainer;
        switch (variant) {
        case "filled": return Md3.onPrimary
        case "tonal": return Md3.onSecondaryContainer
        default: return Md3.onSurfaceVariant
        }
    }
    readonly property color stateColor: variant === "filled" ? Md3.onPrimary : Md3.onSurfaceVariant

    Accessible.role: Accessible.Button
    Accessible.name: root.accessibleName
    Accessible.onPressAction: { if (root.enabled) root.clicked() }

    Rectangle {
        anchors.centerIn: parent
        width: 40
        height: 40
        radius: 20
        color: root.backgroundColor
        border.width: root.variant === "outlined" ? 1 : 0
        border.color: Md3.outline
    }

    Rectangle {
        anchors.centerIn: parent
        width: 40
        height: 40
        radius: 20
        color: root.stateColor
        opacity: !root.enabled ? 0 : mouse.pressed ? 0.12 : (mouse.containsMouse ? 0.08 : 0)
        Behavior on opacity { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
    }

    Rectangle {
        anchors.centerIn: parent
        width: 44
        height: 44
        radius: 22
        color: "transparent"
        border.width: root.activeFocus ? 2 : 0
        border.color: Md3.primary
    }

    PressRipple {
        id: ripple
        anchors.centerIn: parent
        width: 40
        height: 40
        color: root.stateColor
    }

    Md3Icon {
        anchors.centerIn: parent
        name: root.icon
        size: 22
        color: root.foregroundColor
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        enabled: root.enabled
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onPressed: (event) => {
            root.forceActiveFocus();
            ripple.burst(event.x - (root.width - ripple.width) / 2, event.y - (root.height - ripple.height) / 2);
        }
        onClicked: root.clicked()
        onContainsMouseChanged: {
            if (containsMouse && root.tooltip.length > 0) {
                tooltipTimer.restart();
            } else {
                tooltipTimer.stop();
                tooltipPopup.close();
            }
        }
    }

    Timer {
        id: tooltipTimer
        interval: 550
        repeat: false
        onTriggered: tooltipPopup.open()
    }

    Md3Tooltip {
        id: tooltipPopup
        text: root.tooltip
        anchorItem: root
    }

    Keys.onReturnPressed: if (root.enabled) root.clicked()
    Keys.onEnterPressed: if (root.enabled) root.clicked()
    Keys.onSpacePressed: if (root.enabled) root.clicked()
}
