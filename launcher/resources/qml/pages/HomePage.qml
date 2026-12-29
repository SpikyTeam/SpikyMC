import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    The instance library: greeting, launch state, search and group filters, the
    instance list and a detail panel for the selected instance.
*/
Item {
    id: page
    objectName: "homePage"

    property bool compact: width < 980
    property string viewMode: "list"

    readonly property bool dialogOpen: compactDetails.opened || contextMenu.opened
                                       || (renameLoader.item !== null && renameLoader.item.opened)
                                       || (deleteLoader.item !== null && deleteLoader.item.opened)
                                       || (iconPickerLoader.item !== null && iconPickerLoader.item.opened)
                                       || (copyLoader.item !== null && copyLoader.item.opened)
                                       || (exportLoader.item !== null && exportLoader.item.opened)

    property bool pendingRenameOpen: false
    property bool pendingDeleteOpen: false
    property bool pendingIconPickerOpen: false
    property bool pendingCopyOpen: false
    property bool pendingExportOpen: false
    property string pendingInstanceId: ""
    property string pendingInstanceName: ""
    property string pendingIconKey: "default"

    readonly property var selectedInfo: {
        launcher.instanceRevision;
        return launcher.instanceInfo(launcher.selectedInstanceId);
    }

    Component.onCompleted: {
        const current = launcher.instanceInfo(launcher.selectedInstanceId);
        if ((launcher.selectedInstanceId.length === 0 || !current.id) && launcher.instances.count > 0)
            launcher.selectedInstanceId = launcher.instances.idAt(0);
    }

    function prepareContextMenu(instanceId) {
        const info = launcher.instanceInfo(instanceId) || {};
        contextMenu.instanceId = instanceId;
        contextMenu.name = info.name || "";
        contextMenu.running = info.running === true;
        contextMenu.canLaunch = info.canLaunch !== false;
        contextMenu.broken = info.broken === true;
    }

    function showRenameDialog(instanceId, instanceName) {
        if (renameLoader.item) {
            renameLoader.item.instanceId = instanceId;
            renameLoader.item.originalName = instanceName;
            renameLoader.item.initialText = instanceName;
            renameLoader.item.open();
            return;
        }
        pendingInstanceId = instanceId || "";
        pendingInstanceName = instanceName || "";
        pendingRenameOpen = true;
        renameLoader.active = true;
    }

    function showDeleteDialog(instanceId, instanceName) {
        if (deleteLoader.item) {
            deleteLoader.item.instanceId = instanceId;
            deleteLoader.item.instanceName = instanceName;
            deleteLoader.item.open();
            return;
        }
        pendingInstanceId = instanceId || "";
        pendingInstanceName = instanceName || "";
        pendingDeleteOpen = true;
        deleteLoader.active = true;
    }

    function showIconPickerDialog(instanceId, iconKey) {
        if (iconPickerLoader.item) {
            iconPickerLoader.item.openFor(instanceId, iconKey);
            return;
        }
        pendingInstanceId = instanceId || "";
        pendingIconKey = iconKey && iconKey.length > 0 ? iconKey : "default";
        pendingIconPickerOpen = true;
        iconPickerLoader.active = true;
    }

    function showCopyInstanceDialog(instanceId) {
        if (copyLoader.item) {
            copyLoader.item.openFor(instanceId);
            return;
        }
        pendingInstanceId = instanceId || "";
        pendingCopyOpen = true;
        copyLoader.active = true;
    }

    function showExportInstanceDialog(instanceId) {
        if (exportLoader.item) {
            exportLoader.item.openFor(instanceId);
            return;
        }
        pendingInstanceId = instanceId || "";
        pendingExportOpen = true;
        exportLoader.active = true;
    }

    function openContextMenu(source, instanceId) {
        prepareContextMenu(instanceId);
        contextMenu.openAnchored(source);
    }

    function openContextMenuAt(instanceId, x, y) {
        prepareContextMenu(instanceId);
        contextMenu.openAt(x, y);
    }

    function launchInstance(instanceId) {
        const info = launcher.instanceInfo(instanceId) || {};
        if (info.running === true) {
            launcher.stop(instanceId);
        } else if (info.canLaunch !== false && info.broken !== true) {
            launcher.launch(instanceId);
        } else {
            launcher.editInstance(instanceId);
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: page.compact ? 16 : 24
        spacing: 16

        // ---- Greeting / header -------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    text: qsTr("Your library")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.headlineMedium
                    font.weight: Font.DemiBold
                }

                Text {
                    text: launcher.hasAccounts
                          ? qsTr("Signed in as %1").arg(launcher.defaultAccountName)
                          : qsTr("No account selected")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyMedium
                }
            }

            Md3IconButton {
                icon: "refresh"
                tooltip: qsTr("Rescan instances")
                accessibleName: qsTr("Rescan instances")
                onClicked: launcher.refreshInstances()
            }

            Md3IconButton {
                icon: "settings"
                tooltip: qsTr("Settings")
                accessibleName: qsTr("Open settings")
                onClicked: launcher.openGlobalSettings()
            }

            Md3Button {
                text: qsTr("New instance")
                icon: "add"
                onClicked: launcher.createInstance()
            }
        }

        LaunchBanner {
            Layout.fillWidth: true
        }

        // ---- Main split ---------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 20

            // Left: filters + list
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    SearchField {
                        id: search
                        Layout.preferredWidth: Math.min(340, page.width * 0.45)
                        placeholder: qsTr("Search instances, versions, loaders")
                        shortcutHint: "Ctrl+F"
                        onTextChanged: launcher.instances.searchQuery = text
                        onAccepted: {
                            if (launcher.instances.count > 0)
                                launcher.selectedInstanceId = launcher.instances.idAt(0);
                        }
                    }

                    Item { Layout.fillWidth: true }

                    Md3IconButton {
                        icon: page.viewMode === "list" ? "grid_view" : "view_list"
                        tooltip: page.viewMode === "list" ? qsTr("Grid view") : qsTr("List view")
                        accessibleName: tooltip
                        onClicked: page.viewMode = page.viewMode === "list" ? "grid" : "list"
                    }
                }

                // Group chips
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    visible: launcher.instances.count > 0

                    Flickable {
                        Layout.fillWidth: true
                        height: 36
                        contentWidth: chips.implicitWidth
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        flickableDirection: Flickable.HorizontalFlick
                        ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }

                        Row {
                            id: chips
                            spacing: 8

                            Md3Chip {
                                text: qsTr("All")
                                selected: launcher.instances.groupFilter.length === 0
                                onClicked: launcher.instances.groupFilter = ""
                            }

                            Repeater {
                                model: launcher.groups
                                delegate: Md3Chip {
                                    required property string modelData
                                    text: modelData
                                    selected: launcher.instances.groupFilter === modelData
                                    onClicked: launcher.instances.groupFilter =
                                               (launcher.instances.groupFilter === modelData ? "" : modelData)
                                }
                            }
                        }
                    }

                    Text {
                        text: qsTr("%n instance(s)", "", launcher.instances.count)
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.labelMedium
                    }
                }

                // List / grid
                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    ListView {
                        id: list
                        anchors.fill: parent
                        visible: page.viewMode === "list"
                        clip: true
                        spacing: 8
                        model: launcher.instances
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        delegate: InstanceRow {
                            width: list.width
                            instanceId: model.instanceId
                            name: model.name
                            group: model.group
                            minecraftVersion: model.minecraftVersion
                            loader: model.loader
                            iconKey: model.iconKey
                            running: model.running
                            canLaunch: model.canLaunch
                            broken: model.broken
                            description: model.description
                            lastPlayed: model.lastPlayed
                            playtime: model.playtime
                            busy: launcher.operationBusy
                            selected: launcher.selectedInstanceId === instanceId

                            onActivated: {
                                launcher.selectedInstanceId = instanceId;
                                if (page.compact)
                                    compactDetails.open();
                            }
                            onDoubleActivated: {
                                launcher.selectedInstanceId = instanceId;
                                if (launcher.editOnDoubleClick)
                                    launcher.editInstance(instanceId);
                                else
                                    page.launchInstance(instanceId);
                            }
                            onPlayClicked: page.launchInstance(instanceId)
                            onStopClicked: launcher.stop(instanceId)
                            onMenuClicked: page.openContextMenu(this, instanceId)
                        }

                        add: Transition {
                            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 180 }
                            NumberAnimation { property: "y"; from: 12; duration: 220; easing.type: Easing.OutCubic }
                        }
                        displaced: Transition {
                            NumberAnimation { properties: "y"; duration: 180; easing.type: Easing.OutCubic }
                        }
                    }

                    GridView {
                        id: grid
                        anchors.fill: parent
                        visible: page.viewMode === "grid"
                        clip: true
                        cellWidth: Math.max(260, (width - 24) / Math.max(1, Math.floor(width / 300)))
                        cellHeight: 212
                        model: launcher.instances
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        delegate: Item {
                            id: gridCell
                            readonly property string instanceId: model.instanceId
                            readonly property string name: model.name
                            readonly property string minecraftVersion: model.minecraftVersion
                            readonly property string loader: model.loader
                            readonly property string iconKey: model.iconKey
                            readonly property bool running: model.running
                            readonly property bool canLaunch: model.canLaunch !== false
                            readonly property bool broken: model.broken
                            readonly property bool launching: launcher.launchBusy
                                                               && launcher.launchInstanceId === gridCell.instanceId
                            readonly property string description: model.description
                            readonly property real lastPlayed: model.lastPlayed
                            readonly property real playtime: model.playtime

                            width: grid.cellWidth
                            height: grid.cellHeight
                            activeFocusOnTab: true

                            Keys.onReturnPressed: {
                                launcher.selectedInstanceId = gridCell.instanceId;
                                if (page.compact)
                                    compactDetails.open();
                            }
                            Keys.onEnterPressed: {
                                launcher.selectedInstanceId = gridCell.instanceId;
                                if (page.compact)
                                    compactDetails.open();
                            }
                            Keys.onSpacePressed: {
                                launcher.selectedInstanceId = gridCell.instanceId;
                                if (page.compact)
                                    compactDetails.open();
                            }
                            Accessible.role: Accessible.ListItem
                            Accessible.name: gridCell.name
                            Accessible.focusable: true
                            Accessible.onPressAction: {
                                launcher.selectedInstanceId = gridCell.instanceId;
                                if (page.compact)
                                    compactDetails.open();
                            }

                            Rectangle {
                                anchors.fill: parent
                                anchors.margins: 6
                                radius: Md3.shapeLarge
                                color: launcher.selectedInstanceId === gridCell.instanceId
                                       ? Md3.secondaryContainer
                                       : (gridHover.hovered ? Md3.surfaceContainerHigh : Md3.surfaceContainerLow)
                                border.width: gridCell.activeFocus ? 2 : 1
                                border.color: gridCell.activeFocus
                                              ? Md3.primary
                                              : (launcher.selectedInstanceId === gridCell.instanceId
                                                 ? "transparent" : Md3.outlineVariant)
                                Behavior on color { ColorAnimation { duration: 140 } }

                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 14
                                    spacing: 8

                                    Rectangle {
                                        Layout.alignment: Qt.AlignHCenter
                                        width: 64
                                        height: 64
                                        radius: Md3.shapeMedium
                                        color: Md3.surfaceContainerHighest
                                        clip: true

                                        Image {
                                            id: gridIcon
                                            anchors.fill: parent
                                            source: "image://spikyicon/" + encodeURIComponent(gridCell.instanceId)
                                                    + "?k=" + encodeURIComponent(gridCell.iconKey)
                                                    + "&r=" + launcher.iconRevision
                                            sourceSize: Qt.size(128, 128)
                                            fillMode: Image.PreserveAspectFit
                                            smooth: true
                                            mipmap: true
                                            visible: status === Image.Ready
                                        }

                                        Md3Icon {
                                            visible: !gridIcon.visible
                                            anchors.centerIn: parent
                                            name: "sports_esports"
                                            size: 32
                                            color: Md3.onSurfaceVariant
                                        }
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        horizontalAlignment: Text.AlignHCenter
                                        text: gridCell.name
                                        color: Md3.onSurface
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.titleSmall
                                        font.weight: Font.DemiBold
                                        elide: Text.ElideRight
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        horizontalAlignment: Text.AlignHCenter
                                        text: gridCell.loader.length > 0
                                              ? gridCell.loader + " · " + gridCell.minecraftVersion
                                              : gridCell.minecraftVersion
                                        color: Md3.onSurfaceVariant
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.labelSmall
                                        elide: Text.ElideRight
                                    }

                                    Item { Layout.fillHeight: true }

                                    RowLayout {
                                        Layout.alignment: Qt.AlignHCenter
                                        spacing: 4

                                        Md3Button {
                                            implicitWidth: 40
                                            implicitHeight: 36
                                            text: ""
                                            variant: gridCell.running ? "tonal" : "filled"
                                            icon: gridCell.running ? "stop"
                                                                   : (gridCell.launching ? "rocket_launch"
                                                                                         : (gridCell.canLaunch && !gridCell.broken
                                                                                            ? "play_arrow" : "build"))
                                            enabled: gridCell.running
                                                     || (!gridCell.launching
                                                         && (!launcher.launchBusy || !gridCell.canLaunch || gridCell.broken))
                                            accessibleName: gridCell.running
                                                            ? qsTr("Stop %1").arg(gridCell.name)
                                                            : (gridCell.launching
                                                               ? qsTr("Launching %1").arg(gridCell.name)
                                                               : (gridCell.canLaunch && !gridCell.broken
                                                                  ? qsTr("Play %1").arg(gridCell.name)
                                                                  : qsTr("Edit %1").arg(gridCell.name)))
                                            onClicked: page.launchInstance(gridCell.instanceId)
                                        }

                                        Md3IconButton {
                                            icon: "more_vert"
                                            implicitWidth: 36
                                            implicitHeight: 36
                                            tooltip: qsTr("More options for %1").arg(gridCell.name)
                                            onClicked: {
                                                launcher.selectedInstanceId = gridCell.instanceId;
                                                page.openContextMenu(gridCell, gridCell.instanceId);
                                            }
                                        }
                                    }
                                }

                                HoverHandler { id: gridHover }

                                MouseArea {
                                    anchors.fill: parent
                                    anchors.bottomMargin: 44
                                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                                    onPressed: (mouse) => {
                                        if (mouse.button === Qt.LeftButton)
                                            gridCell.forceActiveFocus();
                                    }
                                    onClicked: (mouse) => {
                                        launcher.selectedInstanceId = gridCell.instanceId;
                                        if (mouse.button === Qt.RightButton) {
                                            page.openContextMenu(gridCell, gridCell.instanceId);
                                        } else if (page.compact) {
                                            compactDetails.open();
                                        }
                                    }
                                    onDoubleClicked: (mouse) => {
                                        if (mouse.button !== Qt.LeftButton)
                                            return;
                                        launcher.selectedInstanceId = gridCell.instanceId;
                                        if (launcher.editOnDoubleClick)
                                            launcher.editInstance(gridCell.instanceId);
                                        else
                                            page.launchInstance(gridCell.instanceId);
                                    }
                                }
                            }
                        }
                    }

                    EmptyState {
                        anchors.centerIn: parent
                        visible: launcher.instances.count === 0
                        icon: launcher.instances.searchQuery.length > 0 ? "search_off" : "inventory_2"
                        title: launcher.instances.searchQuery.length > 0
                               ? qsTr("No instances match your search")
                               : qsTr("No instances yet")
                        description: launcher.instances.searchQuery.length > 0
                                     ? qsTr("Try a different name, version or loader, or clear the search.")
                                     : qsTr("Create a new instance or import a modpack to get started.")
                        actionText: launcher.instances.searchQuery.length > 0 ? qsTr("Clear search") : qsTr("New instance")
                        actionIcon: launcher.instances.searchQuery.length > 0 ? "close" : "add"
                        onActionClicked: {
                            if (launcher.instances.searchQuery.length > 0) {
                                search.text = "";
                                launcher.instances.searchQuery = "";
                            } else {
                                launcher.createInstance();
                            }
                        }
                    }
                }
            }

            // Right: details
            Rectangle {
                visible: !page.compact && launcher.selectedInstanceId.length > 0
                Layout.preferredWidth: 320
                Layout.fillHeight: true
                radius: Md3.shapeLarge
                color: Md3.surfaceContainerLow
                border.width: 1
                border.color: Md3.outlineVariant

                Loader {
                    id: wideDetailsLoader
                    anchors.fill: parent
                    anchors.margins: 20
                    active: !page.compact && launcher.selectedInstanceId.length > 0
                    sourceComponent: wideDetailComponent

                    Component {
                        id: wideDetailComponent
                        DetailPanel {
                            info: page.selectedInfo
                            onMenuRequested: (source) => {
                                page.openContextMenu(source, launcher.selectedInstanceId);
                            }
                        }
                    }
                }
            }
        }
    }

    // ---- Compact detail sheet --------------------------------------------
    Popup {
        id: compactDetails
        objectName: "compactDetails"

        parent: Overlay.overlay
        width: parent ? parent.width : 400
        height: Math.min(parent ? parent.height * 0.74 : 520, 560)
        x: 0
        property real slideOffset: 0
        y: parent ? parent.height - height + slideOffset : 0
        padding: 0
        modal: true
        dim: true
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        Overlay.modal: Rectangle { color: Qt.rgba(0, 0, 0, 0.4) }

        function showFor(id) {
            launcher.selectedInstanceId = id;
            open();
        }

        background: Rectangle {
            color: Md3.surfaceContainerLow
            radius: Md3.shapeExtraLarge

            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.topMargin: 8
                width: 32
                height: 4
                radius: 2
                color: Md3.outlineVariant
            }
        }

        contentItem: Item {
            Loader {
                id: compactDetailsLoader
                anchors.fill: parent
                anchors.margins: 20
                anchors.topMargin: 24
                anchors.rightMargin: 64
                active: compactDetails.opened
                sourceComponent: compactDetailsComponent

                Component {
                    id: compactDetailsComponent
                    DetailPanel {
                        info: page.selectedInfo
                        onMenuRequested: (source) => {
                            compactDetails.close();
                            page.openContextMenuAt(launcher.selectedInstanceId,
                                                   Math.max(24, page.width - contextMenu.width - 24), 64);
                        }
                    }
                }
            }

            Md3IconButton {
                anchors.top: parent.top
                anchors.right: parent.right
                anchors.topMargin: 12
                anchors.rightMargin: 12
                icon: "close"
                tooltip: qsTr("Close")
                accessibleName: qsTr("Close details")
                onClicked: compactDetails.close()
            }
        }

        enter: Transition {
            NumberAnimation { property: "slideOffset"; from: compactDetails.height; to: 0; duration: 240; easing.type: Easing.OutCubic }
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 180 }
        }
        exit: Transition {
            NumberAnimation { property: "slideOffset"; from: 0; to: compactDetails.height; duration: 200; easing.type: Easing.InCubic }
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 160 }
        }
    }

    // ---- Context menu -----------------------------------------------------
    Md3Menu {
        id: contextMenu
        objectName: "contextMenu"

        property string instanceId: ""
        property string name: ""
        property bool running: false
        property bool canLaunch: true
        property bool broken: false

        items: [
            {
                text: contextMenu.running ? qsTr("Stop") : qsTr("Play"),
                icon: contextMenu.running ? "stop" : "play_arrow",
                enabled: contextMenu.running || (contextMenu.canLaunch && !contextMenu.broken)
            },
            { text: qsTr("Edit"), icon: "edit" },
            { text: qsTr("Console"), icon: "terminal" },
            { separator: true },
            { text: qsTr("Open folder"), icon: "folder_open" },
            { text: qsTr("Rename"), icon: "drive_file_rename_outline" },
            { text: qsTr("Change icon"), icon: "palette" },
            { text: qsTr("Copy"), icon: "content_copy" },
            { text: qsTr("Export"), icon: "deployed_code" },
            { text: qsTr("Create shortcut…"), icon: "open_in_new" },
            { separator: true },
            { text: qsTr("Delete"), icon: "delete", destructive: true }
        ]

        onTriggered: (index) => {
            switch (index) {
            case 0:
                if (contextMenu.running)
                    launcher.stop(contextMenu.instanceId);
                else if (contextMenu.canLaunch && !contextMenu.broken)
                    launcher.launch(contextMenu.instanceId);
                else
                    launcher.editInstance(contextMenu.instanceId);
                break;
            case 1: launcher.editInstance(contextMenu.instanceId); break;
            case 2: launcher.openInstanceConsole(contextMenu.instanceId); break;
            case 4: launcher.openInstanceFolder(contextMenu.instanceId); break;
            case 5:
                page.showRenameDialog(contextMenu.instanceId, contextMenu.name);
                break;
            case 6:
                page.showIconPickerDialog(contextMenu.instanceId,
                                          launcher.instanceInfo(contextMenu.instanceId).iconKey || "default");
                break;
            case 7:
                page.showCopyInstanceDialog(contextMenu.instanceId);
                break;
            case 8:
                page.showExportInstanceDialog(contextMenu.instanceId);
                break;
            case 9: launcher.createShortcut(contextMenu.instanceId); break;
            case 11:
                page.showDeleteDialog(contextMenu.instanceId, contextMenu.name);
                break;
            }
        }
    }

    // ---- Rename dialog ----------------------------------------------------
    Loader {
        id: renameLoader
        active: false
        sourceComponent: renameDialogComponent
        onLoaded: {
            if (page.pendingRenameOpen) {
                page.pendingRenameOpen = false;
                const dialog = renameLoader.item;
                dialog.instanceId = page.pendingInstanceId;
                dialog.originalName = page.pendingInstanceName;
                dialog.initialText = page.pendingInstanceName;
                dialog.open();
            }
        }
    }

    Component {
        id: renameDialogComponent

        Md3Dialog {
            id: renameDialog
            objectName: "renameDialog"

            property string instanceId: ""
            property string originalName: ""
            property alias initialText: renameField.text

            title: qsTr("Rename instance")
            description: qsTr("Choose a new name for this instance.")
            confirmText: qsTr("Rename")
            confirmEnabled: renameField.text.trim().length > 0 && renameField.text.trim() !== originalName

            onConfirmed: launcher.renameInstance(instanceId, renameField.text)

            Md3TextField {
                id: renameField
                Layout.fillWidth: true
                label: qsTr("Instance name")
                containerColor: Md3.surfaceContainerHigh
                maximumLength: 64
                onAccepted: if (renameDialog.confirmEnabled) renameDialog.confirm()
            }

            onOpened: renameField.forceInputFocus()
        }
    }

    // ---- Delete dialog ----------------------------------------------------
    Loader {
        id: deleteLoader
        active: false
        sourceComponent: deleteDialogComponent
        onLoaded: {
            if (page.pendingDeleteOpen) {
                page.pendingDeleteOpen = false;
                const dialog = deleteLoader.item;
                dialog.instanceId = page.pendingInstanceId;
                dialog.instanceName = page.pendingInstanceName;
                dialog.open();
            }
        }
    }

    Component {
        id: deleteDialogComponent

        Md3Dialog {
            id: deleteDialog
            objectName: "deleteDialog"

            property string instanceId: ""
            property string instanceName: ""

            title: qsTr("Delete \"%1\"?").arg(instanceName)
            description: qsTr("The instance will be moved to the recycle bin so you can undo this action. Its files stay on disk until the bin is emptied.")
            confirmText: qsTr("Delete")
            cancelText: qsTr("Keep")
            destructive: true
            focusConfirm: false

            onConfirmed: {
                launcher.deleteInstance(instanceId);
            }
        }
    }

    // ---- Instance dialogs --------------------------------------------------
    Loader {
        id: iconPickerLoader
        active: false
        source: "IconPickerDialog.qml"
        onLoaded: {
            item.iconAccepted.connect(function(key) {
                launcher.setInstanceIcon(iconPickerLoader.item.instanceId, key);
            });
            if (page.pendingIconPickerOpen) {
                page.pendingIconPickerOpen = false;
                item.openFor(page.pendingInstanceId, page.pendingIconKey);
            }
        }
    }

    Loader {
        id: copyLoader
        active: false
        source: "CopyInstanceDialog.qml"
        onLoaded: {
            if (page.pendingCopyOpen) {
                page.pendingCopyOpen = false;
                item.openFor(page.pendingInstanceId);
            }
        }
    }

    Loader {
        id: exportLoader
        active: false
        source: "ExportInstanceDialog.qml"
        onLoaded: {
            if (page.pendingExportOpen) {
                page.pendingExportOpen = false;
                item.openFor(page.pendingInstanceId);
            }
        }
    }

    Md3Snackbar {
        id: toast
        bottomOffset: page.compact ? 80 : 0
        onActionClicked: launcher.undoDelete()
    }

    Connections {
        target: launcher
        function onInstanceDeleted(name) {
            toast.showMessage(qsTr("Deleted \"%1\"").arg(name), qsTr("Undo"));
            if (launcher.selectedInstanceId.length === 0 && launcher.instances.count > 0)
                launcher.selectedInstanceId = launcher.instances.idAt(0);
        }
    }

    // The instance list can load after the window is shown (first run, rescans,
    // or a slow disk).  Keep a row selected so the detail panel never sits empty
    // while the library has content.
    Connections {
        target: launcher.instances
        function onCountChanged() {
            const current = launcher.instanceInfo(launcher.selectedInstanceId);
            if (!current.id && launcher.instances.count > 0)
                launcher.selectedInstanceId = launcher.instances.idAt(0);
        }
    }

    Shortcut {
        sequence: "Ctrl+F"
        enabled: !page.dialogOpen
        onActivated: search.forceInputFocus()
    }
    Shortcut {
        sequence: "Ctrl+N"
        enabled: !page.dialogOpen
        onActivated: launcher.createInstance()
    }
    Shortcut {
        sequence: "Ctrl+R"
        enabled: !page.dialogOpen
        onActivated: launcher.refreshInstances()
    }
    Shortcut {
        sequence: "Ctrl+Return"
        enabled: !page.dialogOpen
        onActivated: {
            const id = launcher.selectedInstanceId;
            if (id.length === 0)
                return;
            const status = launcher.instanceInfo(id);
            if (status.running)
                launcher.stop(id);
            else if (!launcher.launchBusy)
                page.launchInstance(id);
        }
    }
}
