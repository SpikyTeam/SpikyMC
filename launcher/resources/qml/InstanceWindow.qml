import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"
import "pages"

/*!
    Root of the Material 3 instance window.

    Pages and their folder models are created the first time they are opened,
    so the window starts quickly even for instances with large mod, world or
    screenshot folders.  A navigation rail is used on wide windows and a
    scrollable tab strip on narrow ones.
*/
Rectangle {
    id: root

    color: Md3.surface

    property int pageIndex: 0
    property bool compact: width < 900
    property bool railExtended: width >= 1280
    property bool ready: false
    property bool settingsOpen: false
    property bool versionOpen: false
    property bool resourceBrowserActive: false
    property bool resourceDialogShouldOpen: false
    property var visitedPages: ["overview"]

    readonly property bool pageDialogOpen:
        (modsLoader.item !== null && modsLoader.item.dialogOpen)
        || (resourcePacksLoader.item !== null && resourcePacksLoader.item.dialogOpen)
        || (shaderPacksLoader.item !== null && shaderPacksLoader.item.dialogOpen)
        || (dataPacksLoader.item !== null && dataPacksLoader.item.dialogOpen)
        || (worldsLoader.item !== null && worldsLoader.item.dialogOpen)
        || (screenshotsLoader.item !== null && screenshotsLoader.item.dialogOpen)
        || (serversLoader.item !== null && serversLoader.item.dialogOpen)

    readonly property bool shortcutsEnabled: !root.settingsOpen && !root.versionOpen
                                             && !(resourceDownloadLoader.item !== null
                                                  && resourceDownloadLoader.item.opened)
                                             && !errorDialog.opened
                                             && !moreMenu.opened
                                             && !root.pageDialogOpen

    onPageIndexChanged: {
        const destination = root.destinations[root.pageIndex];
        if (!destination)
            return;
        const id = destination.id;
        if (root.visitedPages.indexOf(id) === -1) {
            const visited = root.visitedPages.slice();
            visited.push(id);
            root.visitedPages = visited;
            return;
        }
        // Folder models load fresh data on creation; only reload them when
        // revisiting a page that is already alive.
        if (id === "screenshots")
            instanceWindow.screenshots.refresh();
        else if (id === "servers")
            instanceWindow.servers.reload();
        else if (id === "worlds")
            instanceWindow.worlds.refresh();
    }

    function showResourceDialog() {
        if (!resourceDownloadLoader.item || !root.resourceDialogShouldOpen)
            return;
        root.resourceDialogShouldOpen = false;
        resourceDownloadLoader.item.controller = instanceWindow.resourceBrowser;
        resourceDownloadLoader.item.open();
    }

    function openResourceBrowser() {
        root.resourceDialogShouldOpen = true;
        root.resourceBrowserActive = true;
        if (resourceDownloadLoader.item !== null)
            root.showResourceDialog();
    }

    readonly property var destinations: [
        { id: "overview", label: qsTr("Overview"), icon: "info" },
        { id: "log", label: qsTr("Log"), icon: "terminal" },
        { id: "mods", label: qsTr("Mods"), icon: "deployed_code" },
        { id: "resourcepacks", label: qsTr("Resource packs"), icon: "inventory_2" },
        { id: "shaderpacks", label: qsTr("Shader packs"), icon: "palette" },
        { id: "datapacks", label: qsTr("Data packs"), icon: "grid_view" },
        { id: "worlds", label: qsTr("Worlds"), icon: "map" },
        { id: "screenshots", label: qsTr("Screenshots"), icon: "photo_camera" },
        { id: "servers", label: qsTr("Servers"), icon: "lan" }
    ]

    function indexForPage(pageId) {
        for (let i = 0; i < destinations.length; i++) {
            if (destinations[i].id === pageId)
                return i;
        }
        return 0;
    }

    function showPage(pageId) {
        root.pageIndex = root.indexForPage(pageId);
    }

    Component.onCompleted: {
        const pending = instanceWindow.takePendingPage();
        if (pending.length > 0)
            root.showPage(pending);
        root.ready = true;
    }

    Connections {
        target: instanceWindow
        function onPageRequested(pageId) {
            root.showPage(pageId);
        }
        function onToastRequested(message) {
            toast.showMessage(message);
        }
        function onErrorOccurred(title, message) {
            errorDialog.errorTitle = title;
            errorDialog.errorMessage = message;
            errorDialog.open();
        }
    }

    Item {
        id: mainView
        anchors.fill: parent
        visible: !root.settingsOpen && !root.versionOpen
        enabled: visible

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

        // ---- Header ---------------------------------------------------------
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.max(root.compact ? 88 : 96,
                                            headerRow.implicitHeight + (root.compact ? 20 : 28))
            color: Md3.surface

            RowLayout {
                id: headerRow
                anchors.fill: parent
                anchors.leftMargin: root.compact ? 12 : 20
                anchors.rightMargin: 12
                spacing: root.compact ? 10 : 16

                Rectangle {
                    implicitWidth: root.compact ? 48 : 64
                    implicitHeight: root.compact ? 48 : 64
                    radius: Md3.shapeLarge
                    color: Md3.surfaceContainerHighest
                    clip: true

                    Image {
                        id: instanceIcon
                        anchors.fill: parent
                        source: "image://spikyicon/" + encodeURIComponent(instanceWindow.instanceId)
                                + "?r=" + instanceWindow.iconRevision
                        sourceSize: Qt.size(160, 160)
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                        mipmap: true
                        visible: status === Image.Ready
                    }

                    Md3Icon {
                        visible: !instanceIcon.visible
                        anchors.centerIn: parent
                        name: "sports_esports"
                        size: 30
                        color: Md3.onSurfaceVariant
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Text {
                        Layout.fillWidth: true
                        text: instanceWindow.name
                        color: Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: root.compact ? Md3.titleLarge : Md3.headlineSmall
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }

                    Flow {
                        id: badgesFlow
                        Layout.fillWidth: true
                        spacing: 6

                        Rectangle {
                            visible: instanceWindow.minecraftVersion.length > 0
                            implicitWidth: versionText.implicitWidth + 16
                            implicitHeight: 24
                            radius: 7
                            color: Md3.surfaceContainerHighest

                            Text {
                                id: versionText
                                anchors.centerIn: parent
                                text: instanceWindow.minecraftVersion
                                color: Md3.onSurfaceVariant
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.labelMedium
                                font.weight: Font.Medium
                            }
                        }

                        Rectangle {
                            visible: instanceWindow.loader.length > 0
                            implicitWidth: loaderText.width + 16
                            implicitHeight: 24
                            radius: 7
                            color: Md3.tertiaryContainer

                            Text {
                                id: loaderText
                                anchors.centerIn: parent
                                width: Math.min(implicitWidth, 140)
                                text: instanceWindow.loader
                                color: Md3.onTertiaryContainer
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.labelMedium
                                font.weight: Font.Medium
                                elide: Text.ElideRight
                            }
                        }

                        Rectangle {
                            visible: instanceWindow.group.length > 0
                            implicitWidth: groupText.width + 16
                            implicitHeight: 24
                            radius: 7
                            color: Md3.secondaryContainer

                            Text {
                                id: groupText
                                anchors.centerIn: parent
                                width: Math.min(implicitWidth, 140)
                                text: instanceWindow.group
                                color: Md3.onSecondaryContainer
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.labelMedium
                                font.weight: Font.Medium
                                elide: Text.ElideRight
                            }
                        }

                        Text {
                            width: Math.min(implicitWidth, 180)
                            text: instanceWindow.runStatus
                            color: instanceWindow.launching ? Md3.primary
                                   : (instanceWindow.running ? Md3.success
                                      : (instanceWindow.broken ? Md3.error : Md3.onSurfaceVariant))
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            elide: Text.ElideRight
                        }
                    }
                }

                Md3Button {
                    id: playButton
                    text: (instanceWindow.running || instanceWindow.launching) ? qsTr("Stop") : qsTr("Play")
                    icon: (instanceWindow.running || instanceWindow.launching) ? "stop" : "play_arrow"
                    variant: "filled"
                    enabled: instanceWindow.running || instanceWindow.launching || instanceWindow.canLaunch
                    onClicked: {
                        if (instanceWindow.running || instanceWindow.launching)
                            instanceWindow.stop();
                        else
                            instanceWindow.launch();
                    }
                }

                Md3IconButton {
                    visible: !root.compact
                    icon: "restart_alt"
                    tooltip: qsTr("Restart")
                    accessibleName: qsTr("Restart instance")
                    variant: "outlined"
                    enabled: !instanceWindow.launching
                    onClicked: instanceWindow.restart()
                }

                Md3IconButton {
                    id: moreButton
                    icon: "more_vert"
                    tooltip: qsTr("More actions")
                    accessibleName: tooltip
                    onClicked: moreMenu.openAnchored(moreButton)
                }
            }
        }

        // Launch progress bar directly below the header.
        Md3Progress {
            Layout.fillWidth: true
            Layout.preferredHeight: instanceWindow.launching ? 4 : 0
            visible: instanceWindow.launching
            value: instanceWindow.launchProgress
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            Md3NavigationRail {
                visible: !root.compact
                Layout.fillHeight: true
                extended: root.railExtended
                items: root.destinations
                currentIndex: root.pageIndex
                showAccount: false
                onActivated: (index) => root.pageIndex = index
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                // Compact page switcher.
                Flickable {
                    id: compactTabsFlick
                    visible: root.compact
                    Layout.fillWidth: true
                    Layout.preferredHeight: 56
                    contentWidth: compactTabs.width + 24
                    contentHeight: height
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds

                    Row {
                        id: compactTabs
                        anchors.verticalCenter: parent.verticalCenter
                        x: 12
                        spacing: 8

                        Repeater {
                            model: root.destinations

                            delegate: Md3Chip {
                                id: tabChip
                                required property var modelData
                                required property int index
                                text: modelData.label
                                icon: modelData.icon
                                selected: root.pageIndex === index
                                onClicked: root.pageIndex = index

                                onSelectedChanged: {
                                    if (!selected || !root.compact)
                                        return;
                                    Qt.callLater(function() {
                                        const viewLeft = compactTabsFlick.contentX;
                                        const viewRight = viewLeft + compactTabsFlick.width;
                                        const tabLeft = compactTabs.x + tabChip.x;
                                        const tabRight = tabLeft + tabChip.width;
                                        if (tabLeft < viewLeft)
                                            compactTabsFlick.contentX = Math.max(0, tabLeft - 12);
                                        else if (tabRight > viewRight)
                                            compactTabsFlick.contentX = Math.min(compactTabsFlick.contentWidth - compactTabsFlick.width,
                                                                                  tabRight - compactTabsFlick.width + 12);
                                    });
                                }
                            }
                        }
                    }
                }

                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: root.pageIndex

                    Loader {
                        id: overviewLoader
                        active: root.pageIndex === 0 || root.visitedPages.indexOf("overview") !== -1
                        sourceComponent: Component { InstanceOverviewPage { } }
                    }
                    Loader {
                        id: consoleLoader
                        active: root.pageIndex === 1 || root.visitedPages.indexOf("log") !== -1
                        sourceComponent: Component { InstanceConsolePage { } }
                    }
                    Loader {
                        id: modsLoader
                        active: root.pageIndex === 2 || root.visitedPages.indexOf("mods") !== -1
                        sourceComponent: Component {
                            ResourceListPage {
                                pageTitle: qsTr("Mods")
                                pageIcon: "deployed_code"
                                model: instanceWindow.mods
                                kind: "mods"
                                emptyTitle: qsTr("No mods installed")
                                emptyDescription: qsTr("Drop mod files into the folder or add them from disk. Mods are loaded by the instance's mod loader.")
                            }
                        }
                    }
                    Loader {
                        id: resourcePacksLoader
                        active: root.pageIndex === 3 || root.visitedPages.indexOf("resourcepacks") !== -1
                        sourceComponent: Component {
                            ResourceListPage {
                                pageTitle: qsTr("Resource packs")
                                pageIcon: "inventory_2"
                                model: instanceWindow.resourcePacks
                                kind: "resourcepacks"
                                emptyTitle: qsTr("No resource packs")
                                emptyDescription: qsTr("Resource packs change textures, sounds and models. Add one from disk or drop it into the folder.")
                            }
                        }
                    }
                    Loader {
                        id: shaderPacksLoader
                        active: root.pageIndex === 4 || root.visitedPages.indexOf("shaderpacks") !== -1
                        sourceComponent: Component {
                            ResourceListPage {
                                pageTitle: qsTr("Shader packs")
                                pageIcon: "palette"
                                model: instanceWindow.shaderPacks
                                kind: "shaderpacks"
                                emptyTitle: qsTr("No shader packs")
                                emptyDescription: qsTr("Shader packs require a compatible renderer such as Iris or OptiFine.")
                            }
                        }
                    }
                    Loader {
                        id: dataPacksLoader
                        active: root.pageIndex === 5 || root.visitedPages.indexOf("datapacks") !== -1
                        sourceComponent: Component {
                            ResourceListPage {
                                pageTitle: qsTr("Data packs")
                                pageIcon: "grid_view"
                                model: instanceWindow.dataPacks
                                kind: "datapacks"
                                emptyTitle: qsTr("No data packs")
                                emptyDescription: qsTr("Data packs add recipes, advancements, loot tables and more to the world.")
                            }
                        }
                    }
                    Loader {
                        id: worldsLoader
                        active: root.pageIndex === 6 || root.visitedPages.indexOf("worlds") !== -1
                        sourceComponent: Component { WorldsPage { } }
                    }
                    Loader {
                        id: screenshotsLoader
                        active: root.pageIndex === 7 || root.visitedPages.indexOf("screenshots") !== -1
                        sourceComponent: Component { ScreenshotsPage { } }
                    }
                    Loader {
                        id: serversLoader
                        active: root.pageIndex === 8 || root.visitedPages.indexOf("servers") !== -1
                        sourceComponent: Component { ServersPage { } }
                    }
                }
            }
        }
        }
    }

    // ---- Instance settings overlay -----------------------------------------
    Loader {
        id: settingsLoader
        anchors.fill: parent
        active: root.settingsOpen
        visible: active
        enabled: !root.versionOpen
        source: "pages/InstanceSettingsView.qml"
        onLoaded: {
            item.closeRequested.connect(function() { root.settingsOpen = false; });
            item.versionRequested.connect(function() { root.versionOpen = true; });
            item.suspended = Qt.binding(function() { return root.versionOpen; });
        }
    }

    // ---- Version & loader overlay ------------------------------------------
    Loader {
        id: versionLoader
        anchors.fill: parent
        active: root.versionOpen
        visible: active
        source: "pages/InstanceVersionView.qml"
        onLoaded: item.closeRequested.connect(function() { root.versionOpen = false; })
    }

    // ---- Global snackbar ---------------------------------------------------
    Md3Snackbar {
        id: toast
    }

    // ---- Overflow menu -----------------------------------------------------
    Md3Menu {
        id: moreMenu
        items: [
            { text: qsTr("Open instance folder"), icon: "folder_open" },
            { text: qsTr("Open .minecraft folder"), icon: "folder" },
            { text: qsTr("Open logs folder"), icon: "description" },
            { text: qsTr("Open screenshots folder"), icon: "photo_camera" },
            { separator: true },
            { text: qsTr("Version & loader…"), icon: "view_list" },
            { text: qsTr("All instance settings…"), icon: "settings" },
            { separator: true },
            { text: qsTr("Close window"), icon: "close" }
        ]
        onTriggered: (index) => {
            switch (index) {
            case 0: instanceWindow.openFolder(); break;
            case 1: instanceWindow.openMinecraftFolder(); break;
            case 2: instanceWindow.openLogsFolder(); break;
            case 3: instanceWindow.openScreenshotsFolder(); break;
            case 5: root.versionOpen = true; break;
            case 6: root.settingsOpen = true; break;
            case 8: instanceWindow.requestClose(); break;
            }
        }
    }

    // ---- Resource download browser -----------------------------------------
    Connections {
        target: instanceWindow
        function onResourceBrowserRequested() {
            root.openResourceBrowser();
        }
    }

    Loader {
        id: resourceDownloadLoader
        active: root.resourceBrowserActive
        source: "pages/ResourceDownloadDialog.qml"
        onLoaded: root.showResourceDialog()
    }

    // ---- Error dialog ------------------------------------------------------
    Md3Dialog {
        id: errorDialog
        property string errorTitle: qsTr("Something went wrong")
        property string errorMessage: ""

        title: errorTitle
        description: errorMessage
        confirmText: qsTr("Close")
        cancelText: ""
        onConfirmed: { }
    }

    // ---- Shortcuts ---------------------------------------------------------
    Shortcut { sequence: "Ctrl+1"; enabled: root.shortcutsEnabled; onActivated: root.pageIndex = 0 }
    Shortcut { sequence: "Ctrl+2"; enabled: root.shortcutsEnabled; onActivated: root.pageIndex = 1 }
    Shortcut { sequence: "Ctrl+3"; enabled: root.shortcutsEnabled; onActivated: root.pageIndex = 2 }
    Shortcut { sequence: "Ctrl+4"; enabled: root.shortcutsEnabled; onActivated: root.pageIndex = 3 }
    Shortcut { sequence: "Ctrl+5"; enabled: root.shortcutsEnabled; onActivated: root.pageIndex = 4 }
    Shortcut { sequence: "Ctrl+6"; enabled: root.shortcutsEnabled; onActivated: root.pageIndex = 5 }
    Shortcut { sequence: "Ctrl+7"; enabled: root.shortcutsEnabled; onActivated: root.pageIndex = 6 }
    Shortcut { sequence: "Ctrl+8"; enabled: root.shortcutsEnabled; onActivated: root.pageIndex = 7 }
    Shortcut { sequence: "Ctrl+9"; enabled: root.shortcutsEnabled; onActivated: root.pageIndex = 8 }
    Shortcut { sequence: "Ctrl+W"; enabled: root.shortcutsEnabled; onActivated: instanceWindow.requestClose() }
    Shortcut { sequence: "Ctrl+Tab"; enabled: root.shortcutsEnabled; onActivated: root.pageIndex = (root.pageIndex + 1) % root.destinations.length }
    Shortcut { sequence: "Ctrl+Shift+Tab"; enabled: root.shortcutsEnabled; onActivated: root.pageIndex = (root.pageIndex + root.destinations.length - 1) % root.destinations.length }
}
