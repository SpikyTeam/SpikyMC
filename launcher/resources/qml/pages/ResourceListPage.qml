import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Generic page for a ResourceFolderModel: mods, resource packs, shader packs
    and data packs all share the same list, filtering and enable/disable logic.
*/
Item {
    id: page

    property string pageTitle: ""
    property string pageIcon: "inventory_2"
    property string kind: ""
    property string emptyTitle: ""
    property string emptyDescription: ""
    property var model: null

    readonly property int itemCount: model ? model.count : 0
    readonly property bool dialogOpen: resourceMenu.opened || deleteDialog.opened
    property bool selecting: false
    property var selectedFiles: []

    function clearSelection() {
        selecting = false;
        selectedFiles = [];
    }

    function toggleSelection(fileName) {
        if (selectedFiles.includes(fileName))
            selectedFiles = selectedFiles.filter(file => file !== fileName);
        else
            selectedFiles = selectedFiles.concat([fileName]);
    }

    onItemCountChanged: clearSelection()

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ---- Header ---------------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 16
            Layout.topMargin: 12
            spacing: 12

            Rectangle {
                width: 44
                height: 44
                radius: 22
                color: Md3.secondaryContainer

                Md3Icon {
                    anchors.centerIn: parent
                    name: page.pageIcon
                    size: 22
                    color: Md3.onSecondaryContainer
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                Text {
                    Layout.fillWidth: true
                    text: page.pageTitle
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.titleLarge
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }

                Text {
                    Layout.fillWidth: true
                    text: page.itemCount === 1 ? qsTr("1 item") : qsTr("%1 items").arg(page.itemCount)
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                }
            }

            Md3Button {
                text: qsTr("Browse")
                icon: "cloud"
                variant: "filled"
                enabled: page.model !== null
                onClicked: instanceWindow.openResourceBrowser(page.kind)
            }

            Md3IconButton {
                icon: "add"
                tooltip: qsTr("Add from file")
                accessibleName: tooltip
                variant: "outlined"
                enabled: page.model !== null
                onClicked: instanceWindow.installResource(page.kind)
            }

            Md3IconButton {
                icon: "folder_open"
                tooltip: qsTr("Open folder")
                accessibleName: tooltip
                variant: "outlined"
                enabled: page.model !== null
                onClicked: {
                    if (page.model)
                        page.model.openFolder();
                }
            }

            Md3IconButton {
                icon: "refresh"
                tooltip: qsTr("Refresh")
                accessibleName: tooltip
                variant: "outlined"
                enabled: page.model !== null
                onClicked: {
                    if (page.model)
                        page.model.refresh();
                }
            }
        }

        // ---- Filter ---------------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 20
            Layout.topMargin: 8
            spacing: 12

            Md3TextField {
                id: filterField
                Layout.preferredWidth: 320
                Layout.minimumWidth: 160
                label: qsTr("Search %1").arg(page.pageTitle.toLowerCase())
                containerColor: Md3.surface
                leadingIcon: "search"
                showClearButton: true
                onEdited: {
                    page.clearSelection();
                    if (page.model)
                        page.model.setFilter(text);
                }
            }

            Item { Layout.fillWidth: true }

            Md3Chip {
                visible: page.kind === "mods" && page.itemCount > 0
                text: page.selecting ? qsTr("Done") : qsTr("Select")
                selected: page.selecting
                onClicked: {
                    if (page.selecting)
                        page.clearSelection();
                    else
                        page.selecting = true;
                }
            }
            Md3Button {
                visible: page.kind === "mods"
                enabled: page.itemCount > 0 && page.model !== null && !page.model.busy
                         && (!page.selecting || page.selectedFiles.length > 0)
                icon: "download"
                text: page.selecting ? qsTr("Export (%1)").arg(page.selectedFiles.length)
                                     : filterField.text.trim() ? qsTr("Export matches") : qsTr("Export mod list")
                variant: "tonal"
                onClicked: instanceWindow.exportModList(page.selectedFiles)
            }

            Text {
                visible: page.model ? page.model.busy : false
                text: qsTr("Scanning…")
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.labelSmall
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 8

            ListView {
                id: list
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                anchors.bottomMargin: 16
                clip: true
                spacing: 8
                model: page.model
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                delegate: Rectangle {
                    id: row

                    required property int index
                    required property string name
                    required property string version
                    required property bool active
                    required property string provider
                    required property string size
                    required property string fileName
                    required property string issues
                    required property bool locked
                    readonly property bool chosen: page.selecting && page.selectedFiles.includes(fileName)

                    width: list.width
                    height: 72
                    radius: Md3.shapeMedium
                    color: rowMouse.containsMouse ? Md3.surfaceContainerHigh : Md3.surfaceContainerLow
                    border.width: activeFocus ? 2 : 1
                    border.color: activeFocus || chosen ? Md3.primary : Md3.outlineVariant
                    activeFocusOnTab: true
                    Behavior on color { ColorAnimation { duration: 120 } }

                    function activateRow() {
                        if (!page.model)
                            return;
                        if (page.selecting)
                            page.toggleSelection(fileName);
                        else
                            page.model.setEnabled(row.index, !row.active);
                    }

                    Keys.onReturnPressed: activateRow()
                    Keys.onEnterPressed: activateRow()
                    Keys.onSpacePressed: activateRow()
                    Keys.onMenuPressed: resourceMenu.openAnchored(menuButton)

                    Accessible.role: Accessible.ListItem
                    Accessible.name: row.name
                    Accessible.description: row.active ? qsTr("Enabled") : qsTr("Disabled")
                    Accessible.focusable: true
                    Accessible.onPressAction: activateRow()

                    Rectangle {
                        anchors.left: parent.left
                        anchors.leftMargin: 14
                        anchors.verticalCenter: parent.verticalCenter
                        width: 40
                        height: 40
                        radius: 20
                        color: row.active ? Md3.primaryContainer : Md3.surfaceContainerHighest

                        Md3Icon {
                            anchors.centerIn: parent
                            name: row.chosen ? "check" : page.pageIcon
                            size: 20
                            color: row.active ? Md3.onPrimaryContainer : Md3.onSurfaceVariant
                        }
                    }

                    ColumnLayout {
                        anchors.left: parent.left
                        anchors.leftMargin: 68
                        anchors.right: toggle.left
                        anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 2

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Text {
                                Layout.fillWidth: true
                                text: row.name
                                color: row.active ? Md3.onSurface : Md3.onSurfaceVariant
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.bodyLarge
                                font.weight: Font.Medium
                                elide: Text.ElideRight
                            }

                            Rectangle {
                                visible: row.issues.length > 0
                                implicitWidth: issuesText.implicitWidth + 14
                                implicitHeight: 20
                                radius: 6
                                color: Md3.errorContainer

                                Text {
                                    id: issuesText
                                    anchors.centerIn: parent
                                    text: qsTr("Issue")
                                    color: Md3.onErrorContainer
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.labelSmall
                                    font.weight: Font.Medium
                                }
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            text: {
                                const parts = [];
                                if (row.version.length > 0)
                                    parts.push(row.version);
                                if (row.provider.length > 0)
                                    parts.push(row.provider);
                                if (row.size.length > 0)
                                    parts.push(row.size);
                                if (parts.length === 0)
                                    parts.push(row.fileName);
                                return parts.join(" · ");
                            }
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            elide: Text.ElideRight
                        }
                    }

                    Md3IconButton {
                        id: toggle
                        anchors.right: menuButton.left
                        anchors.rightMargin: 4
                        anchors.verticalCenter: parent.verticalCenter
                        icon: page.selecting ? (row.chosen ? "check_circle" : "add")
                                             : row.active ? "check_circle" : "block"
                        tooltip: page.selecting ? (row.chosen ? qsTr("Deselect") : qsTr("Select"))
                                                : row.active ? qsTr("Disable") : qsTr("Enable")
                        accessibleName: tooltip
                        onClicked: page.selecting ? page.toggleSelection(row.fileName) : page.model.setEnabled(row.index, !row.active)
                    }

                    Md3IconButton {
                        id: menuButton
                        anchors.right: parent.right
                        anchors.rightMargin: 6
                        anchors.verticalCenter: parent.verticalCenter
                        icon: "more_vert"
                        tooltip: qsTr("Actions")
                        accessibleName: tooltip
                        onClicked: {
                            resourceMenu.row = row.index;
                            resourceMenu.resourceName = row.name;
                            resourceMenu.fileName = row.fileName;
                            resourceMenu.openAnchored(menuButton);
                        }
                    }

                    MouseArea {
                        id: rowMouse
                        anchors.fill: parent
                        anchors.rightMargin: 96
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onPressed: (mouse) => {
                            if (mouse.button === Qt.LeftButton)
                                row.forceActiveFocus();
                        }
                        onClicked: toggle.clicked()
                    }
                }
            }

            EmptyState {
                anchors.centerIn: parent
                width: Math.min(parent.width - 48, 440)
                visible: page.itemCount === 0
                icon: page.pageIcon
                title: filterField.text.length > 0 ? qsTr("Nothing matches your search") : page.emptyTitle
                description: filterField.text.length > 0
                             ? qsTr("Try a different search term, or clear the field.")
                             : page.emptyDescription
                actionText: filterField.text.length > 0 ? qsTr("Clear search") : qsTr("Add from disk")
                actionIcon: filterField.text.length > 0 ? "close" : "add"
                onActionClicked: {
                    if (filterField.text.length > 0) {
                        filterField.text = "";
                        if (page.model)
                            page.model.setFilter("");
                    } else if (page.model) {
                        instanceWindow.installResource(page.kind);
                    }
                }
            }
        }
    }

    // ---- Row actions -------------------------------------------------------
    Md3Menu {
        id: resourceMenu
        property int row: -1
        property string resourceName: ""
        property string fileName: ""

        items: [
            { text: qsTr("Show in folder"), icon: "folder_open" },
            { text: qsTr("Copy file name"), icon: "content_copy" },
            { separator: true },
            { text: qsTr("Delete"), icon: "delete", destructive: true }
        ]

        onTriggered: (index) => {
            if (index === 0) {
                if (page.model)
                    page.model.reveal(resourceMenu.row);
            } else if (index === 1)
                instanceWindow.copyText(resourceMenu.fileName);
            else if (index === 3) {
                deleteDialog.pendingRow = resourceMenu.row;
                deleteDialog.pendingName = resourceMenu.resourceName;
                deleteDialog.pendingFile = resourceMenu.fileName;
                deleteDialog.open();
            }
        }
    }

    Md3Dialog {
        id: deleteDialog
        property int pendingRow: -1
        property string pendingName: ""
        property string pendingFile: ""

        title: qsTr("Delete “%1”?").arg(pendingName)
        description: qsTr("The file will be permanently removed from this instance's folder. This cannot be undone.")
        confirmText: qsTr("Delete")
        destructive: true
        onConfirmed: {
            if (page.model && pendingRow >= 0)
                page.model.remove(pendingRow, pendingFile);
            pendingRow = -1;
        }
    }
}
