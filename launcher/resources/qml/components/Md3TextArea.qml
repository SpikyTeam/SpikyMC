import SpikyMC 1.0
import QtQuick
import QtQuick.Controls

/*!
    Material 3 outlined multi-line text area, used for JVM arguments and logs.
*/
Item {
    id: root

    property string label: ""
    property alias text: input.text
    property alias placeholderText: input.placeholderText
    property alias readOnly: input.readOnly
    property alias wrapMode: input.wrapMode
    property alias font: input.font
    property bool monospace: false
    property int maximumLength: 0
    property color containerColor: "transparent"

    signal edited()

    implicitWidth: 320
    implicitHeight: 132
    opacity: enabled ? 1.0 : 0.38

    Accessible.name: root.label.length > 0 ? root.label : root.placeholderText

    Rectangle {
        anchors.fill: parent
        radius: Md3.shapeExtraSmall
        color: "transparent"
        border.width: input.activeFocus ? 2 : 1
        border.color: input.activeFocus ? Md3.primary : Md3.outline
    }

    Rectangle {
        visible: root.label.length > 0
        x: 12
        y: -8
        width: labelText.implicitWidth + 8
        height: labelText.implicitHeight
        color: root.containerColor

        Text {
            id: labelText
            anchors.centerIn: parent
            text: root.label
            color: input.activeFocus ? Md3.primary : Md3.onSurfaceVariant
            font.family: Md3.fontFamily
            font.pixelSize: Md3.bodySmall
            font.weight: Font.Medium
        }
    }

    TextArea {
        id: input
        anchors.fill: parent
        anchors.margins: 12
        background: null
        color: Md3.onSurface
        placeholderTextColor: Md3.onSurfaceVariant
        selectionColor: Md3.primary
        selectedTextColor: Md3.onPrimary
        font.family: root.monospace ? "monospace" : Md3.fontFamily
        font.pixelSize: root.monospace ? Md3.bodySmall : Md3.bodyMedium
        wrapMode: TextEdit.Wrap
        onTextEdited: root.edited()
        onTextChanged: {
            if (root.maximumLength > 0 && length > root.maximumLength) {
                const previous = cursorPosition;
                remove(root.maximumLength, length);
                cursorPosition = Math.min(previous, root.maximumLength);
            }
        }
    }
}
