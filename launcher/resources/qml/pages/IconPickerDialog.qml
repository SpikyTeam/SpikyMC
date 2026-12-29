import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Material 3 icon picker with search, category filters and custom icon
    management.  Used for instance icons and when copying an instance.
*/
Popup {
    id: root
    objectName: "iconPickerDialog"

    property var iconModel: launcher.icons
    property int iconRevision: launcher.iconRevision
    property string instanceId: ""
    property string currentIconKey: "default"
    property string selectedIconKey: currentIconKey
    property bool compact: width < 640

    readonly property bool selectedIsBuiltin: selectedIconKey.length > 0 && iconModel &&
                                              iconModel.isBuiltin(selectedIconKey)
    readonly property var categories: [
        { id: "all", label: qsTr("All") },
        { id: "modern", label: qsTr("Modern") },
        { id: "legacy", label: qsTr("Legacy") },
        { id: "modpacks", label: qsTr("Modpacks") },
        { id: "custom", label: qsTr("Custom") }
    ]

    signal iconAccepted(string iconKey)

    parent: Overlay.overlay
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    width: Math.min(parent ? parent.width - 48 : 740, 740)
    height: Math.min(parent ? parent.height - 48 : 660, 680)
    padding: 0
    modal: true
    dim: true
    focus: true
    closePolicy: Popup.NoAutoClose

    Overlay.modal: Rectangle {
        color: Qt.rgba(0, 0, 0, 0.45)
    }

    background: null

    function openFor(instance, iconKey) {
        instanceId = instance || "";
        currentIconKey = iconKey && iconKey.length > 0 ? iconKey : "default";
        selectedIconKey = currentIconKey;
        open();
    }

    function acceptSelection() {
        if (selectedIconKey.length === 0)
            return;
        iconAccepted(selectedIconKey);
        close();
    }

    onOpened: {
        if (iconModel) {
            iconModel.search = "";
            iconModel.category = "all";
        }
        searchField.text = "";
        selectedIconKey = currentIconKey;
        searchField.forceInputFocus();
    }

    property string pendingDeleteKey: ""

    Shortcut {
        sequence: "Esc"
        enabled: root.opened && !deleteDialog.opened
        onActivated: root.close()
    }

    contentItem: Rectangle {
        color: Md3.surfaceContainerHigh
        radius: Md3.shapeExtraLarge
        clip: true

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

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
                        name: "palette"
                        size: 22
                        color: Md3.onPrimaryContainer
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Choose an icon")
                        color: Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.titleLarge
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("%n icon(s) available", "", root.iconModel ? root.iconModel.count : 0)
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodySmall
                    }
                }

                Md3IconButton {
                    icon: "close"
                    tooltip: qsTr("Close")
                    accessibleName: tooltip
                    onClicked: root.close()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: Md3.outlineVariant
            }

            // ---- Search and categories -------------------------------------
            ColumnLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.rightMargin: 20
                Layout.topMargin: 12
                Layout.bottomMargin: 10
                spacing: 10

                SearchField {
                    id: searchField
                    Layout.fillWidth: true
                    containerColor: Md3.surfaceContainer
                    placeholder: qsTr("Search icons")
                    onTextChanged: if (root.iconModel) root.iconModel.search = text
                    onAccepted: {
                        if (grid.count === 1) {
                            root.selectedIconKey = root.iconModel.keyAt(0);
                            root.acceptSelection();
                        }
                    }
                }

                Flow {
                    Layout.fillWidth: true
                    Layout.preferredHeight: implicitHeight
                    spacing: 8

                    Repeater {
                        model: root.categories

                        Md3Chip {
                            required property var modelData
                            text: modelData.label
                            selected: root.iconModel && root.iconModel.category === modelData.id
                            onClicked: if (root.iconModel) root.iconModel.category = modelData.id
                        }
                    }
                }
            }

            // ---- Icon grid --------------------------------------------------
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.leftMargin: 20
                Layout.rightMargin: 20
                Layout.bottomMargin: 10
                radius: Md3.shapeLarge
                color: Md3.surfaceContainer
                border.width: 1
                border.color: Md3.outlineVariant
                clip: true

                GridView {
                    id: grid
                    anchors.fill: parent
                    anchors.margins: 8
                    clip: true
                    cellWidth: root.compact ? 92 : 104
                    cellHeight: 100
                    model: root.iconModel
                    boundsBehavior: Flickable.StopAtBounds
                    activeFocusOnTab: true
                    currentIndex: -1
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                    onCountChanged: {
                        if (count > 0 && (currentIndex < 0 || currentIndex >= count))
                            currentIndex = 0;
                        else if (count === 0)
                            currentIndex = -1;
                    }
                    onActiveFocusChanged: if (activeFocus && currentIndex < 0 && count > 0) currentIndex = 0
                    onCurrentIndexChanged: {
                        if (activeFocus && currentIndex >= 0 && currentIndex < count)
                            root.selectedIconKey = root.iconModel.keyAt(currentIndex);
                    }
                    Keys.onReturnPressed: root.acceptSelection()
                    Keys.onEnterPressed: root.acceptSelection()
                    Keys.onSpacePressed: {
                        if (currentIndex >= 0 && currentIndex < count)
                            root.selectedIconKey = root.iconModel.keyAt(currentIndex);
                    }

                    delegate: Item {
                        id: iconCell
                        required property string iconKey
                        required property string name
                        required property bool builtin
                        required property int index

                        readonly property bool selected: root.selectedIconKey === iconKey

                        width: grid.cellWidth
                        height: grid.cellHeight

                        readonly property bool focused: grid.activeFocus && grid.currentIndex === index

                        Accessible.role: Accessible.ListItem
                        Accessible.name: name
                        Accessible.selected: selected

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 5
                            radius: Md3.shapeMedium
                            color: iconCell.selected ? Md3.secondaryContainer
                                   : (iconHover.containsMouse ? Md3.surfaceContainerHigh : "transparent")
                            border.width: iconCell.selected || iconCell.focused ? 2 : 1
                            border.color: iconCell.focused ? Md3.primary
                                         : (iconCell.selected ? Md3.primary : "transparent")
                            Behavior on color { ColorAnimation { duration: 120 } }
                        }

                        Image {
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.top: parent.top
                            anchors.topMargin: 12
                            width: 48
                            height: 48
                            sourceSize: Qt.size(96, 96)
                            fillMode: Image.PreserveAspectFit
                            source: "image://spikyicon/key/" + encodeURIComponent(iconCell.iconKey)
                                    + "?r=" + root.iconRevision
                        }

                        Text {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: 8
                            anchors.leftMargin: 4
                            anchors.rightMargin: 4
                            horizontalAlignment: Text.AlignHCenter
                            text: iconCell.name
                            color: iconCell.selected ? Md3.onSecondaryContainer : Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.labelSmall
                            font.weight: iconCell.selected ? Font.DemiBold : Font.Normal
                            elide: Text.ElideMiddle
                        }

                        MouseArea {
                            id: iconHover
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                grid.forceActiveFocus();
                                grid.currentIndex = iconCell.index;
                                root.selectedIconKey = iconCell.iconKey;
                            }
                            onDoubleClicked: {
                                grid.forceActiveFocus();
                                grid.currentIndex = iconCell.index;
                                root.selectedIconKey = iconCell.iconKey;
                                root.acceptSelection();
                            }
                        }
                    }
                }

                EmptyState {
                    anchors.centerIn: parent
                    width: Math.min(parent.width - 32, 320)
                    visible: root.iconModel && root.iconModel.count === 0
                    compact: true
                    icon: "search_off"
                    title: qsTr("No icons found")
                    description: qsTr("Try a different search or add a custom icon file.")
                    actionText: qsTr("Add icon")
                    actionIcon: "add"
                    onActionClicked: if (root.iconModel) root.iconModel.addFromFiles()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: Md3.outlineVariant
            }

            // ---- Footer ----------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 10
                Layout.bottomMargin: 12
                spacing: 6

                Md3Button {
                    text: qsTr("Open folder")
                    icon: "folder_open"
                    variant: "text"
                    onClicked: if (root.iconModel) root.iconModel.openFolder()
                }

                Md3Button {
                    text: qsTr("Add icon")
                    icon: "add"
                    variant: "text"
                    onClicked: if (root.iconModel) root.iconModel.addFromFiles()
                }

                Md3IconButton {
                    icon: "delete"
                    tooltip: qsTr("Remove selected icon")
                    accessibleName: tooltip
                    enabled: root.selectedIconKey.length > 0 && !root.selectedIsBuiltin
                    onClicked: {
                        root.pendingDeleteKey = root.selectedIconKey;
                        deleteDialog.open();
                    }
                }

                Item { Layout.fillWidth: true }

                Md3Button {
                    text: qsTr("Cancel")
                    variant: "text"
                    onClicked: root.close()
                }

                Md3Button {
                    text: qsTr("Select")
                    icon: "check"
                    enabled: root.selectedIconKey.length > 0
                    onClicked: root.acceptSelection()
                }
            }
        }

        Md3Dialog {
            id: deleteDialog
            title: qsTr("Remove icon?")
            description: qsTr("This custom icon will be permanently deleted from disk.")
            confirmText: qsTr("Remove")
            destructive: true
            onConfirmed: {
                if (root.iconModel && root.pendingDeleteKey.length > 0)
                    root.iconModel.removeIcon(root.pendingDeleteKey);
                if (root.selectedIconKey === root.pendingDeleteKey)
                    root.selectedIconKey = "";
                root.pendingDeleteKey = "";
            }
            onClosed: root.pendingDeleteKey = ""
        }
    }
}
