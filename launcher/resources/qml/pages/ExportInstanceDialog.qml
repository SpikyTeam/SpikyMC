import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Material 3 instance export dialog.  Files can be excluded from the archive
    by toggling them in the tree; exclusions are remembered in .packignore.
*/
Popup {
    id: root
    objectName: "exportInstanceDialog"

    property var controller: launcher.exportController

    readonly property bool busy: controller && controller.busy
    readonly property bool pack: format.currentIndex !== 0
    property bool details: false

    parent: Overlay.overlay
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    width: Math.min(parent ? parent.width - 48 : 760, 760)
    height: Math.min(parent ? parent.height - 48 : 740, 740)
    padding: 0
    modal: true
    dim: true
    focus: true
    closePolicy: Popup.NoAutoClose

    Overlay.modal: Rectangle {
        color: Qt.rgba(0, 0, 0, 0.45)
    }

    background: null

    function openFor(instanceId) {
        if (!controller || busy)
            return;
        controller.openFor(instanceId);
        format.currentIndex = 0;
        details = false;
        const defaults = controller.packDefaults();
        packName.text = defaults.name;
        version.text = defaults.version;
        summaryField.text = defaults.summary;
        author.text = defaults.author;
        optional.checked = defaults.optional;
        useMemory.checked = defaults.useMemory;
        memory.value = defaults.memory;
        open();
    }

    function requestClose() {
        if (busy)
            return;
        root.close();
    }

    onClosed: if (controller) controller.close()

    Connections {
        target: root.controller
        ignoreUnknownSignals: true
        function onExportFinished(path) {
            root.close();
        }
    }

    Shortcut {
        sequence: "Esc"
        enabled: root.opened && !root.busy
        onActivated: root.requestClose()
    }

    contentItem: Rectangle {
        color: Md3.surfaceContainerHigh
        radius: Md3.shapeExtraLarge
        clip: true

        ColumnLayout {
            anchors.fill: parent
            spacing: 0
            enabled: !root.busy

            // ---- Header ----------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.rightMargin: 12
                Layout.topMargin: 14
                Layout.bottomMargin: 10
                spacing: 12

                Rectangle {
                    implicitWidth: 42
                    implicitHeight: 42
                    radius: 21
                    color: Md3.primaryContainer

                    Md3Icon {
                        anchors.centerIn: parent
                        name: "deployed_code"
                        size: 22
                        color: Md3.onPrimaryContainer
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Export instance")
                        color: Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.titleLarge
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.controller && root.controller.instanceName.length > 0
                              ? qsTr("Choose what to include in the archive for \"%1\".").arg(root.controller.instanceName)
                              : qsTr("Choose what to include in the archive.")
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodySmall
                        elide: Text.ElideRight
                    }
                }

                Md3IconButton {
                    icon: "close"
                    tooltip: qsTr("Close")
                    accessibleName: tooltip
                    enabled: !root.busy
                    onClicked: root.requestClose()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: Md3.outlineVariant
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.rightMargin: 20
                Layout.topMargin: 14
                spacing: 12
                Md3ComboBox {
                    id: format
                    Layout.fillWidth: true
                    label: qsTr("Format")
                    model: [qsTr("Instance archive (.zip)"), qsTr("Modrinth (.mrpack)"), qsTr("CurseForge (.zip)")]
                    currentIndex: 0
                    onActivated: index => {
                        root.controller.setPackMode(index !== 0);
                        root.details = index !== 0;
                    }
                }
                Md3Button {
                    visible: root.pack
                    text: root.details ? qsTr("Choose files") : qsTr("Pack details")
                    variant: "tonal"
                    onClicked: root.details = !root.details
                }
            }

            Flickable {
                id: options
                visible: root.details
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.margins: 20
                clip: true
                contentHeight: fields.implicitHeight + 20
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                ColumnLayout {
                    id: fields
                    y: 8
                    width: options.width - 12
                    spacing: 16
                    Md3TextField {
                        id: packName
                        containerColor: Md3.surfaceContainerHigh
                        Layout.fillWidth: true
                        label: qsTr("Pack name")
                        placeholderText: root.controller ? root.controller.instanceName : ""
                    }
                    Md3TextField {
                        id: version
                        containerColor: Md3.surfaceContainerHigh
                        Layout.fillWidth: true
                        label: qsTr("Version")
                        error: !text.trim()
                        helperText: error ? qsTr("Enter a pack version.") : ""
                    }
                    Md3TextArea {
                        id: summaryField
                        visible: format.currentIndex === 1
                        Layout.fillWidth: true
                        label: qsTr("Summary")
                        containerColor: Md3.surfaceContainerHigh
                    }
                    Md3TextField {
                        id: author
                        containerColor: Md3.surfaceContainerHigh
                        visible: format.currentIndex === 2
                        Layout.fillWidth: true
                        label: qsTr("Author")
                    }
                    RowLayout {
                        visible: format.currentIndex === 2
                        Layout.fillWidth: true
                        Md3Switch {
                            id: useMemory
                            accessibleName: memory.label
                            onToggled: value => checked = value
                        }
                        Md3NumberField {
                            id: memory
                            Layout.fillWidth: true
                            enabled: useMemory.checked
                            label: qsTr("Recommended memory (MiB)")
                            from: 8
                            to: 32768
                            onValueEdited: newValue => value = newValue
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            id: optionalLabel
                            Layout.fillWidth: true
                            text: qsTr("Mark disabled files as optional")
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodyLarge
                            wrapMode: Text.Wrap
                        }
                        Md3Switch {
                            id: optional
                            accessibleName: optionalLabel.text
                            onToggled: value => checked = value
                        }
                    }
                }
            }

            // ---- File tree --------------------------------------------------
            Rectangle {
                visible: !root.details
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.leftMargin: 20
                Layout.rightMargin: 20
                Layout.topMargin: 14
                Layout.bottomMargin: 10
                radius: Md3.shapeLarge
                color: Md3.surfaceContainer
                border.width: 1
                border.color: Md3.outlineVariant
                clip: true

                ListView {
                    id: fileList
                    anchors.fill: parent
                    anchors.margins: 4
                    clip: true
                    spacing: 0
                    model: root.controller ? root.controller.model : null
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                    delegate: Item {
                        id: fileRow
                        required property int index
                        required property string name
                        required property string path
                        required property int depth
                        required property bool isDir
                        required property int checkState

                        width: fileList.width
                        height: 40

                        activeFocusOnTab: !root.busy
                        Accessible.role: Accessible.ListItem
                        Accessible.name: name
                        Accessible.description: path
                        Accessible.focusable: true
                        Accessible.checkable: true
                        Accessible.checked: checkState === 1
                        Accessible.onPressAction: {
                            if (root.controller)
                                root.controller.toggleRow(fileRow.index);
                        }
                        Keys.onReturnPressed: if (root.controller) root.controller.toggleRow(fileRow.index)
                        Keys.onEnterPressed: if (root.controller) root.controller.toggleRow(fileRow.index)
                        Keys.onSpacePressed: if (root.controller) root.controller.toggleRow(fileRow.index)
                        onActiveFocusChanged: {
                            if (activeFocus)
                                fileList.positionViewAtIndex(index, ListView.Contain);
                        }

                        Rectangle {
                            anchors.fill: parent
                            anchors.leftMargin: 4
                            anchors.rightMargin: 4
                            anchors.topMargin: 1
                            anchors.bottomMargin: 1
                            radius: Md3.shapeSmall
                            color: rowHover.containsMouse ? Md3.surfaceContainerHigh : "transparent"
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10 + Math.min(fileRow.depth, 10) * 16
                            anchors.rightMargin: 10
                            spacing: 8

                            Rectangle {
                                implicitWidth: 20
                                implicitHeight: 20
                                radius: 4
                                color: fileRow.checkState === 1 ? Md3.primary : "transparent"
                                border.width: fileRow.checkState === 1 ? 0 : 2
                                border.color: Md3.onSurfaceVariant

                                Md3Icon {
                                    anchors.centerIn: parent
                                    visible: fileRow.checkState === 1
                                    name: "check"
                                    size: 16
                                    color: Md3.onPrimary
                                }

                                Rectangle {
                                    anchors.centerIn: parent
                                    visible: fileRow.checkState === 2
                                    width: 10
                                    height: 10
                                    radius: 2
                                    color: Md3.primary
                                }
                            }

                            Md3Icon {
                                name: fileRow.isDir ? "folder" : "description"
                                size: 18
                                color: fileRow.isDir ? Md3.primary : Md3.onSurfaceVariant
                            }

                            Text {
                                Layout.fillWidth: true
                                text: fileRow.name
                                color: fileRow.checkState === 0 ? Md3.onSurfaceVariant : Md3.onSurface
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.bodyMedium
                                font.weight: fileRow.isDir ? Font.Medium : Font.Normal
                                elide: Text.ElideRight
                            }
                        }

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: -1
                            radius: Md3.shapeSmall + 1
                            color: "transparent"
                            visible: fileRow.activeFocus
                            border.width: 2
                            border.color: Md3.primary
                        }

                        MouseArea {
                            id: rowHover
                            anchors.fill: parent
                            hoverEnabled: true
                            enabled: !root.busy
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                fileRow.forceActiveFocus();
                                if (root.controller)
                                    root.controller.toggleRow(fileRow.index);
                            }
                        }
                    }
                }

                EmptyState {
                    anchors.centerIn: parent
                    width: Math.min(parent.width - 40, 340)
                    visible: root.controller && root.controller.model.count === 0
                    compact: true
                    icon: "inventory_2"
                    title: qsTr("Nothing to export")
                    description: qsTr("This instance folder does not contain any files.")
                }
            }

            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                Layout.bottomMargin: 10
                text: qsTr("Unchecked items are stored in .packignore and skipped when exporting.")
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
                wrapMode: Text.Wrap
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: Md3.outlineVariant
            }

            // ---- Footer ----------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.rightMargin: 16
                Layout.topMargin: 12
                Layout.bottomMargin: 14
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    text: root.controller ? root.controller.summary : ""
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    elide: Text.ElideRight
                }

                Md3Button {
                    text: qsTr("Open folder")
                    visible: root.width > 560
                    icon: "folder_open"
                    variant: "text"
                    enabled: !root.busy
                    onClicked: root.controller.openInstanceFolder()
                }

                Md3Button {
                    text: qsTr("Cancel")
                    variant: "text"
                    enabled: !root.busy
                    onClicked: root.requestClose()
                }

                Md3Button {
                    text: qsTr("Export…")
                    icon: "download"
                    enabled: !root.busy && root.controller && (root.pack ? version.text.trim().length > 0 : root.controller.model.count > 0)
                    onClicked: {
                        memory.commit();
                        root.controller.exportArchive({
                            format: format.currentIndex, name: packName.text, version: version.text,
                            summary: summaryField.text, author: author.text, optional: optional.checked,
                            memory: useMemory.checked ? memory.value : 0
                        });
                    }
                }
            }
        }

        // ---- Busy overlay ---------------------------------------------------
        Rectangle {
            anchors.fill: parent
            visible: root.busy
            color: Qt.rgba(Md3.surfaceContainerHigh.r, Md3.surfaceContainerHigh.g,
                           Md3.surfaceContainerHigh.b, 0.82)
            z: 20

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
            }

            Rectangle {
                anchors.centerIn: parent
                width: Math.min(parent.width - 48, 380)
                implicitHeight: busyColumn.implicitHeight + 40
                radius: Md3.shapeLarge
                color: Md3.surfaceContainer
                border.width: 1
                border.color: Md3.outlineVariant

                ColumnLayout {
                    id: busyColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 20
                    spacing: 14

                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        text: root.controller && root.controller.status.length > 0
                              ? root.controller.status
                              : qsTr("Exporting instance…")
                        color: Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodyMedium
                        wrapMode: Text.Wrap
                    }

                    Md3Progress {
                        Layout.fillWidth: true
                        value: root.controller ? root.controller.progress : -1
                        thickness: 4
                    }

                    Md3Button {
                        Layout.alignment: Qt.AlignHCenter
                        text: qsTr("Cancel")
                        variant: "text"
                        onClicked: root.controller.cancelExport()
                    }
                }
            }
        }
    }
}
