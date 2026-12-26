import SpikyMC 1.0
import QtQuick
import QtQuick.Controls

/*!
    Integer input built on the Material 3 outlined text field.  Values are
    clamped to [from, to] and reported through valueEdited() when the user
    finishes editing, so the owner can keep the `value` binding alive.
*/
Item {
    id: root

    property int value: 0
    property int from: 0
    property int to: 2147483647
    property string label: ""
    property string helperText: ""

    signal valueEdited(int newValue)

    implicitWidth: 160
    implicitHeight: field.implicitHeight

    function commit() {
        const parsed = parseInt(field.text, 10);
        if (isNaN(parsed)) {
            field.text = String(root.value);
            return;
        }
        const clamped = Math.max(root.from, Math.min(root.to, parsed));
        field.text = String(clamped);
        if (clamped !== root.value)
            root.valueEdited(clamped);
    }

    Md3TextField {
        id: field
        anchors.fill: parent
        label: root.label
        helperText: root.helperText
        containerColor: Md3.surfaceContainerLow
        text: String(root.value)
        validator: IntValidator { bottom: root.from; top: root.to }
        inputMethodHints: Qt.ImhDigitsOnly
        onEditingFinished: root.commit()
    }

    onValueChanged: field.text = String(root.value)
}
