import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Full-page Material 3 "Version & loader" screen for one instance.

    Components are shown in their load order.  Selecting a row exposes the
    contextual actions (change version, reorder, remove, customize, revert) in
    a detail panel.  Version and loader picking, conflict resolution and task
    progress are handled by InstanceVersionController.
*/
FocusScope {
    id: root
    objectName: "instanceVersionView"

    property bool compact: width < 960
    property string selectedUid: ""
    property string pendingUid: ""
    property string pendingName: ""
    property string emptyNameText: ""
    property string emptyUidText: ""
    property string pickerSelected: ""
    property bool pickerCommitted: false
    property string jsonEditorUid: ""
    property string jsonEditorName: ""
    property string jsonEditorError: ""

    readonly property var selectedInfo: {
        const rev = instanceVersion.components.revision;
        const count = instanceVersion.components.count;
        if (root.selectedUid.length === 0 || rev < 0 || count < 0)
            return ({});
        return instanceVersion.componentInfo(root.selectedUid);
    }
    readonly property bool hasSelection: root.selectedUid.length > 0
                                         && root.selectedInfo.uid !== undefined
    readonly property string suggestedUid: instanceVersion.suggestedUid(root.emptyNameText)
    readonly property string effectiveEmptyUid: {
        const raw = root.emptyUidText.trim();
        if (raw.length > 0)
            return raw;
        return root.suggestedUid;
    }
    readonly property bool emptyUidTaken: {
        const rev = instanceVersion.components.revision;
        const uid = root.effectiveEmptyUid;
        return rev >= 0 && uid.length > 0 && instanceVersion.componentExists(uid);
    }
    readonly property string pickerErrorText: instanceVersion.versionError.length > 0
            ? qsTr("List update failed:\n%1").arg(instanceVersion.versionError)
            : instanceVersion.versionsErrorText

    signal closeRequested()

    function componentIcon(uid) {
        if (uid === "net.minecraft")
            return "sports_esports";
        if (uid === "net.minecraftforge")
            return "build";
        if (uid === "net.neoforged")
            return "build";
        if (uid === "net.fabricmc.fabric-loader" || uid === "org.quiltmc.quilt-loader")
            return "deployed_code";
        if (uid === "net.fabricmc.intermediary" || uid === "org.quiltmc.hashed")
            return "link";
        if (uid.indexOf("java") >= 0 || uid.indexOf("jre") >= 0 || uid.indexOf("jvm") >= 0)
            return "memory";
        if (uid.indexOf("lwjgl") >= 0)
            return "memory";
        if (uid.indexOf("agent") >= 0)
            return "code";
        return "settings";
    }

    function typeLabel(type) {
        switch (type) {
        case "release": return qsTr("Release");
        case "snapshot": return qsTr("Snapshot");
        case "old_alpha": return qsTr("Alpha");
        case "old_beta": return qsTr("Beta");
        case "experiment": return qsTr("Experiment");
        default: return type.length > 0 ? type : qsTr("Unknown");
        }
    }

    function selectFirstComponent() {
        if (root.selectedUid.length > 0
                && instanceVersion.components.rowForUid(root.selectedUid) >= 0)
            return;
        if (instanceVersion.components.count > 0)
            root.selectedUid = instanceVersion.uidAt(0);
        else
            root.selectedUid = "";
    }

    function selectComponentAt(row) {
        if (row < 0 || row >= instanceVersion.components.count)
            return;
        root.selectedUid = instanceVersion.uidAt(row);
    }

    function moveSelection(delta) {
        if (instanceVersion.components.count === 0)
            return;
        let row = instanceVersion.components.rowForUid(root.selectedUid);
        if (row < 0)
            row = delta > 0 ? -1 : instanceVersion.components.count;
        const next = Math.max(0, Math.min(instanceVersion.components.count - 1, row + delta));
        root.selectComponentAt(next);
    }

    function openChangeVersion(uid) {
        if (instanceVersion.busy || uid.length === 0)
            return;
        versionSearch.text = "";
        root.pickerSelected = "";
        root.pickerCommitted = false;
        if (!instanceVersion.beginChangeVersion(uid))
            return;
        root.pickerSelected = instanceVersion.defaultVersion();
        versionPicker.open();
        Qt.callLater(function() {
            if (versionList)
                versionList.forceActiveFocus();
            versionList.scrollToSelection();
        });
    }

    function openLoaderPicker() {
        if (instanceVersion.busy)
            return;
        versionSearch.text = "";
        root.pickerSelected = "";
        root.pickerCommitted = false;
        if (!instanceVersion.beginInstallLoader())
            return;
        root.pickerSelected = instanceVersion.defaultVersion();
        versionPicker.open();
        Qt.callLater(function() {
            if (versionList)
                versionList.forceActiveFocus();
            versionList.scrollToSelection();
        });
    }

    function selectLoaderFromPicker(uid) {
        if (instanceVersion.loaderUid === uid)
            return;
        root.pickerSelected = "";
        versionSearch.text = "";
        instanceVersion.selectLoader(uid);
        root.pickerSelected = instanceVersion.defaultVersion();
        Qt.callLater(function() {
            versionList.positionViewAtBeginning();
            versionList.scrollToSelection();
            versionList.forceActiveFocus();
        });
    }

    function ensurePickerSelection() {
        if (!versionPicker.opened || instanceVersion.loadingVersions)
            return;
        if (root.pickerSelected.length === 0 || !instanceVersion.versions.containsVersion(root.pickerSelected))
            root.pickerSelected = instanceVersion.defaultVersion();
        if (versionList)
            versionList.updateCurrentIndex();
    }

    function refreshPickerSelection() {
        root.ensurePickerSelection();
        if (versionList)
            versionList.scrollToSelection();
    }

    function confirmPickerSelection() {
        if (root.pickerSelected.length === 0
                || !instanceVersion.versions.containsVersion(root.pickerSelected))
            return;
        const version = root.pickerSelected;
        const loaderMode = instanceVersion.loaderMode;
        root.pickerCommitted = true;
        versionPicker.close();
        if (loaderMode)
            instanceVersion.confirmInstallLoader(version);
        else
            instanceVersion.confirmChangeVersion(version);
    }

    function askRemove(uid, name, custom) {
        if (!custom) {
            instanceVersion.removeComponent(uid);
            return;
        }
        root.pendingUid = uid;
        root.pendingName = name;
        removeConfirmDialog.open();
    }

    function askRevert(uid, name) {
        root.pendingUid = uid;
        root.pendingName = name;
        revertConfirmDialog.open();
    }

    function openAddEmptyDialog() {
        root.emptyNameText = "";
        root.emptyUidText = "";
        addEmptyDialog.open();
        Qt.callLater(function() { emptyNameField.forceInputFocus(); });
    }

    function openJsonEditor(uid) {
        if (uid.length === 0)
            return;
        const info = instanceVersion.componentInfo(uid);
        root.jsonEditorUid = uid;
        root.jsonEditorName = (info && info.name) ? info.name : uid;
        root.jsonEditorError = "";
        jsonEditorArea.text = instanceVersion.readComponentJson(uid);
        if (instanceVersion.jsonError.length > 0)
            root.jsonEditorError = instanceVersion.jsonError;
        jsonEditorDialog.open();
        Qt.callLater(function() { jsonEditorArea.forceActiveFocus(); });
    }

    function saveJsonEditor() {
        if (root.jsonEditorUid.length === 0)
            return;
        if (instanceVersion.saveComponentJson(root.jsonEditorUid, jsonEditorArea.text)) {
            root.jsonEditorError = "";
            root.jsonEditorUid = "";
            jsonEditorDialog.close();
        } else {
            root.jsonEditorError = instanceVersion.jsonError;
        }
    }

    Component.onCompleted: {
        instanceVersion.initialize();
        root.selectFirstComponent();
        root.forceActiveFocus();
    }

    Connections {
        target: instanceVersion

        function onPackChanged() {
            root.selectFirstComponent();
        }

        function onConflictChanged() {
            if (instanceVersion.conflictActive)
                conflictDialog.open();
            else
                conflictDialog.close();
        }

        function onVersionsStateChanged() {
            root.ensurePickerSelection();
        }

        function onJsonEditorRequested(uid) {
            root.openJsonEditor(uid);
        }
    }

    Connections {
        target: instanceVersion.versions

        function onCountChanged() {
            Qt.callLater(root.refreshPickerSelection);
        }

        function onSearchChanged() {
            Qt.callLater(root.refreshPickerSelection);
        }

        function onTypeFilterChanged() {
            Qt.callLater(root.refreshPickerSelection);
        }

        function onParentFilterChanged() {
            Qt.callLater(root.refreshPickerSelection);
        }
    }

    Connections {
        target: instanceVersion.components

        function onCountChanged() {
            root.selectFirstComponent();
        }
    }

    Keys.onUpPressed: {
        if (!instanceVersion.busy)
            root.moveSelection(-1);
    }
    Keys.onDownPressed: {
        if (!instanceVersion.busy)
            root.moveSelection(1);
    }
    Keys.onReturnPressed: {
        if (!instanceVersion.busy && root.hasSelection && root.selectedInfo.canChangeVersion === true)
            root.openChangeVersion(root.selectedUid);
    }
    Keys.onEnterPressed: {
        if (!instanceVersion.busy && root.hasSelection && root.selectedInfo.canChangeVersion === true)
            root.openChangeVersion(root.selectedUid);
    }
    Keys.onSpacePressed: {
        if (!instanceVersion.busy && root.hasSelection && root.selectedInfo.canDisable === true)
            instanceVersion.setComponentEnabled(root.selectedUid, !(root.selectedInfo.enabled === true));
    }

    Rectangle {
        anchors.fill: parent
        color: Md3.surface
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ---- Top app bar ---------------------------------------------------
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 72
            color: Md3.surface

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 16
                spacing: 8

                Md3IconButton {
                    icon: "arrow_back"
                    tooltip: qsTr("Back")
                    accessibleName: qsTr("Back")
                    onClicked: root.closeRequested()
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Version & loader")
                        color: Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.titleLarge
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("%1 · Minecraft %2 · %3")
                              .arg(instanceSettings.instanceName)
                              .arg(instanceWindow.minecraftVersion)
                              .arg(instanceWindow.loader)
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodySmall
                        elide: Text.ElideRight
                    }
                }

                Md3Button {
                    visible: !root.compact
                    text: qsTr("Download all")
                    icon: "download"
                    variant: "outlined"
                    enabled: !instanceVersion.busy
                    onClicked: instanceVersion.downloadAll()
                }

                Md3IconButton {
                    visible: root.compact
                    icon: "download"
                    tooltip: qsTr("Download all")
                    accessibleName: tooltip
                    enabled: !instanceVersion.busy
                    onClicked: instanceVersion.downloadAll()
                }

                Md3Button {
                    visible: !root.compact
                    text: qsTr("Install loader")
                    icon: "add"
                    variant: "tonal"
                    enabled: !instanceVersion.busy
                    onClicked: root.openLoaderPicker()
                }

                Md3IconButton {
                    visible: root.compact
                    icon: "add"
                    variant: "tonal"
                    tooltip: qsTr("Install loader")
                    accessibleName: tooltip
                    enabled: !instanceVersion.busy
                    onClicked: root.openLoaderPicker()
                }

                Md3IconButton {
                    id: addButton
                    icon: "more_vert"
                    tooltip: qsTr("More actions")
                    accessibleName: tooltip
                    enabled: !instanceVersion.busy
                    onClicked: addMenu.openAnchored(addButton)
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: Md3.outlineVariant
        }

        // ---- Scrollable body ----------------------------------------------
        Flickable {
            id: pageFlick
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: width
            contentHeight: contentColumn.implicitHeight + 32
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            ColumnLayout {
                id: contentColumn
                x: Math.max(16, (pageFlick.width - 1120) / 2)
                y: 16
                width: Math.min(1120, pageFlick.width - 32)
                spacing: 16

                // Search row for compact layouts.
                RowLayout {
                    visible: root.compact
                    Layout.fillWidth: true
                    spacing: 8

                    SearchField {
                        id: compactComponentSearch
                        Layout.fillWidth: true
                        placeholder: qsTr("Search components")
                    }

                    Md3IconButton {
                        icon: "refresh"
                        tooltip: qsTr("Reload components")
                        accessibleName: tooltip
                        enabled: !instanceVersion.busy
                        onClicked: instanceVersion.reload()
                    }
                }

                Binding {
                    target: instanceVersion.components
                    property: "search"
                    value: root.compact ? compactComponentSearch.text : componentSearch.text
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: root.compact ? 1 : 2
                    columnSpacing: 20
                    rowSpacing: 16

                    // ---- Component list ------------------------------------
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignTop
                        spacing: 12

                        RowLayout {
                            visible: !root.compact
                            Layout.fillWidth: true
                            spacing: 8

                            SearchField {
                                id: componentSearch
                                Layout.fillWidth: true
                                Layout.maximumWidth: 360
                                placeholder: qsTr("Search components")
                            }

                            Item { Layout.fillWidth: true }

                            Text {
                                text: qsTr("%n component(s)", "", instanceVersion.components.count)
                                color: Md3.onSurfaceVariant
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.labelMedium
                            }

                            Md3IconButton {
                                icon: "refresh"
                                tooltip: qsTr("Reload components")
                                accessibleName: tooltip
                                enabled: !instanceVersion.busy
                                onClicked: instanceVersion.reload()
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: listColumn.implicitHeight + 8
                            radius: Md3.shapeLarge
                            color: Md3.surfaceContainerLow
                            border.width: 1
                            border.color: Md3.outlineVariant
                            clip: true

                            ColumnLayout {
                                id: listColumn
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 4
                                spacing: 0

                                Repeater {
                                    model: instanceVersion.components

                                    delegate: Item {
                                        id: componentRow
                                        required property int index
                                        required property string uid
                                        required property string name
                                        required property string versionLabel
                                        required property bool active
                                        required property bool canDisable
                                        required property bool canChangeVersion
                                        required property bool custom
                                        required property int severity
                                        required property string problems

                                        readonly property bool selected: root.selectedUid === uid
                                        readonly property bool focused: root.activeFocus && selected

                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 68

                                        Accessible.role: Accessible.ListItem
                                        Accessible.name: name + ", " + versionLabel
                                        Accessible.selected: selected
                                        Accessible.focusable: true
                                        Accessible.description: componentRow.active ? "" : qsTr("Disabled")
                                        Accessible.onPressAction: {
                                            root.forceActiveFocus();
                                            root.selectedUid = componentRow.uid;
                                        }

                                        Rectangle {
                                            anchors.fill: parent
                                            anchors.margins: 2
                                            radius: Md3.shapeMedium
                                            color: componentRow.selected ? Md3.secondaryContainer
                                                   : rowHover.containsMouse ? Md3.surfaceContainerHigh
                                                                      : "transparent"
                                            border.width: componentRow.focused ? 2 : 0
                                            border.color: Md3.primary
                                            Behavior on color { ColorAnimation { duration: 120 } }
                                        }

                                        Rectangle {
                                            visible: componentRow.selected
                                            anchors.left: parent.left
                                            anchors.verticalCenter: parent.verticalCenter
                                            anchors.leftMargin: 4
                                            width: 4
                                            height: 28
                                            radius: 2
                                            color: Md3.primary
                                        }

                                        MouseArea {
                                            id: rowHover
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: {
                                                root.forceActiveFocus();
                                                root.selectedUid = componentRow.uid;
                                            }
                                            onDoubleClicked: {
                                                if (componentRow.canDisable) {
                                                    instanceVersion.setComponentEnabled(componentRow.uid, !componentRow.active);
                                                } else if (componentRow.canChangeVersion) {
                                                    root.openChangeVersion(componentRow.uid);
                                                }
                                            }
                                        }

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: 14
                                            anchors.rightMargin: 10
                                            spacing: 12

                                            Rectangle {
                                                implicitWidth: 40
                                                implicitHeight: 40
                                                radius: 20
                                                color: componentRow.selected ? Md3.primaryContainer
                                                                             : Md3.surfaceContainerHighest

                                                Md3Icon {
                                                    anchors.centerIn: parent
                                                    name: root.componentIcon(componentRow.uid)
                                                    size: 22
                                                    color: componentRow.selected ? Md3.onPrimaryContainer
                                                                                 : Md3.onSurfaceVariant
                                                }
                                            }

                                            ColumnLayout {
                                                Layout.fillWidth: true
                                                spacing: 2
                                                opacity: componentRow.active ? 1.0 : 0.55

                                                RowLayout {
                                                    Layout.fillWidth: true
                                                    spacing: 8

                                                    Text {
                                                        Layout.fillWidth: true
                                                        text: componentRow.name
                                                        color: Md3.onSurface
                                                        font.family: Md3.fontFamily
                                                        font.pixelSize: Md3.bodyLarge
                                                        font.weight: componentRow.selected ? Font.DemiBold : Font.Medium
                                                        elide: Text.ElideRight
                                                    }

                                                    Rectangle {
                                                        visible: componentRow.custom
                                                        implicitWidth: customLabel.implicitWidth + 12
                                                        implicitHeight: 20
                                                        radius: 10
                                                        color: Md3.surfaceContainerHighest

                                                        Text {
                                                            id: customLabel
                                                            anchors.centerIn: parent
                                                            text: qsTr("Custom")
                                                            color: Md3.onSurfaceVariant
                                                            font.family: Md3.fontFamily
                                                            font.pixelSize: Md3.labelSmall
                                                        }
                                                    }
                                                }

                                                Text {
                                                    Layout.fillWidth: true
                                                    text: componentRow.versionLabel.length > 0 ? componentRow.versionLabel
                                                                                               : (componentRow.active ? qsTr("Unknown version")
                                                                                                                       : qsTr("Disabled"))
                                                    color: Md3.onSurfaceVariant
                                                    font.family: Md3.fontFamily
                                                    font.pixelSize: Md3.bodySmall
                                                    elide: Text.ElideRight
                                                }
                                            }

                                            Md3Icon {
                                                visible: componentRow.severity > 0
                                                name: componentRow.severity === 2 ? "error" : "warning"
                                                size: 20
                                                color: Md3.error
                                            }

                                            Md3Switch {
                                                id: rowSwitch
                                                visible: componentRow.canDisable
                                                implicitWidth: 48
                                                implicitHeight: 30
                                                checked: componentRow.active
                                                enabled: !instanceVersion.busy
                                                accessibleName: qsTr("Enable %1").arg(componentRow.name)
                                                onToggled: {
                                                    instanceVersion.setComponentEnabled(componentRow.uid, checked);
                                                }
                                            }

                                            Md3Icon {
                                                visible: !componentRow.canDisable
                                                name: "check_circle"
                                                size: 20
                                                color: Md3.onSurfaceVariant
                                            }
                                        }
                                    }
                                }

                                Item {
                                    visible: instanceVersion.components.count === 0
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 220

                                    EmptyState {
                                        anchors.centerIn: parent
                                        width: parent.width - 32
                                        compact: true
                                        icon: "search_off"
                                        title: qsTr("No components found")
                                        description: instanceVersion.components.search.length > 0
                                                     ? qsTr("No component matches \"%1\".").arg(instanceVersion.components.search)
                                                     : qsTr("This instance has no components yet.")
                                        actionText: instanceVersion.components.search.length > 0 ? "" : qsTr("Reload")
                                        actionIcon: "refresh"
                                        onActionClicked: instanceVersion.reload()
                                    }
                                }
                            }
                        }

                        Text {
                            visible: !instanceVersion.busy
                            Layout.fillWidth: true
                            text: qsTr("Select a component to change its version, order or state. Double-click toggles a component.")
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.labelSmall
                            wrapMode: Text.Wrap
                        }
                    }

                    // ---- Selected component details ------------------------
                    ColumnLayout {
                        Layout.fillWidth: root.compact
                        Layout.preferredWidth: root.compact ? 0 : 340
                        Layout.alignment: Qt.AlignTop
                        spacing: 12

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: detailsColumn.implicitHeight + 40
                            radius: Md3.shapeLarge
                            color: Md3.surfaceContainerLow
                            border.width: 1
                            border.color: Md3.outlineVariant

                            ColumnLayout {
                                id: detailsColumn
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 20
                                spacing: 14

                                RowLayout {
                                    visible: root.hasSelection
                                    Layout.fillWidth: true
                                    spacing: 12

                                    Rectangle {
                                        implicitWidth: 44
                                        implicitHeight: 44
                                        radius: 22
                                        color: Md3.primaryContainer

                                        Md3Icon {
                                            anchors.centerIn: parent
                                            name: root.hasSelection ? root.componentIcon(root.selectedInfo.uid) : "view_list"
                                            size: 24
                                            color: Md3.onPrimaryContainer
                                        }
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2

                                        Text {
                                            Layout.fillWidth: true
                                            text: root.hasSelection ? root.selectedInfo.name : ""
                                            color: Md3.onSurface
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.titleMedium
                                            font.weight: Font.DemiBold
                                            elide: Text.ElideRight
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: root.hasSelection ? root.selectedInfo.uid : ""
                                            color: Md3.onSurfaceVariant
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.labelSmall
                                            elide: Text.ElideMiddle
                                        }
                                    }
                                }

                                Rectangle {
                                    visible: !root.hasSelection
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 170
                                    radius: Md3.shapeMedium
                                    color: Md3.surfaceContainer

                                    ColumnLayout {
                                        anchors.centerIn: parent
                                        width: parent.width - 32
                                        spacing: 8

                                        Md3Icon {
                                            Layout.alignment: Qt.AlignHCenter
                                            name: "view_list"
                                            size: 32
                                            color: Md3.onSurfaceVariant
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            horizontalAlignment: Text.AlignHCenter
                                            text: qsTr("No component selected")
                                            color: Md3.onSurface
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.titleSmall
                                            font.weight: Font.Medium
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            horizontalAlignment: Text.AlignHCenter
                                            text: qsTr("Pick a component from the list to see its details and actions.")
                                            color: Md3.onSurfaceVariant
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.bodySmall
                                            wrapMode: Text.Wrap
                                        }
                                    }
                                }

                                // Version block
                                ColumnLayout {
                                    visible: root.hasSelection
                                    Layout.fillWidth: true
                                    spacing: 8

                                    Text {
                                        text: qsTr("Version")
                                        color: Md3.onSurfaceVariant
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.labelMedium
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: root.hasSelection
                                              ? (root.selectedInfo.versionLabel.length > 0 ? root.selectedInfo.versionLabel
                                                                                             : root.selectedInfo.version)
                                              : ""
                                        color: Md3.onSurface
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.titleMedium
                                        font.weight: Font.DemiBold
                                        wrapMode: Text.Wrap
                                    }

                                    Md3Button {
                                        Layout.fillWidth: true
                                        text: qsTr("Change version…")
                                        icon: "edit"
                                        variant: "filled"
                                        enabled: root.hasSelection
                                                 && root.selectedInfo.canChangeVersion === true
                                                 && !instanceVersion.busy
                                        onClicked: root.openChangeVersion(root.selectedUid)
                                    }
                                }

                                // Enabled state
                                Rectangle {
                                    visible: root.hasSelection
                                    Layout.fillWidth: true
                                    implicitHeight: enabledRow.implicitHeight + 24
                                    radius: Md3.shapeMedium
                                    color: Md3.surfaceContainer

                                    RowLayout {
                                        id: enabledRow
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.verticalCenter: parent.verticalCenter
                                        anchors.leftMargin: 14
                                        anchors.rightMargin: 10
                                        spacing: 10

                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 2

                                            Text {
                                                text: qsTr("Enabled")
                                                color: Md3.onSurface
                                                font.family: Md3.fontFamily
                                                font.pixelSize: Md3.bodyMedium
                                                font.weight: Font.Medium
                                            }

                                            Text {
                                                Layout.fillWidth: true
                                                text: root.hasSelection && root.selectedInfo.canDisable === true
                                                      ? qsTr("Disabled components are skipped when launching.")
                                                      : qsTr("This component is always enabled.")
                                                color: Md3.onSurfaceVariant
                                                font.family: Md3.fontFamily
                                                font.pixelSize: Md3.labelSmall
                                                wrapMode: Text.Wrap
                                            }
                                        }

                                        Md3Switch {
                                            id: detailSwitch
                                            visible: root.hasSelection && root.selectedInfo.canDisable === true
                                            checked: root.hasSelection && root.selectedInfo.enabled === true
                                            enabled: !instanceVersion.busy
                                            accessibleName: qsTr("Enabled")
                                            onToggled: {
                                                instanceVersion.setComponentEnabled(root.selectedUid, checked);
                                            }
                                        }
                                    }
                                }

                                // Order
                                RowLayout {
                                    visible: root.hasSelection
                                    Layout.fillWidth: true
                                    spacing: 8

                                    Md3Button {
                                        Layout.fillWidth: true
                                        text: qsTr("Move up")
                                        icon: "arrow_upward"
                                        variant: "outlined"
                                        enabled: root.hasSelection
                                                 && root.selectedInfo.canMoveUp === true
                                                 && !instanceVersion.busy
                                        onClicked: instanceVersion.moveComponent(root.selectedUid, true)
                                    }

                                    Md3Button {
                                        Layout.fillWidth: true
                                        text: qsTr("Move down")
                                        icon: "arrow_downward"
                                        variant: "outlined"
                                        enabled: root.hasSelection
                                                 && root.selectedInfo.canMoveDown === true
                                                 && !instanceVersion.busy
                                        onClicked: instanceVersion.moveComponent(root.selectedUid, false)
                                    }
                                }

                                // Customization actions
                                ColumnLayout {
                                    visible: root.hasSelection
                                             && (root.selectedInfo.canCustomize === true
                                                 || root.selectedInfo.canEdit === true
                                                 || root.selectedInfo.canRevert === true)
                                    Layout.fillWidth: true
                                    spacing: 8

                                    Text {
                                        text: qsTr("Customization")
                                        color: Md3.onSurfaceVariant
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.labelMedium
                                    }

                                    Md3Button {
                                        Layout.fillWidth: true
                                        visible: root.hasSelection && root.selectedInfo.canCustomize === true
                                        text: qsTr("Customize")
                                        icon: "drive_file_rename_outline"
                                        variant: "outlined"
                                        enabled: !instanceVersion.busy
                                        onClicked: instanceVersion.customizeComponent(root.selectedUid)
                                    }

                                    Md3Button {
                                        Layout.fillWidth: true
                                        visible: root.hasSelection && root.selectedInfo.canEdit === true
                                        text: qsTr("Edit JSON")
                                        icon: "code"
                                        variant: "outlined"
                                        enabled: !instanceVersion.busy
                                        onClicked: instanceVersion.editComponent(root.selectedUid)
                                    }

                                    Md3Button {
                                        Layout.fillWidth: true
                                        visible: root.hasSelection && root.selectedInfo.canRevert === true
                                        text: qsTr("Revert")
                                        icon: "undo"
                                        variant: "outlined"
                                        enabled: !instanceVersion.busy
                                        onClicked: root.askRevert(root.selectedUid, root.selectedInfo.name)
                                    }
                                }

                                // Problems
                                Rectangle {
                                    visible: root.hasSelection && root.selectedInfo.problemCount > 0
                                    Layout.fillWidth: true
                                    implicitHeight: problemColumn.implicitHeight + 24
                                    radius: Md3.shapeMedium
                                    color: root.selectedInfo.severity === 2 ? Md3.errorContainer
                                                                            : Md3.tertiaryContainer

                                    ColumnLayout {
                                        id: problemColumn
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.top: parent.top
                                        anchors.margins: 14
                                        spacing: 6

                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 8

                                            Md3Icon {
                                                name: root.selectedInfo.severity === 2 ? "error" : "warning"
                                                size: 20
                                                color: root.selectedInfo.severity === 2 ? Md3.onErrorContainer
                                                                                        : Md3.onTertiaryContainer
                                            }

                                            Text {
                                                Layout.fillWidth: true
                                                text: root.selectedInfo.severity === 2
                                                      ? qsTr("%1 has issues!").arg(root.selectedInfo.name)
                                                      : qsTr("%1 possibly has issues.").arg(root.selectedInfo.name)
                                                color: root.selectedInfo.severity === 2 ? Md3.onErrorContainer
                                                                                        : Md3.onTertiaryContainer
                                                font.family: Md3.fontFamily
                                                font.pixelSize: Md3.bodyMedium
                                                font.weight: Font.Medium
                                                wrapMode: Text.Wrap
                                            }
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: root.selectedInfo.problems !== undefined ? root.selectedInfo.problems : ""
                                            color: root.selectedInfo.severity === 2 ? Md3.onErrorContainer
                                                                                    : Md3.onTertiaryContainer
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.bodySmall
                                            lineHeight: 1.3
                                            wrapMode: Text.Wrap
                                        }
                                    }
                                }

                                // Dangerous action
                                Md3Button {
                                    visible: root.hasSelection && root.selectedInfo.canRemove === true
                                    Layout.fillWidth: true
                                    text: qsTr("Remove")
                                    icon: "delete"
                                    variant: "outlined"
                                    foregroundOverride: Md3.error
                                    enabled: !instanceVersion.busy
                                    onClicked: root.askRemove(root.selectedUid, root.selectedInfo.name,
                                                               root.selectedInfo.custom === true)
                                }
                            }
                        }

                        // Add / manage actions
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: manageColumn.implicitHeight + 32
                            radius: Md3.shapeLarge
                            color: Md3.surfaceContainerLow
                            border.width: 1
                            border.color: Md3.outlineVariant

                            ColumnLayout {
                                id: manageColumn
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 16
                                spacing: 6

                                Text {
                                    text: qsTr("Instance files")
                                    color: Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.labelMedium
                                    Layout.leftMargin: 4
                                }

                                Md3Button {
                                    Layout.fillWidth: true
                                    text: qsTr("Add to Minecraft.jar")
                                    icon: "add"
                                    variant: "text"
                                    enabled: !instanceVersion.busy
                                    onClicked: instanceVersion.addJarMods()
                                }

                                Md3Button {
                                    Layout.fillWidth: true
                                    text: qsTr("Replace Minecraft.jar")
                                    icon: "sync"
                                    variant: "text"
                                    enabled: !instanceVersion.busy
                                    onClicked: instanceVersion.replaceMinecraftJar()
                                }

                                Md3Button {
                                    Layout.fillWidth: true
                                    text: qsTr("Add agents")
                                    icon: "code"
                                    variant: "text"
                                    enabled: !instanceVersion.busy
                                    onClicked: instanceVersion.addAgents()
                                }

                                Md3Button {
                                    Layout.fillWidth: true
                                    text: qsTr("Import components")
                                    icon: "download"
                                    variant: "text"
                                    enabled: !instanceVersion.busy
                                    onClicked: instanceVersion.importComponents()
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // ---- Overflow menu -----------------------------------------------------
    Md3Menu {
        id: addMenu
        items: [
            { text: qsTr("Add to Minecraft.jar"), icon: "add" },
            { text: qsTr("Replace Minecraft.jar"), icon: "sync" },
            { text: qsTr("Add agents"), icon: "code" },
            { text: qsTr("Add empty component…"), icon: "add" },
            { text: qsTr("Import components"), icon: "download" },
            { separator: true },
            { text: qsTr("Open .minecraft"), icon: "folder" },
            { text: qsTr("Open libraries"), icon: "folder_open" },
            { separator: true },
            { text: qsTr("Reload components"), icon: "refresh" },
            { text: qsTr("Download all"), icon: "download" }
        ]
        onTriggered: (index) => {
            switch (index) {
            case 0: instanceVersion.addJarMods(); break;
            case 1: instanceVersion.replaceMinecraftJar(); break;
            case 2: instanceVersion.addAgents(); break;
            case 3: root.openAddEmptyDialog(); break;
            case 4: instanceVersion.importComponents(); break;
            case 6: instanceVersion.openMinecraftFolder(); break;
            case 7: instanceVersion.openLibrariesFolder(); break;
            case 9: instanceVersion.reload(); break;
            case 10: instanceVersion.downloadAll(); break;
            }
        }
    }

    // ---- Version / loader picker -------------------------------------------
    Popup {
        id: versionPicker
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(parent ? parent.width - 48 : 820, 820)
        height: Math.min(parent ? parent.height - 48 : 680, 680)
        modal: true
        dim: true
        closePolicy: Popup.NoAutoClose
        focus: true
        padding: 0

        Overlay.modal: Rectangle {
            color: Qt.rgba(0, 0, 0, 0.45)
        }

        onClosed: {
            versionSearch.text = "";
            if (!root.pickerCommitted)
                instanceVersion.cancelVersionSelection();
            root.pickerCommitted = false;
        }

        Shortcut {
            sequence: "Esc"
            enabled: versionPicker.opened
            onActivated: versionPicker.close()
        }

        background: Rectangle {
            color: Md3.surfaceContainerHigh
            radius: Md3.shapeExtraLarge
            border.width: 1
            border.color: Md3.outlineVariant
        }

        contentItem: Item {
            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // Header
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 16
                    Layout.topMargin: 20
                    Layout.bottomMargin: 12
                    spacing: 14

                    Rectangle {
                        implicitWidth: 44
                        implicitHeight: 44
                        radius: 22
                        color: Md3.primaryContainer

                        Md3Icon {
                            anchors.centerIn: parent
                            name: instanceVersion.loaderMode ? "download" : "view_list"
                            size: 24
                            color: Md3.onPrimaryContainer
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            Layout.fillWidth: true
                            text: instanceVersion.pickerTitle
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.headlineSmall
                            font.weight: Font.Medium
                            elide: Text.ElideRight
                        }

                        Text {
                            Layout.fillWidth: true
                            text: instanceVersion.currentVersion.length > 0
                                  ? qsTr("Current version: %1").arg(instanceVersion.currentVersion)
                                  : (instanceVersion.loaderMode
                                     ? qsTr("Choose a loader version to install.")
                                     : qsTr("Choose a version to switch to."))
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
                        onClicked: versionPicker.close()
                    }
                }

                // Loader chips
                Flow {
                    visible: instanceVersion.loaderMode
                    Layout.fillWidth: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    Layout.bottomMargin: 10
                    spacing: 8

                    Repeater {
                        model: instanceVersion.loaders

                        delegate: Md3Chip {
                            required property var modelData
                            text: modelData.name
                            selected: instanceVersion.loaderUid === modelData.uid
                            onClicked: root.selectLoaderFromPicker(modelData.uid)
                        }
                    }
                }

                // Search + reload
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    Layout.bottomMargin: 10
                    spacing: 10

                    SearchField {
                        id: versionSearch
                        Layout.fillWidth: true
                        placeholder: instanceVersion.loaderMode ? qsTr("Search loader versions") : qsTr("Search versions")
                        onAccepted: root.confirmPickerSelection()
                    }

                    Text {
                        visible: !root.compact
                        text: qsTr("%n available", "", instanceVersion.versions.count)
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.labelSmall
                    }

                    Md3IconButton {
                        icon: "refresh"
                        tooltip: qsTr("Reload versions")
                        accessibleName: tooltip
                        enabled: !instanceVersion.loadingVersions
                        onClicked: instanceVersion.refreshVersions()
                    }
                }

                Binding {
                    target: instanceVersion.versions
                    property: "search"
                    value: versionSearch.text
                }

                // Type filters (Minecraft only)
                Flow {
                    visible: instanceVersion.versions.typeFilterEnabled
                    Layout.fillWidth: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    Layout.bottomMargin: 10
                    spacing: 8

                    Md3Chip {
                        text: qsTr("Releases")
                        selected: instanceVersion.versions.showReleases
                        onClicked: instanceVersion.versions.showReleases = !instanceVersion.versions.showReleases
                    }
                    Md3Chip {
                        text: qsTr("Snapshots")
                        selected: instanceVersion.versions.showSnapshots
                        onClicked: instanceVersion.versions.showSnapshots = !instanceVersion.versions.showSnapshots
                    }
                    Md3Chip {
                        text: qsTr("Old")
                        selected: instanceVersion.versions.showOld
                        onClicked: instanceVersion.versions.showOld = !instanceVersion.versions.showOld
                    }
                    Md3Chip {
                        text: qsTr("Experiments")
                        selected: instanceVersion.versions.showExperiments
                        onClicked: instanceVersion.versions.showExperiments = !instanceVersion.versions.showExperiments
                    }
                }

                // Version list
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    Layout.bottomMargin: 12
                    radius: Md3.shapeLarge
                    color: Md3.surfaceContainer
                    border.width: 1
                    border.color: Md3.outlineVariant
                    clip: true

                    ListView {
                        id: versionList
                        anchors.fill: parent
                        anchors.margins: 4
                        model: instanceVersion.versions
                        clip: true
                        spacing: 2
                        activeFocusOnTab: true
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        function versionIndex(version) {
                            for (let i = 0; i < count; i++) {
                                if (instanceVersion.versions.versionAt(i) === version)
                                    return i;
                            }
                            return -1;
                        }

                        function updateCurrentIndex() {
                            const i = versionIndex(root.pickerSelected);
                            if (currentIndex !== i)
                                currentIndex = i;
                        }

                        function scrollToSelection() {
                            updateCurrentIndex();
                            const i = versionIndex(root.pickerSelected);
                            if (i >= 0)
                                positionViewAtIndex(i, ListView.Center);
                        }

                        onCountChanged: Qt.callLater(updateCurrentIndex)
                        onCurrentIndexChanged: {
                            if (currentIndex >= 0 && currentIndex < count) {
                                const version = instanceVersion.versions.versionAt(currentIndex);
                                if (version.length > 0 && root.pickerSelected !== version)
                                    root.pickerSelected = version;
                            }
                        }

                        Keys.onUpPressed: {
                            if (currentIndex > 0)
                                currentIndex--;
                        }
                        Keys.onDownPressed: {
                            if (currentIndex < count - 1)
                                currentIndex++;
                        }
                        Keys.onReturnPressed: root.confirmPickerSelection()
                        Keys.onEnterPressed: root.confirmPickerSelection()

                        delegate: Item {
                            id: versionRow
                            required property int index
                            required property string version
                            required property string type
                            required property bool recommended

                            width: ListView.view.width
                            height: 54

                            readonly property bool selected: root.pickerSelected === version
                            readonly property bool current: instanceVersion.currentVersion === version

                            Accessible.role: Accessible.ListItem
                            Accessible.name: version + ", " + root.typeLabel(type)
                            Accessible.selected: selected

                            Rectangle {
                                anchors.fill: parent
                                anchors.margins: 2
                                radius: Md3.shapeMedium
                                color: versionRow.selected ? Md3.secondaryContainer
                                       : versionMouse.containsMouse ? Md3.surfaceContainerHigh
                                                                    : "transparent"
                                Behavior on color { ColorAnimation { duration: 120 } }
                            }

                            Rectangle {
                                visible: versionRow.selected
                                anchors.left: parent.left
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.leftMargin: 4
                                width: 4
                                height: 24
                                radius: 2
                                color: Md3.primary
                            }

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 16
                                anchors.rightMargin: 12
                                spacing: 8

                                Text {
                                    text: versionRow.version
                                    color: Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodyLarge
                                    font.weight: versionRow.selected ? Font.DemiBold : Font.Normal
                                }

                                Rectangle {
                                    implicitWidth: typeText.implicitWidth + 12
                                    implicitHeight: 20
                                    radius: 10
                                    color: Md3.surfaceContainerHighest

                                    Text {
                                        id: typeText
                                        anchors.centerIn: parent
                                        text: root.typeLabel(versionRow.type)
                                        color: Md3.onSurfaceVariant
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.labelSmall
                                    }
                                }

                                Rectangle {
                                    visible: versionRow.current
                                    implicitWidth: currentLabel.implicitWidth + 12
                                    implicitHeight: 20
                                    radius: 10
                                    color: Md3.tertiaryContainer

                                    Text {
                                        id: currentLabel
                                        anchors.centerIn: parent
                                        text: qsTr("Current")
                                        color: Md3.onTertiaryContainer
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.labelSmall
                                        font.weight: Font.Medium
                                    }
                                }

                                Item { Layout.fillWidth: true }

                                Md3Icon {
                                    visible: versionRow.recommended
                                    name: "star"
                                    size: 18
                                    color: Md3.primary
                                }

                                Md3Icon {
                                    visible: versionRow.selected
                                    name: "check"
                                    size: 20
                                    color: Md3.onSecondaryContainer
                                }
                            }

                            MouseArea {
                                id: versionMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    versionList.forceActiveFocus();
                                    versionList.currentIndex = versionRow.index;
                                    root.pickerSelected = versionRow.version;
                                }
                                onDoubleClicked: {
                                    root.pickerSelected = versionRow.version;
                                    root.confirmPickerSelection();
                                }
                            }
                        }
                    }

                    // Loading placeholder
                    Item {
                        anchors.fill: parent
                        visible: instanceVersion.loadingVersions && instanceVersion.versions.count === 0

                        ColumnLayout {
                            anchors.centerIn: parent
                            width: Math.min(parent.width - 64, 360)
                            spacing: 14

                            Md3Progress {
                                Layout.fillWidth: true
                                value: -1
                            }

                            Text {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: instanceVersion.loaderMode ? qsTr("Loading loader versions…")
                                                                 : qsTr("Loading versions…")
                                color: Md3.onSurfaceVariant
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.bodyMedium
                            }
                        }
                    }

                    // Empty / error state
                    EmptyState {
                        anchors.centerIn: parent
                        width: parent.width - 48
                        visible: !instanceVersion.loadingVersions && instanceVersion.versions.count === 0
                        compact: true
                        icon: root.pickerErrorText.length > 0 ? "error" : "search_off"
                        title: root.pickerErrorText.length > 0 ? qsTr("Could not load versions")
                                                              : qsTr("No versions found")
                        description: root.pickerErrorText.length > 0
                                     ? root.pickerErrorText
                                     : (instanceVersion.versionsEmptyText.length > 0
                                        ? instanceVersion.versionsEmptyText
                                        : qsTr("Try changing the filters or search."))
                        actionText: qsTr("Reload")
                        actionIcon: "refresh"
                        onActionClicked: instanceVersion.refreshVersions()
                    }

                    Md3Progress {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.margins: 8
                        visible: instanceVersion.loadingVersions && instanceVersion.versions.count > 0
                        value: -1
                    }
                }

                // Footer
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 20
                    Layout.bottomMargin: 16
                    spacing: 8

                    Text {
                        Layout.fillWidth: true
                        visible: root.compact
                        text: qsTr("%n available", "", instanceVersion.versions.count)
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.labelSmall
                    }

                    Item {
                        visible: !root.compact
                        Layout.fillWidth: true
                    }

                    Md3Button {
                        text: qsTr("Cancel")
                        variant: "text"
                        onClicked: versionPicker.close()
                    }

                    Md3Button {
                        text: instanceVersion.loaderMode ? qsTr("Install") : qsTr("Change version")
                        icon: "check"
                        variant: "filled"
                        enabled: root.pickerSelected.length > 0
                                 && instanceVersion.versions.containsVersion(root.pickerSelected)
                        onClicked: root.confirmPickerSelection()
                    }
                }
            }
        }

        enter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 160; easing.type: Easing.OutCubic }
        }
        exit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 120; easing.type: Easing.InCubic }
        }
    }

    // ---- Add empty component dialog ----------------------------------------
    Md3Dialog {
        id: addEmptyDialog
        title: qsTr("Add empty component")
        description: qsTr("Create a custom component placeholder. It will be added to the instance's component list.")
        confirmText: qsTr("Add")
        cancelText: qsTr("Cancel")
        confirmEnabled: root.emptyNameText.trim().length > 0
                        && root.effectiveEmptyUid.length > 0
                        && !root.emptyUidTaken
        onOpened: {
            root.emptyNameText = "";
            root.emptyUidText = "";
            emptyNameField.text = "";
            emptyUidField.text = "";
        }
        onConfirmed: {
            const name = root.emptyNameText;
            const uid = root.effectiveEmptyUid;
            root.emptyNameText = "";
            root.emptyUidText = "";
            emptyNameField.text = "";
            emptyUidField.text = "";
            instanceVersion.addEmptyComponent(name, uid);
        }

        Md3TextField {
            id: emptyNameField
            Layout.fillWidth: true
            label: qsTr("Name")
            leadingIcon: "edit"
            containerColor: Md3.surfaceContainerHigh
            text: root.emptyNameText
            onEdited: root.emptyNameText = emptyNameField.text
            onAccepted: {
                if (addEmptyDialog.confirmEnabled)
                    addEmptyDialog.confirm();
                else
                    emptyUidField.forceInputFocus();
            }
        }

        Md3TextField {
            id: emptyUidField
            Layout.fillWidth: true
            label: qsTr("Component ID (optional)")
            leadingIcon: "code"
            containerColor: Md3.surfaceContainerHigh
            text: root.emptyUidText
            placeholderText: root.suggestedUid
            error: root.emptyUidTaken
            helperText: root.emptyUidTaken
                        ? qsTr("A component with this ID already exists.")
                        : (root.effectiveEmptyUid.length > 0
                           ? qsTr("ID: %1").arg(root.effectiveEmptyUid)
                           : qsTr("Leave empty to generate an ID from the name."))
            onEdited: root.emptyUidText = emptyUidField.text
            onAccepted: {
                if (addEmptyDialog.confirmEnabled)
                    addEmptyDialog.confirm();
            }
        }
    }

    // ---- In-app JSON component editor --------------------------------------
    Md3Dialog {
        id: jsonEditorDialog
        width: Math.min(parent ? parent.width - 48 : 760, 760)
        title: qsTr("Edit %1").arg(root.jsonEditorName)
        description: qsTr("Edit the component's JSON definition. Saving validates the JSON and reloads the component.")
        confirmText: qsTr("Save")
        cancelText: qsTr("Cancel")
        closeOnConfirm: false
        confirmEnabled: jsonEditorArea.text.trim().length > 0
        onConfirmed: root.saveJsonEditor()
        onClosed: {
            root.jsonEditorUid = "";
            root.jsonEditorError = "";
        }

        Shortcut {
            sequence: "Ctrl+S"
            enabled: jsonEditorDialog.opened && jsonEditorDialog.confirmEnabled
            onActivated: root.saveJsonEditor()
        }

        Md3TextArea {
            id: jsonEditorArea
            Layout.fillWidth: true
            implicitHeight: Math.min(420, Math.max(220, (jsonEditorDialog.parent ? jsonEditorDialog.parent.height : 700) * 0.45))
            monospace: true
            label: qsTr("JSON")
            containerColor: Md3.surfaceContainerHigh
        }

        Text {
            visible: root.jsonEditorError.length > 0
            Layout.fillWidth: true
            text: root.jsonEditorError
            color: Md3.error
            font.family: Md3.fontFamily
            font.pixelSize: Md3.bodySmall
            wrapMode: Text.Wrap
            Accessible.role: Accessible.AlertMessage
        }
    }

    // ---- Confirmation dialogs ----------------------------------------------
    Md3Dialog {
        id: removeConfirmDialog
        title: qsTr("Confirm Removal")
        description: qsTr("You are about to remove \"%1\".\nThis is permanent and will completely remove the custom component.\n\nAre you sure?")
                     .arg(root.pendingName)
        confirmText: qsTr("Remove")
        cancelText: qsTr("Cancel")
        destructive: true
        onConfirmed: {
            instanceVersion.removeComponent(root.pendingUid);
            root.pendingUid = "";
            root.pendingName = "";
        }
        onCancelled: {
            root.pendingUid = "";
            root.pendingName = "";
        }
    }

    Md3Dialog {
        id: revertConfirmDialog
        title: qsTr("Confirm Reversion")
        description: qsTr("You are about to revert \"%1\".\nThis is permanent and will completely revert your customizations.\n\nAre you sure?")
                     .arg(root.pendingName)
        confirmText: qsTr("Revert")
        cancelText: qsTr("Cancel")
        destructive: true
        onConfirmed: {
            instanceVersion.revertComponent(root.pendingUid);
            root.pendingUid = "";
            root.pendingName = "";
        }
        onCancelled: {
            root.pendingUid = "";
            root.pendingName = "";
        }
    }

    // ---- Loader conflict dialog --------------------------------------------
    Popup {
        id: conflictDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(parent ? parent.width - 48 : 600, 600)
        modal: true
        dim: true
        closePolicy: Popup.NoAutoClose
        focus: true
        padding: 24

        Overlay.modal: Rectangle {
            color: Qt.rgba(0, 0, 0, 0.45)
        }

        Shortcut {
            sequence: "Esc"
            enabled: conflictDialog.opened
            onActivated: instanceVersion.cancelConflictResolution()
        }

        background: Rectangle {
            color: Md3.surfaceContainerHigh
            radius: Md3.shapeExtraLarge
            border.width: 1
            border.color: Md3.outlineVariant
        }

        contentItem: ColumnLayout {
            spacing: 16

            RowLayout {
                Layout.fillWidth: true
                spacing: 14

                Rectangle {
                    implicitWidth: 44
                    implicitHeight: 44
                    radius: 22
                    color: Md3.errorContainer

                    Md3Icon {
                        anchors.centerIn: parent
                        name: "warning"
                        size: 24
                        color: Md3.onErrorContainer
                    }
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Installing a second loader")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.headlineSmall
                    font.weight: Font.Medium
                    wrapMode: Text.Wrap
                }
            }

            Text {
                Layout.fillWidth: true
                text: instanceVersion.conflictMessage
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodyMedium
                lineHeight: 1.35
                wrapMode: Text.Wrap
            }

            Flow {
                Layout.fillWidth: true
                Layout.topMargin: 4
                layoutDirection: Qt.RightToLeft
                spacing: 8

                Md3Button {
                    text: qsTr("Uninstall it")
                    variant: "filled"
                    destructive: true
                    visible: instanceVersion.conflictCanRemove
                    onClicked: instanceVersion.resolveConflict(2)
                }

                Md3Button {
                    text: qsTr("Disable it")
                    variant: "tonal"
                    visible: instanceVersion.conflictCanDisable
                    onClicked: instanceVersion.resolveConflict(1)
                }

                Md3Button {
                    text: qsTr("Keep it")
                    variant: "outlined"
                    onClicked: instanceVersion.resolveConflict(0)
                }

                Md3Button {
                    text: qsTr("Cancel")
                    variant: "text"
                    onClicked: instanceVersion.cancelConflictResolution()
                }
            }
        }
    }

    // ---- Busy indicator -----------------------------------------------------
    Rectangle {
        id: busyOverlay
        anchors.fill: parent
        visible: instanceVersion.busy
        color: Qt.rgba(0, 0, 0, 0.35)
        z: 100

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.AllButtons
            onWheel: (wheel) => wheel.accepted = true
        }

        Rectangle {
            anchors.centerIn: parent
            width: Math.min(parent.width - 64, 440)
            implicitHeight: busyColumn.implicitHeight + 48
            radius: Md3.shapeExtraLarge
            color: Md3.surfaceContainerHigh
            border.width: 1
            border.color: Md3.outlineVariant

            ColumnLayout {
                id: busyColumn
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 24
                spacing: 14

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 14

                    Rectangle {
                        implicitWidth: 44
                        implicitHeight: 44
                        radius: 22
                        color: Md3.primaryContainer

                        Md3Icon {
                            anchors.centerIn: parent
                            name: "sync"
                            size: 24
                            color: Md3.onPrimaryContainer
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            Layout.fillWidth: true
                            text: instanceVersion.taskStatus.length > 0 ? instanceVersion.taskStatus
                                                                          : qsTr("Working…")
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.titleMedium
                            font.weight: Font.Medium
                            elide: Text.ElideRight
                        }

                        Text {
                            Layout.fillWidth: true
                            visible: instanceVersion.taskDetails.length > 0
                            text: instanceVersion.taskDetails
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            elide: Text.ElideRight
                        }
                    }
                }

                Md3Progress {
                    Layout.fillWidth: true
                    value: instanceVersion.taskProgress
                }

                Text {
                    visible: instanceVersion.taskProgress >= 0
                    Layout.fillWidth: true
                    text: qsTr("%1%").arg(Math.round(Math.max(0, instanceVersion.taskProgress) * 100))
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.labelSmall
                    horizontalAlignment: Text.AlignRight
                }
            }
        }
    }

    Shortcut {
        sequence: "Esc"
        enabled: root.visible && !versionPicker.opened && !addEmptyDialog.opened
                 && !jsonEditorDialog.opened
                 && !removeConfirmDialog.opened && !revertConfirmDialog.opened
                 && !conflictDialog.opened && !instanceVersion.busy
        onActivated: root.closeRequested()
    }
    Shortcut {
        sequence: "F5"
        enabled: root.visible && !instanceVersion.busy && !versionPicker.opened
                 && !conflictDialog.opened && !addEmptyDialog.opened
                 && !jsonEditorDialog.opened
                 && !removeConfirmDialog.opened && !revertConfirmDialog.opened
        onActivated: instanceVersion.reload()
    }
}
