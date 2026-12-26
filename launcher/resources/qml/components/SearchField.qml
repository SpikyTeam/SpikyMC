import SpikyMC 1.0
import QtQuick
import QtQuick.Controls

/*!
    Search field with a leading magnifier, inline clear button and a small
    keyboard shortcut hint.  Emits `textChanged` and `accepted`.
*/
Item {
    id: root

    property alias text: input.text
    property alias inputActiveFocus: input.activeFocus
    property string placeholder: qsTr("Search")
    property string shortcutHint: ""
    property color containerColor: Md3.surfaceContainerHigh
    property bool navigationKeysEnabled: false

    signal accepted()
    signal navigateUp()
    signal navigateDown()
    signal escapeRequested()

    function forceInputFocus() {
        input.forceActiveFocus();
    }

    implicitWidth: 280
    implicitHeight: 44
    opacity: enabled ? 1 : 0.5

    Rectangle {
        id: field
        anchors.fill: parent
        radius: height / 2
        color: root.containerColor
        border.width: input.activeFocus ? 2 : 0
        border.color: Md3.primary
        Behavior on border.width { NumberAnimation { duration: 120 } }
    }

    Md3Icon {
        id: leading
        anchors.left: parent.left
        anchors.leftMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        name: "search"
        size: 20
        color: input.activeFocus ? Md3.primary : Md3.onSurfaceVariant
    }

    TextField {
        id: input
        anchors.left: leading.right
        anchors.leftMargin: 10
        anchors.right: clearButton.visible ? clearButton.left : shortcut.visible ? shortcut.left : parent.right
        anchors.rightMargin: 10
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        enabled: root.enabled
        background: null
        leftPadding: 0
        rightPadding: 0
        color: Md3.onSurface
        placeholderText: root.placeholder
        placeholderTextColor: Md3.onSurfaceVariant
        selectionColor: Md3.primary
        selectedTextColor: Md3.onPrimary
        font.family: Md3.fontFamily
        font.pixelSize: Md3.bodyMedium
        verticalAlignment: TextInput.AlignVCenter
        onAccepted: root.accepted()
        Keys.onUpPressed: (event) => {
            if (root.navigationKeysEnabled) {
                root.navigateUp();
                event.accepted = true;
            }
        }
        Keys.onDownPressed: (event) => {
            if (root.navigationKeysEnabled) {
                root.navigateDown();
                event.accepted = true;
            }
        }
        Keys.onEscapePressed: (event) => {
            if (root.navigationKeysEnabled) {
                root.escapeRequested();
                event.accepted = true;
            }
        }
    }

    Md3IconButton {
        id: clearButton
        visible: input.text.length > 0
        anchors.right: parent.right
        anchors.rightMargin: 2
        anchors.verticalCenter: parent.verticalCenter
        icon: "close"
        accessibleName: qsTr("Clear search")
        implicitWidth: 40
        implicitHeight: 40
        onClicked: {
            input.clear();
            input.forceActiveFocus();
        }
    }

    Rectangle {
        id: shortcut
        visible: root.shortcutHint.length > 0 && input.text.length === 0
        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        implicitWidth: hintText.implicitWidth + 12
        implicitHeight: 22
        radius: Md3.shapeExtraSmall
        color: Md3.surfaceContainerHighest
        border.width: 1
        border.color: Md3.outlineVariant

        Text {
            id: hintText
            anchors.centerIn: parent
            text: root.shortcutHint
            color: Md3.onSurfaceVariant
            font.family: Md3.fontFamily
            font.pixelSize: Md3.labelSmall
            font.weight: Font.Medium
        }
    }

    MouseArea {
        anchors.fill: parent
        enabled: root.enabled
        onClicked: input.forceActiveFocus()
        z: -1
    }
}
