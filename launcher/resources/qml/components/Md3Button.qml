import SpikyMC 1.0
import QtQuick
import QtQuick.Controls

/*!
    Material 3 common button with filled, tonal, outlined, text and elevated
    variants.  Includes hover/focus state layers, press ripple, keyboard
    activation and accessibility metadata.
*/
Item {
    id: root

    property string text: ""
    property string icon: ""
    property string variant: "filled"   // filled | tonal | outlined | text | elevated
    property bool checkable: false
    property bool checked: false
    property bool destructive: false
    property string accessibleName: text
    property color foregroundOverride: "transparent"

    signal clicked()

    implicitWidth: Math.max(64, content.implicitWidth + horizontalPadding * 2)
    implicitHeight: 40
    activeFocusOnTab: enabled

    readonly property real horizontalPadding: icon.length > 0 ? 16 : 24
    readonly property color backgroundColor: {
        if (!root.enabled && variant !== "outlined" && variant !== "text")
            return Qt.rgba(Md3.onSurface.r, Md3.onSurface.g, Md3.onSurface.b, 0.12);
        switch (variant) {
        case "filled": return root.destructive ? Md3.error : Md3.primary
        case "tonal": return root.destructive ? Md3.errorContainer : Md3.secondaryContainer
        case "elevated": return Md3.surfaceContainerLow
        case "outlined":
        case "text": return "transparent"
        default: return root.destructive ? Md3.error : Md3.primary
        }
    }
    readonly property color foregroundColor: {
        if (!root.enabled)
            return Qt.rgba(Md3.onSurface.r, Md3.onSurface.g, Md3.onSurface.b, 0.38);
        if (foregroundOverride.a > 0)
            return foregroundOverride;
        switch (variant) {
        case "filled": return root.destructive ? Md3.onError : Md3.onPrimary
        case "tonal": return root.destructive ? Md3.onErrorContainer : Md3.onSecondaryContainer
        case "elevated": return root.destructive ? Md3.error : Md3.primary
        case "outlined":
        case "text": return root.destructive ? Md3.error : Md3.primary
        default: return root.destructive ? Md3.onError : Md3.onPrimary
        }
    }
    readonly property color stateColor: foregroundColor

    Accessible.role: Accessible.Button
    Accessible.name: root.accessibleName
    Accessible.onPressAction: if (root.enabled) root.clicked()

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: root.backgroundColor
        border.width: root.variant === "outlined" ? 1 : (root.variant === "elevated" ? 1 : 0)
        border.color: !root.enabled ? Qt.rgba(Md3.onSurface.r, Md3.onSurface.g, Md3.onSurface.b, 0.12)
                                    : (root.variant === "outlined"
                                       ? (root.destructive ? Md3.error : Md3.outline)
                                       : (root.variant === "elevated" && root.destructive
                                          ? Md3.error : Md3.outlineVariant))
    }

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: root.stateColor
        opacity: !root.enabled ? 0 : mouse.pressed ? 0.12 : (mouse.containsMouse ? 0.08 : 0)
        Behavior on opacity { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
    }

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: "transparent"
        border.width: root.activeFocus ? 2 : 0
        border.color: root.destructive ? Md3.error : Md3.primary
        visible: root.activeFocus
    }

    Row {
        id: content
        anchors.centerIn: parent
        spacing: 8

        Md3Icon {
            name: root.icon
            size: 18
            color: root.foregroundColor
            visible: root.icon.length > 0
            anchors.verticalCenter: parent.verticalCenter
        }

        Text {
            text: root.text
            color: root.foregroundColor
            font.family: Md3.fontFamily
            font.pixelSize: Md3.labelLarge
            font.weight: Font.Medium
            font.letterSpacing: 0.1
            visible: text.length > 0
            anchors.verticalCenter: parent.verticalCenter
        }
    }

    PressRipple {
        id: ripple
        anchors.fill: parent
        color: root.stateColor
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        enabled: root.enabled
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onPressed: (event) => {
            root.forceActiveFocus();
            ripple.burst(event.x, event.y);
        }
        onClicked: root.clicked()
    }

    Keys.onReturnPressed: if (root.enabled) root.clicked()
    Keys.onEnterPressed: if (root.enabled) root.clicked()
    Keys.onSpacePressed: if (root.enabled) root.clicked()
}
