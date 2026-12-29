import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*!
    Editable key/value map bound to a global settings JSON object.

    Values are kept locally while the user types and written back to the
    controller when an entry is committed or removed.  The list is refreshed
    whenever the controller reloads settings from disk.
*/
ColumnLayout {
    id: root

    property string mapKey: ""
    property bool requireValue: false
    property string keyLabel: qsTr("Name")
    property string valueLabel: qsTr("Value")
    property var rows: []

    spacing: 8

    Component.onCompleted: root.reload()

    Connections {
        target: globalSettings
        function onLoaded() { root.reload(); }
        function onSaved() { root.reload(); }
    }

    function reload() {
        const source = globalSettings.mapEntries(root.mapKey);
        const copy = [];
        for (let i = 0; i < source.length; ++i) {
            copy.push({
                key: String(source[i].key || ""),
                value: String(source[i].value || "")
            });
        }
        root.rows = copy;
    }

    function commit() {
        const out = [];
        for (let i = 0; i < root.rows.length; ++i)
            out.push({ key: root.rows[i].key, value: root.rows[i].value });
        globalSettings.setMapEntries(root.mapKey, out);
    }

    function updateRow(index, key, value) {
        if (index < 0 || index >= root.rows.length)
            return;
        if (root.rows[index].key === key && root.rows[index].value === value)
            return;
        // Mutate the existing entry in place instead of replacing the model
        // array, so the text field keeps focus while the user types.
        root.rows[index].key = key;
        root.rows[index].value = value;
    }

    function addRow() {
        const copy = [];
        for (let i = 0; i < root.rows.length; ++i)
            copy.push({ key: root.rows[i].key, value: root.rows[i].value });
        copy.push({ key: "", value: "" });
        root.rows = copy;
    }

    function removeRow(index) {
        if (index < 0 || index >= root.rows.length)
            return;
        const copy = [];
        for (let i = 0; i < root.rows.length; ++i)
            copy.push({ key: root.rows[i].key, value: root.rows[i].value });
        copy.splice(index, 1);
        root.rows = copy;
        root.commit();
    }

    Text {
        visible: root.rows.length === 0
        Layout.fillWidth: true
        text: qsTr("No entries yet. Add one below.")
        color: Md3.onSurfaceVariant
        font.family: Md3.fontFamily
        font.pixelSize: Md3.bodySmall
    }

    Repeater {
        model: root.rows

        delegate: RowLayout {
            id: entryRow
            required property var modelData
            required property int index

            function syncFromModel() {
                const key = entryRow.modelData && entryRow.modelData.key !== undefined
                            ? String(entryRow.modelData.key) : "";
                const value = entryRow.modelData && entryRow.modelData.value !== undefined
                              ? String(entryRow.modelData.value) : "";
                if (keyField.text !== key)
                    keyField.text = key;
                if (valueField.text !== value)
                    valueField.text = value;
            }

            Layout.fillWidth: true
            spacing: 8

            Component.onCompleted: entryRow.syncFromModel()
            onModelDataChanged: entryRow.syncFromModel()

            Md3TextField {
                id: keyField
                Layout.fillWidth: true
                Layout.preferredWidth: 220
                Layout.minimumWidth: 140
                label: root.keyLabel
                containerColor: Md3.surfaceContainerLow
                readonly property bool missing: keyField.text.trim().length === 0
                                                  && valueField.text.trim().length > 0
                error: missing
                helperText: missing ? qsTr("This field is required.") : ""
                onEdited: root.updateRow(entryRow.index, keyField.text, valueField.text)
                onEditingFinished: {
                    root.updateRow(entryRow.index, keyField.text, valueField.text);
                    root.commit();
                }
            }

            Md3TextField {
                id: valueField
                Layout.fillWidth: true
                Layout.preferredWidth: 340
                label: root.valueLabel
                containerColor: Md3.surfaceContainerLow
                readonly property bool missing: root.requireValue && keyField.text.trim().length > 0
                                                  && valueField.text.trim().length === 0
                error: missing
                helperText: missing ? qsTr("This field is required.") : ""
                onEdited: root.updateRow(entryRow.index, keyField.text, valueField.text)
                onEditingFinished: {
                    root.updateRow(entryRow.index, keyField.text, valueField.text);
                    root.commit();
                }
            }

            Md3IconButton {
                icon: "delete"
                tooltip: qsTr("Remove entry")
                accessibleName: qsTr("Remove entry %1").arg(entryRow.index + 1)
                onClicked: root.removeRow(entryRow.index)
            }
        }
    }

    Md3Button {
        Layout.alignment: Qt.AlignLeft
        text: qsTr("Add entry")
        icon: "add"
        variant: "outlined"
        onClicked: root.addRow()
    }
}
