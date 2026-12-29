import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Full-window Material 3 dialog for creating an instance: Minecraft version,
    mod loader, icon, name, group and target folder.  All data comes from the
    existing version lists through NewInstanceController.
*/
Popup {
    id: root
    objectName: "newInstanceDialog"

    readonly property var controller: launcher.newInstance
    readonly property var loaderOptions: [
        { id: "", label: qsTr("None") },
        { id: "fabric", label: "Fabric" },
        { id: "quilt", label: "Quilt" },
        { id: "forge", label: "Forge" },
        { id: "neoforge", label: "NeoForge" },
        { id: "liteloader", label: "LiteLoader" }
    ]

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(parent ? parent.width - 48 : 1120, 1120)
    height: Math.min(parent ? parent.height - 48 : 780, 800)
    padding: 0
    modal: true
    dim: true
    closePolicy: Popup.NoAutoClose
    focus: true

    Overlay.modal: Rectangle {
        color: Qt.rgba(0, 0, 0, 0.45)
    }

    function create() {
        if (!root.controller.canCreate)
            return;
        if (launcher.commitNewInstance())
            root.close();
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

    function loaderName(id) {
        for (let i = 0; i < loaderOptions.length; i++) {
            if (loaderOptions[i].id === id)
                return loaderOptions[i].label;
        }
        return id;
    }

    onOpened: {
        versionSearch.text = "";
        root.controller.load();
        if (root.controller.mode === "custom")
            nameField.forceInputFocus();
        else if (root.controller.mode === "import")
            importField.forceInputFocus();
        Qt.callLater(versionList.scrollToSelection);
    }
    onClosed: {
        iconPicker.close();
        root.controller.modpackBrowser.close();
    }

    readonly property bool popupOpen: iconPicker.opened || groupMenu.opened || folderMenu.opened
                                       || modpackPanel.popupOpen

    Shortcut {
        sequence: "Esc"
        enabled: root.opened && !root.popupOpen
        onActivated: root.close()
    }
    Shortcut {
        sequence: "Ctrl+Return"
        enabled: root.opened && !root.popupOpen
        onActivated: root.create()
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

            // ---- Header ----------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 28
                Layout.rightMargin: 20
                Layout.topMargin: 20
                Layout.bottomMargin: 12
                spacing: 16

                Rectangle {
                    implicitWidth: 44
                    implicitHeight: 44
                    radius: 22
                    color: Md3.primaryContainer

                    Md3Icon {
                        anchors.centerIn: parent
                        name: "add"
                        size: 24
                        color: Md3.onPrimaryContainer
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("New instance")
                        color: Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.headlineSmall
                        font.weight: Font.Medium
                        elide: Text.ElideRight
                    }

                    Text {
                        Layout.fillWidth: true
                        text: {
                            if (root.controller.mode === "modpack")
                                return qsTr("Browse Modrinth and CurseForge modpacks.");
                            if (root.controller.mode === "import")
                                return qsTr("Import a modpack archive or download link.");
                            return qsTr("Pick a Minecraft version and optionally a mod loader.");
                        }
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodySmall
                        elide: Text.ElideRight
                    }
                }

                Md3IconButton {
                    icon: "close"
                    tooltip: qsTr("Close")
                    onClicked: root.close()
                }
            }

            // ---- Source mode -------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 28
                Layout.rightMargin: 28
                Layout.bottomMargin: 4
                spacing: 8

                Md3Chip {
                    text: qsTr("Custom")
                    icon: "sports_esports"
                    selected: root.controller.mode === "custom"
                    onClicked: root.controller.setMode("custom")
                }

                Md3Chip {
                    text: qsTr("Modpacks")
                    icon: "inventory_2"
                    selected: root.controller.mode === "modpack"
                    onClicked: root.controller.setMode("modpack")
                }

                Md3Chip {
                    text: qsTr("Import")
                    icon: "folder_open"
                    selected: root.controller.mode === "import"
                    onClicked: root.controller.setMode("import")
                }

                Item { Layout.fillWidth: true }

                Md3TextField {
                    Layout.preferredWidth: 260
                    Layout.preferredHeight: 48
                    visible: root.controller.mode !== "custom"
                    label: qsTr("Instance name")
                    containerColor: Md3.surfaceContainerHigh
                    text: root.controller.name
                    onEdited: root.controller.name = text
                    onAccepted: root.create()
                }
            }

            // ---- Body ------------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.leftMargin: 28
                Layout.rightMargin: 28
                Layout.bottomMargin: 12
                spacing: 20
                visible: root.controller.mode === "custom"

                // Version picker
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 10

                    Md3TextField {
                        id: nameField
                        Layout.fillWidth: true
                        label: qsTr("Instance name")
                        leadingIcon: "edit"
                        containerColor: Md3.surfaceContainerHigh
                        text: root.controller.name
                        onEdited: root.controller.name = text
                        onAccepted: root.create()
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Text {
                            text: qsTr("Minecraft version")
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.titleSmall
                            font.weight: Font.DemiBold
                        }

                        Text {
                            text: qsTr("%1 available").arg(root.controller.versions.count)
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.labelSmall
                        }

                        Item { Layout.fillWidth: true }

                        Md3IconButton {
                            icon: "refresh"
                            tooltip: qsTr("Reload versions")
                            enabled: !root.controller.minecraftLoading
                            onClicked: root.controller.refreshMinecraft()
                        }
                    }

                    SearchField {
                        id: versionSearch
                        Layout.fillWidth: true
                        containerColor: Md3.surfaceContainer
                        placeholder: qsTr("Search versions")
                    }

                    Binding {
                        target: root.controller.versions
                        property: "search"
                        value: versionSearch.text
                    }

                    Flow {
                        Layout.fillWidth: true
                        Layout.preferredHeight: implicitHeight
                        spacing: 8

                        Md3Chip {
                            text: qsTr("Releases")
                            selected: root.controller.versions.showReleases
                            onClicked: root.controller.versions.showReleases = !root.controller.versions.showReleases
                        }
                        Md3Chip {
                            text: qsTr("Snapshots")
                            selected: root.controller.versions.showSnapshots
                            onClicked: root.controller.versions.showSnapshots = !root.controller.versions.showSnapshots
                        }
                        Md3Chip {
                            text: qsTr("Old")
                            selected: root.controller.versions.showOld
                            onClicked: root.controller.versions.showOld = !root.controller.versions.showOld
                        }
                        Md3Chip {
                            text: qsTr("Experiments")
                            selected: root.controller.versions.showExperiments
                            onClicked: root.controller.versions.showExperiments = !root.controller.versions.showExperiments
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: Md3.shapeLarge
                        color: Md3.surfaceContainer
                        border.width: 1
                        border.color: Md3.outlineVariant
                        clip: true

                        ListView {
                            id: versionList
                            anchors.fill: parent
                            anchors.margins: 4
                            model: root.controller.versions
                            clip: true
                            spacing: 2
                            activeFocusOnTab: true
                            boundsBehavior: Flickable.StopAtBounds
                            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                            function versionIndex(version) {
                                for (let i = 0; i < count; i++) {
                                    if (root.controller.versions.versionAt(i) === version)
                                        return i;
                                }
                                return -1;
                            }

                            function scrollToSelection() {
                                const i = versionIndex(root.controller.minecraftVersion);
                                if (i >= 0) {
                                    if (currentIndex !== i)
                                        currentIndex = i;
                                    positionViewAtIndex(i, ListView.Center);
                                }
                            }

                            onCountChanged: Qt.callLater(scrollToSelection)
                            onActiveFocusChanged: if (activeFocus) scrollToSelection()
                            Connections {
                                target: root.controller
                                function onMinecraftVersionChanged() { Qt.callLater(versionList.scrollToSelection); }
                            }

                            Keys.onUpPressed: (event) => {
                                if (currentIndex > 0) currentIndex--;
                                event.accepted = true;
                            }
                            Keys.onDownPressed: (event) => {
                                if (currentIndex < count - 1) currentIndex++;
                                event.accepted = true;
                            }
                            Keys.onReturnPressed: (event) => {
                                if (currentIndex >= 0 && currentIndex < count)
                                    root.controller.selectMinecraftVersion(root.controller.versions.versionAt(currentIndex));
                                event.accepted = true;
                            }
                            Keys.onEnterPressed: (event) => {
                                if (currentIndex >= 0 && currentIndex < count)
                                    root.controller.selectMinecraftVersion(root.controller.versions.versionAt(currentIndex));
                                event.accepted = true;
                            }

                            delegate: Item {
                                id: versionRow
                                required property int index
                                required property string version
                                required property string type
                                required property bool recommended

                                width: ListView.view.width
                                height: 52

                                readonly property bool selected: root.controller.minecraftVersion === version
                                readonly property bool focused: versionList.activeFocus
                                                                && versionList.currentIndex === index

                                Accessible.role: Accessible.ListItem
                                Accessible.name: version + ", " + root.typeLabel(type)
                                Accessible.selected: selected
                                Accessible.focusable: true
                                Accessible.onPressAction: {
                                    versionList.forceActiveFocus();
                                    versionList.currentIndex = versionRow.index;
                                    root.controller.selectMinecraftVersion(versionRow.version);
                                }

                                Rectangle {
                                    anchors.fill: parent
                                    anchors.margins: 2
                                    radius: Md3.shapeMedium
                                    color: versionRow.selected ? Md3.secondaryContainer
                                           : hover.containsMouse ? Md3.surfaceContainerHigh
                                                                : "transparent"
                                    border.width: versionRow.focused ? 2 : 0
                                    border.color: Md3.primary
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

                                    Item { Layout.fillWidth: true }

                                    Md3Icon {
                                        visible: versionRow.recommended
                                        name: "star"
                                        size: 18
                                        color: Md3.primary
                                    }
                                }

                                MouseArea {
                                    id: hover
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        versionList.forceActiveFocus();
                                        versionList.currentIndex = versionRow.index;
                                        root.controller.selectMinecraftVersion(versionRow.version);
                                    }
                                }
                            }
                        }

                        EmptyState {
                            anchors.centerIn: parent
                            width: parent.width - 32
                            visible: !root.controller.minecraftLoading && root.controller.versions.count === 0
                            compact: true
                            icon: root.controller.error.length > 0 ? "error" : "search_off"
                            title: root.controller.error.length > 0 ? qsTr("Could not load versions") : qsTr("No versions found")
                            description: root.controller.error.length > 0
                                         ? root.controller.error
                                         : qsTr("Try enabling snapshots or clearing the search.")
                            actionText: qsTr("Reload")
                            actionIcon: "refresh"
                            onActionClicked: root.controller.refreshMinecraft()
                        }

                        Md3Progress {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            anchors.margins: 8
                            visible: root.controller.minecraftLoading
                            value: -1
                        }
                    }
                }

                // Details column
                Flickable {
                    Layout.preferredWidth: Math.max(280, Math.min(340, root.width * 0.32))
                    Layout.fillHeight: true
                    clip: true
                    contentWidth: width
                    contentHeight: details.implicitHeight
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                    ColumnLayout {
                        id: details
                        width: parent.width
                        spacing: 12

                        // Mod loader
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: loaderColumn.implicitHeight + 32
                            radius: Md3.shapeLarge
                            color: Md3.surfaceContainerLow
                            border.width: 1
                            border.color: Md3.outlineVariant

                            ColumnLayout {
                                id: loaderColumn
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 16
                                spacing: 10

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8

                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Mod loader")
                                        color: Md3.onSurface
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.titleSmall
                                        font.weight: Font.DemiBold
                                    }

                                    Md3IconButton {
                                        visible: root.controller.loader.length > 0
                                        icon: "refresh"
                                        tooltip: qsTr("Reload loader versions")
                                        enabled: !root.controller.loaderLoading
                                        onClicked: root.controller.refreshLoader()
                                    }
                                }

                                Flow {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: implicitHeight
                                    spacing: 8

                                    Repeater {
                                        model: root.loaderOptions

                                        Md3Chip {
                                            required property var modelData
                                            text: modelData.label
                                            selected: root.controller.loader === modelData.id
                                            onClicked: root.controller.setLoader(modelData.id)
                                        }
                                    }
                                }

                                Rectangle {
                                    visible: root.controller.loader.length > 0
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 148
                                    radius: Md3.shapeMedium
                                    color: Md3.surfaceContainer
                                    border.width: 1
                                    border.color: Md3.outlineVariant
                                    clip: true

                                    ListView {
                                        id: loaderList
                                        objectName: "newInstanceLoaderList"
                                        anchors.fill: parent
                                        anchors.margins: 4
                                        clip: true
                                        spacing: 2
                                        model: root.controller.loaderVersions
                                        boundsBehavior: Flickable.StopAtBounds
                                        activeFocusOnTab: true
                                        currentIndex: -1
                                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                                        function syncSelection() {
                                            for (let i = 0; i < count; i++) {
                                                if (root.controller.loaderVersions.versionAt(i) === root.controller.loaderVersion) {
                                                    if (currentIndex !== i)
                                                        currentIndex = i;
                                                    return;
                                                }
                                            }
                                            if (count > 0 && (currentIndex < 0 || currentIndex >= count))
                                                currentIndex = 0;
                                            else if (count === 0)
                                                currentIndex = -1;
                                        }

                                        onCountChanged: Qt.callLater(loaderList.syncSelection)
                                        onActiveFocusChanged: if (activeFocus) syncSelection()
                                        onCurrentIndexChanged: {
                                            if (!activeFocus || currentIndex < 0 || currentIndex >= count)
                                                return;
                                            const version = root.controller.loaderVersions.versionAt(currentIndex);
                                            if (version !== root.controller.loaderVersion)
                                                root.controller.selectLoaderVersion(version);
                                        }
                                        Connections {
                                            target: root.controller
                                            function onLoaderVersionChanged() { Qt.callLater(loaderList.syncSelection); }
                                        }
                                        Keys.onUpPressed: (event) => {
                                            if (currentIndex > 0) currentIndex--;
                                            event.accepted = true;
                                        }
                                        Keys.onDownPressed: (event) => {
                                            if (currentIndex < count - 1) currentIndex++;
                                            event.accepted = true;
                                        }
                                        Keys.onReturnPressed: (event) => { syncSelection(); event.accepted = true; }
                                        Keys.onEnterPressed: (event) => { syncSelection(); event.accepted = true; }
                                        Keys.onSpacePressed: (event) => { syncSelection(); event.accepted = true; }

                                        delegate: Item {
                                            id: loaderRow
                                            required property int index
                                            required property string version
                                            required property bool recommended

                                            width: ListView.view.width
                                            height: 40

                                            readonly property bool selected: root.controller.loaderVersion === version
                                            readonly property bool focused: loaderList.activeFocus
                                                                            && loaderList.currentIndex === index

                                            Accessible.role: Accessible.ListItem
                                            Accessible.name: version
                                            Accessible.selected: selected
                                            Accessible.focusable: true
                                            Accessible.onPressAction: {
                                                loaderList.forceActiveFocus();
                                                loaderList.currentIndex = loaderRow.index;
                                                root.controller.selectLoaderVersion(loaderRow.version);
                                            }

                                            Rectangle {
                                                anchors.fill: parent
                                                anchors.margins: 2
                                                radius: Md3.shapeSmall
                                                color: loaderRow.selected ? Md3.secondaryContainer
                                                       : loaderHover.containsMouse ? Md3.surfaceContainerHigh
                                                                                   : "transparent"
                                                border.width: loaderRow.focused ? 2 : 0
                                                border.color: Md3.primary
                                            }

                                            RowLayout {
                                                anchors.fill: parent
                                                anchors.leftMargin: 12
                                                anchors.rightMargin: 8
                                                spacing: 6

                                                Text {
                                                    Layout.fillWidth: true
                                                    text: loaderRow.version
                                                    color: Md3.onSurface
                                                    font.family: Md3.fontFamily
                                                    font.pixelSize: Md3.bodyMedium
                                                    font.weight: loaderRow.selected ? Font.DemiBold : Font.Normal
                                                    elide: Text.ElideRight
                                                }

                                                Md3Icon {
                                                    visible: loaderRow.recommended
                                                    name: "star"
                                                    size: 14
                                                    color: Md3.primary
                                                }
                                            }

                                            MouseArea {
                                                id: loaderHover
                                                anchors.fill: parent
                                                hoverEnabled: true
                                                cursorShape: Qt.PointingHandCursor
                                                onClicked: {
                                                    loaderList.forceActiveFocus();
                                                    loaderList.currentIndex = loaderRow.index;
                                                    root.controller.selectLoaderVersion(loaderRow.version);
                                                }
                                            }
                                        }
                                    }

                                    Text {
                                        anchors.centerIn: parent
                                        width: parent.width - 24
                                        visible: !root.controller.loaderLoading && root.controller.loaderVersions.count === 0
                                        text: qsTr("No versions available for this Minecraft version.")
                                        color: Md3.onSurfaceVariant
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.bodySmall
                                        horizontalAlignment: Text.AlignHCenter
                                        wrapMode: Text.Wrap
                                    }

                                    Md3Progress {
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.bottom: parent.bottom
                                        anchors.margins: 6
                                        visible: root.controller.loaderLoading
                                        value: -1
                                    }
                                }
                            }
                        }

                        // Icon
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: iconRow.implicitHeight + 32
                            radius: Md3.shapeLarge
                            color: Md3.surfaceContainerLow
                            border.width: 1
                            border.color: Md3.outlineVariant

                            RowLayout {
                                id: iconRow
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 16
                                spacing: 14

                                Rectangle {
                                    implicitWidth: 56
                                    implicitHeight: 56
                                    radius: Md3.shapeMedium
                                    color: Md3.surfaceContainerHighest
                                    clip: true

                                    Image {
                                        anchors.fill: parent
                                        anchors.margins: 4
                                        sourceSize.width: 48
                                        sourceSize.height: 48
                                        fillMode: Image.PreserveAspectFit
                                        source: "image://spikyicon/key/" + encodeURIComponent(root.controller.iconKey)
                                                + "?r=" + launcher.iconRevision
                                    }
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2

                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Instance icon")
                                        color: Md3.onSurface
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.titleSmall
                                        font.weight: Font.DemiBold
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: root.controller.iconKey
                                        color: Md3.onSurfaceVariant
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.bodySmall
                                        elide: Text.ElideRight
                                    }
                                }

                                Md3Button {
                                    text: qsTr("Change")
                                    variant: "tonal"
                                    onClicked: iconPicker.open()
                                }
                            }
                        }

                        // Group
                        Md3TextField {
                            id: groupField
                            Layout.fillWidth: true
                            label: qsTr("Group")
                            leadingIcon: "folder"
                            trailingIcon: root.controller.groups.length > 0 ? "expand_more" : ""
                            containerColor: Md3.surfaceContainerHigh
                            text: root.controller.group
                            onEdited: root.controller.group = text
                            onTrailingClicked: groupMenu.openAnchored(groupField)
                        }

                        // Folder
                        Md3TextField {
                            id: folderField
                            Layout.fillWidth: true
                            label: qsTr("Instance folder")
                            leadingIcon: "folder_open"
                            trailingIcon: "expand_more"
                            readOnly: true
                            cursorPosition: 0
                            containerColor: Md3.surfaceContainerHigh
                            text: root.controller.targetDir
                            onTrailingClicked: folderMenu.openAnchored(folderField)
                            onAccepted: folderMenu.openAnchored(folderField)
                        }

                        Item { Layout.preferredHeight: 4 }
                    }
                }
            }

            // ---- Modpack browser -------------------------------------------
            ModpackBrowserPanel {
                id: modpackPanel
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.leftMargin: 28
                Layout.rightMargin: 28
                Layout.bottomMargin: 12
                visible: root.controller.mode === "modpack"
                browser: root.controller.modpackBrowser
            }

            // ---- Import modpack --------------------------------------------
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.leftMargin: 28
                Layout.rightMargin: 28
                Layout.bottomMargin: 12
                spacing: 14
                visible: root.controller.mode === "import"

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Import a modpack")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.titleLarge
                    font.weight: Font.DemiBold
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Choose a local .zip or .mrpack archive, or paste a direct download link to a modpack.")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyMedium
                    wrapMode: Text.Wrap
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Md3TextField {
                        id: importField
                        Layout.fillWidth: true
                        label: qsTr("Modpack file or URL")
                        leadingIcon: "link"
                        placeholderText: "https://example.com/modpack.mrpack"
                        showClearButton: true
                        containerColor: Md3.surfaceContainerHigh
                        text: root.controller.importSource
                        onEdited: root.controller.importSource = text
                        onAccepted: if (root.controller.canCreate) root.create()
                    }

                    Md3Button {
                        text: qsTr("Browse…")
                        icon: "folder_open"
                        variant: "tonal"
                        onClicked: root.controller.browseImportFile()
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: importNotice.implicitHeight + 28
                    radius: Md3.shapeLarge
                    color: Md3.surfaceContainerLow
                    border.width: 1
                    border.color: Md3.outlineVariant

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 12

                        Md3Icon {
                            name: "info"
                            size: 22
                            color: Md3.onSurfaceVariant
                        }

                        Text {
                            id: importNotice
                            Layout.fillWidth: true
                            text: qsTr("Supported formats include MultiMC exports, Modrinth .mrpack packs and CurseForge modpack archives. The instance name is filled in from the file name and can be edited above.")
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            lineHeight: 1.3
                            wrapMode: Text.Wrap
                        }
                    }
                }

                Item { Layout.fillHeight: true }
            }

            // ---- Footer ----------------------------------------------------
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: Md3.outlineVariant
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 28
                Layout.rightMargin: 20
                Layout.topMargin: 14
                Layout.bottomMargin: 18
                spacing: 12

                Md3Icon {
                    name: root.controller.error.length > 0 ? "error" : "info"
                    size: 18
                    color: root.controller.error.length > 0 ? Md3.error : Md3.onSurfaceVariant
                }

                Text {
                    Layout.fillWidth: true
                    text: {
                        if (root.controller.error.length > 0)
                            return root.controller.error;
                        if (root.controller.mode === "modpack") {
                            const browser = root.controller.modpackBrowser;
                            if (browser.selectedName.length > 0) {
                                return browser.selectedVersionName.length > 0
                                       ? qsTr("%1 · %2").arg(browser.selectedName).arg(browser.selectedVersionName)
                                       : browser.selectedName;
                            }
                            return qsTr("Select a modpack and version to install");
                        }
                        if (root.controller.mode === "import") {
                            return root.controller.importSource.length > 0
                                   ? qsTr("Importing %1").arg(root.controller.importSource)
                                   : qsTr("Choose a modpack file or enter a direct link");
                        }
                        if (root.controller.minecraftVersion.length > 0) {
                            return root.controller.loader.length > 0
                                   ? qsTr("Minecraft %1 with %2").arg(root.controller.minecraftVersion).arg(root.loaderName(root.controller.loader))
                                   : qsTr("Minecraft %1").arg(root.controller.minecraftVersion);
                        }
                        return qsTr("Select a Minecraft version");
                    }
                    color: root.controller.error.length > 0 ? Md3.error : Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    elide: Text.ElideRight
                }

                Md3Button {
                    text: qsTr("Cancel")
                    variant: "text"
                    onClicked: root.close()
                }

                Md3Button {
                    text: qsTr("Create")
                    icon: root.controller.mode === "custom" ? "add" : "download"
                    enabled: root.controller.canCreate
                    onClicked: root.create()
                }
            }
        }
    }

    // ---- Icon picker -------------------------------------------------------
    Popup {
        id: iconPicker
        objectName: "newInstanceIconPicker"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(parent ? parent.width - 64 : 560, 560)
        height: Math.min(parent ? parent.height - 64 : 520, 520)
        padding: 0
        modal: true
        dim: true
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        background: Rectangle {
            color: Md3.surfaceContainerHigh
            radius: Md3.shapeExtraLarge
            border.width: 1
            border.color: Md3.outlineVariant
        }

        contentItem: Item {
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 20
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Choose an icon")
                        color: Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.titleLarge
                        font.weight: Font.DemiBold
                    }

                    Md3IconButton {
                        icon: "close"
                        tooltip: qsTr("Close")
                        onClicked: iconPicker.close()
                    }
                }

                SearchField {
                    id: iconSearch
                    Layout.fillWidth: true
                    placeholder: qsTr("Search icons")
                }

                Binding {
                    target: root.controller.icons
                    property: "search"
                    value: iconSearch.text
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: Md3.shapeLarge
                    color: Md3.surfaceContainer
                    border.width: 1
                    border.color: Md3.outlineVariant
                    clip: true

                    GridView {
                        id: iconGrid
                        objectName: "newInstanceIconGrid"
                        anchors.fill: parent
                        anchors.margins: 8
                        clip: true
                        cellWidth: 76
                        cellHeight: 76
                        model: root.controller.icons
                        activeFocusOnTab: true
                        currentIndex: -1

                        function syncSelection() {
                            for (let i = 0; i < count; i++) {
                                if (root.controller.icons.keyAt(i) === root.controller.iconKey) {
                                    if (currentIndex !== i)
                                        currentIndex = i;
                                    return;
                                }
                            }
                            if (count > 0 && (currentIndex < 0 || currentIndex >= count))
                                currentIndex = 0;
                            else if (count === 0)
                                currentIndex = -1;
                        }

                        function activateCurrent() {
                            if (currentIndex < 0 || currentIndex >= count)
                                return;
                            root.controller.iconKey = root.controller.icons.keyAt(currentIndex);
                            iconPicker.close();
                        }

                        onCountChanged: Qt.callLater(iconGrid.syncSelection)
                        onActiveFocusChanged: if (activeFocus) syncSelection()
                        onCurrentIndexChanged: {
                            if (!activeFocus || currentIndex < 0 || currentIndex >= count)
                                return;
                            root.controller.iconKey = root.controller.icons.keyAt(currentIndex);
                        }
                        Connections {
                            target: root.controller
                            function onIconKeyChanged() { Qt.callLater(iconGrid.syncSelection); }
                        }
                        Keys.onLeftPressed: (event) => {
                            if (currentIndex > 0) currentIndex--;
                            event.accepted = true;
                        }
                        Keys.onRightPressed: (event) => {
                            if (currentIndex < count - 1) currentIndex++;
                            event.accepted = true;
                        }
                        Keys.onUpPressed: (event) => {
                            const cols = Math.max(1, Math.floor(width / Math.max(1, cellWidth)));
                            if (currentIndex >= cols) currentIndex -= cols;
                            event.accepted = true;
                        }
                        Keys.onDownPressed: (event) => {
                            const cols = Math.max(1, Math.floor(width / Math.max(1, cellWidth)));
                            if (currentIndex + cols < count) currentIndex += cols;
                            event.accepted = true;
                        }
                        Keys.onReturnPressed: (event) => { activateCurrent(); event.accepted = true; }
                        Keys.onEnterPressed: (event) => { activateCurrent(); event.accepted = true; }
                        Keys.onSpacePressed: (event) => { activateCurrent(); event.accepted = true; }

                        delegate: Item {
                            id: iconCell
                            required property int index
                            required property string iconKey
                            required property string name
                            required property bool builtin

                            width: iconGrid.cellWidth
                            height: iconGrid.cellHeight

                            readonly property bool selected: root.controller.iconKey === iconKey
                            readonly property bool focused: iconGrid.activeFocus
                                                            && iconGrid.currentIndex === index

                            Accessible.role: Accessible.ListItem
                            Accessible.name: name.length > 0 ? name : iconKey
                            Accessible.selected: selected
                            Accessible.focusable: true
                            Accessible.onPressAction: {
                                iconGrid.forceActiveFocus();
                                iconGrid.currentIndex = iconCell.index;
                                iconGrid.activateCurrent();
                            }

                            Rectangle {
                                anchors.fill: parent
                                anchors.margins: 5
                                radius: Md3.shapeMedium
                                color: iconCell.selected ? Md3.secondaryContainer
                                       : iconHover.containsMouse ? Md3.surfaceContainerHigh
                                                                 : "transparent"
                                border.width: iconCell.selected || iconCell.focused ? 2 : 0
                                border.color: Md3.primary
                            }

                            Image {
                                anchors.centerIn: parent
                                width: 40
                                height: 40
                                sourceSize.width: 40
                                sourceSize.height: 40
                                fillMode: Image.PreserveAspectFit
                                source: "image://spikyicon/key/" + encodeURIComponent(iconCell.iconKey)
                                        + "?r=" + launcher.iconRevision
                            }

                            MouseArea {
                                id: iconHover
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    iconGrid.forceActiveFocus();
                                    iconGrid.currentIndex = iconCell.index;
                                    root.controller.iconKey = iconCell.iconKey;
                                    iconPicker.close();
                                }
                            }
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        width: parent.width - 32
                        visible: root.controller.icons.count === 0
                        text: qsTr("No icons match the search.")
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodyMedium
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                    }
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Custom icons can be added from the instance's context menu later.")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    wrapMode: Text.Wrap
                }
            }
        }

        onOpened: {
            iconSearch.text = "";
            iconSearch.forceInputFocus();
            Qt.callLater(iconGrid.syncSelection);
        }
    }

    // ---- Menus -------------------------------------------------------------
    Md3Menu {
        id: groupMenu
        items: [{ text: qsTr("No group"), icon: "block" }].concat(
                   root.controller.groups.map(function (group) {
                       return { text: group, icon: "folder" };
                   }))
        onTriggered: function (index) {
            root.controller.group = index === 0 ? "" : root.controller.groups[index - 1];
        }
    }

    Md3Menu {
        id: folderMenu
        items: root.controller.instanceDirs.map(function (entry) {
            return { text: entry.label, icon: "folder_open" };
        })
        onTriggered: function (index) {
            root.controller.targetDir = root.controller.instanceDirs[index].path;
        }
    }

    enter: Transition {
        ParallelAnimation {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 180; easing.type: Easing.OutCubic }
            NumberAnimation { property: "scale"; from: 0.96; to: 1; duration: 180; easing.type: Easing.OutCubic }
        }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 120; easing.type: Easing.InCubic }
    }
}
