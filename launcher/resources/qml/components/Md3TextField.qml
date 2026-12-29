import SpikyMC 1.0
import QtQuick
import QtQuick.Controls

/*!
    Material 3 outlined text field with a floating label, optional leading and
    trailing icons, a clear button and supporting text.
*/
Item {
    id: root

    property string label: ""
    property alias text: input.text
    property string placeholderText: ""
    property alias readOnly: input.readOnly
    property alias validator: input.validator
    property alias echoMode: input.echoMode
    property alias maximumLength: input.maximumLength
    property alias inputMethodHints: input.inputMethodHints
    property alias cursorPosition: input.cursorPosition
    property string leadingIcon: ""
    property string trailingIcon: ""
    property string trailingTooltip: ""
    property string trailingAccessibleName: ""
    property bool showClearButton: false
    property bool error: false
    property string helperText: ""
    property color containerColor: Md3.surface
    property bool _suppressEdited: false

    readonly property alias inputActiveFocus: input.activeFocus

    signal accepted()
    signal editingFinished()
    signal trailingClicked()
    signal edited()

    function forceInputFocus() {
        input.forceActiveFocus();
    }

    implicitWidth: 280
    implicitHeight: helperText.length > 0 ? 76 : 56
    opacity: enabled ? 1.0 : 0.38

    Accessible.name: root.label.length > 0 ? root.label : root.placeholderText
    Accessible.description: root.helperText

    readonly property bool floating: input.activeFocus || input.text.length > 0
    readonly property bool hovering: hoverHandler.hovered
    readonly property bool clearVisible: root.showClearButton && input.text.length > 0
    readonly property bool trailingVisible: root.trailingIcon.length > 0
    readonly property int rightButtons: (clearVisible ? 1 : 0) + (trailingVisible ? 1 : 0)
    readonly property color borderColor: root.error
                                        ? Md3.error
                                        : (input.activeFocus ? Md3.primary
                                                            : (hovering ? Md3.onSurface : Md3.outline))

    Rectangle {
        id: field
        width: parent.width
        height: 56
        radius: Md3.shapeExtraSmall
        color: "transparent"
        border.width: input.activeFocus || root.error ? 2 : 1
        border.color: root.borderColor
        Behavior on border.color { ColorAnimation { duration: 120 } }
    }

    Rectangle {
        visible: root.label.length > 0
        x: 12
        y: root.floating ? -8 : (field.height - height) / 2
        width: labelText.implicitWidth + 8
        height: labelText.implicitHeight
        color: root.containerColor
        opacity: root.floating ? 1 : 0
        Behavior on y { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
        Behavior on opacity { NumberAnimation { duration: 120 } }

        Text {
            id: labelText
            anchors.centerIn: parent
            text: root.label
            color: root.error ? Md3.error : (input.activeFocus ? Md3.primary : Md3.onSurfaceVariant)
            font.family: Md3.fontFamily
            font.pixelSize: Md3.bodySmall
            font.weight: Font.Medium
        }
    }

    Text {
        visible: root.label.length > 0 && !root.floating
        anchors.left: parent.left
        anchors.leftMargin: root.leadingIcon.length > 0 ? 44 : 16
        anchors.verticalCenter: field.verticalCenter
        text: root.label
        color: Md3.onSurfaceVariant
        font.family: Md3.fontFamily
        font.pixelSize: Md3.bodyLarge
        opacity: 0.9
    }

    Md3Icon {
        visible: root.leadingIcon.length > 0
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.verticalCenter: field.verticalCenter
        name: root.leadingIcon
        size: 20
        color: input.activeFocus ? Md3.primary : Md3.onSurfaceVariant
    }

    TextField {
        id: input
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 56
        leftPadding: root.leadingIcon.length > 0 ? 44 : 16
        rightPadding: root.rightButtons > 0 ? 16 + root.rightButtons * 40 : 16
        topPadding: 8
        bottomPadding: 8
        background: null
        color: Md3.onSurface
        placeholderText: root.label.length > 0
                         ? (input.activeFocus ? root.placeholderText : "")
                         : root.placeholderText
        placeholderTextColor: Md3.onSurfaceVariant
        selectionColor: Md3.primary
        selectedTextColor: Md3.onPrimary
        font.family: Md3.fontFamily
        font.pixelSize: Md3.bodyLarge
        verticalAlignment: TextInput.AlignVCenter
        onAccepted: root.accepted()
        onEditingFinished: root.editingFinished()
        onTextEdited: if (!root._suppressEdited) root.edited()
    }

    Md3IconButton {
        visible: root.clearVisible
        anchors.right: parent.right
        anchors.rightMargin: root.trailingVisible ? 46 : 6
        anchors.verticalCenter: field.verticalCenter
        icon: "close"
        tooltip: qsTr("Clear")
        accessibleName: qsTr("Clear text")
        onClicked: {
            root._suppressEdited = true;
            input.clear();
            root._suppressEdited = false;
            root.edited();
            input.forceActiveFocus();
        }
    }

    Md3IconButton {
        visible: root.trailingVisible
        anchors.right: parent.right
        anchors.rightMargin: 6
        anchors.verticalCenter: field.verticalCenter
        icon: root.trailingIcon
        tooltip: root.trailingTooltip
        accessibleName: root.trailingAccessibleName.length > 0
                        ? root.trailingAccessibleName
                        : (root.trailingTooltip.length > 0 ? root.trailingTooltip : root.trailingIcon)
        onClicked: root.trailingClicked()
    }

    Text {
        visible: root.helperText.length > 0
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.top: field.bottom
        anchors.topMargin: 4
        text: root.helperText
        color: root.error ? Md3.error : Md3.onSurfaceVariant
        font.family: Md3.fontFamily
        font.pixelSize: Md3.bodySmall
    }

    HoverHandler {
        id: hoverHandler
    }
}
