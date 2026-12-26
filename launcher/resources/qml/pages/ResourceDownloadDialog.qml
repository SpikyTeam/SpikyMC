import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Material 3 browser for downloading mods, resource packs, shader packs and
    data packs from Modrinth and CurseForge.  The controller performs search,
    version filtering, dependency resolution and installation.
*/
Popup {
    id: root
    objectName: "resourceDownloadDialog"

    property var controller: null
    property bool compact: width < 900

    readonly property var currentVersion: {
        if (!controller || controller.selectedVersionIndex < 0 ||
            controller.selectedVersionIndex >= controller.versions.length)
            return null;
        return controller.versions[controller.selectedVersionIndex];
    }

    parent: Overlay.overlay
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    width: Math.min(parent ? parent.width - 48 : 1180, 1180)
    height: Math.min(parent ? parent.height - 48 : 800, 800)
    padding: 0
    modal: true
    dim: true
    focus: true
    closePolicy: Popup.NoAutoClose

    Overlay.modal: Rectangle {
        color: Qt.rgba(0, 0, 0, 0.45)
    }

    background: null

    function requestClose() {
        if (controller && controller.busy)
            return;
        root.close();
    }

    onOpened: {
        searchTimer.stop();
        if (controller) {
            searchField.text = controller.query;
            searchField.forceInputFocus();
        }
    }

    onClosed: {
        searchTimer.stop();
        if (controller)
            controller.close();
    }

    Connections {
        target: root.controller
        ignoreUnknownSignals: true
        function onOpenRequested() {
            root.open();
        }
        function onInstallSucceeded() {
            root.close();
        }
    }

    Shortcut {
        sequence: "Esc"
        enabled: root.opened && !reviewDialog.opened && !(controller && controller.busy)
        onActivated: root.requestClose()
    }

    Timer {
        id: searchTimer
        interval: 350
        repeat: false
        onTriggered: {
            if (root.controller)
                root.controller.search(searchField.text);
        }
    }

    contentItem: Rectangle {
        color: Md3.surfaceContainerHigh
        radius: Md3.shapeExtraLarge
        clip: true

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // ---- Header ----------------------------------------------------
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 72
                color: Md3.surfaceContainerHigh

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 20
                    anchors.rightMargin: 12
                    spacing: 14

                    Rectangle {
                        implicitWidth: 42
                        implicitHeight: 42
                        radius: 21
                        color: Md3.primaryContainer

                        Md3Icon {
                            anchors.centerIn: parent
                            name: "cloud"
                            size: 22
                            color: Md3.onPrimaryContainer
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1

                        Text {
                            Layout.fillWidth: true
                            text: root.controller
                                  ? qsTr("Add %1").arg(root.controller.resourceLabel)
                                  : qsTr("Browse resources")
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.titleLarge
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }

                        Text {
                            Layout.fillWidth: true
                            text: root.controller
                                  ? [root.controller.instanceName, root.controller.minecraftVersion,
                                     root.controller.loaderLabel].filter(function(part) {
                                         return part && part.length > 0;
                                     }).join(" · ")
                                  : ""
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            elide: Text.ElideRight
                        }
                    }

                    Md3Button {
                        visible: !root.compact
                        text: qsTr("From file")
                        icon: "add"
                        variant: "text"
                        enabled: root.controller && !root.controller.busy
                        onClicked: root.controller.installFromDisk()
                    }

                    Md3IconButton {
                        visible: root.compact
                        icon: "add"
                        tooltip: qsTr("Add from file")
                        enabled: root.controller && !root.controller.busy
                        onClicked: root.controller.installFromDisk()
                    }

                    Md3IconButton {
                        icon: "close"
                        tooltip: qsTr("Close")
                        accessibleName: tooltip
                        enabled: root.controller && !root.controller.busy
                        onClicked: root.requestClose()
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: Md3.outlineVariant
            }

            // ---- Search, provider and sorting -----------------------------
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.rightMargin: 16
                Layout.topMargin: 12
                Layout.bottomMargin: 8
                spacing: 10

                Flow {
                    Layout.maximumWidth: root.compact ? 170 : 240
                    Layout.preferredWidth: root.compact ? 170 : 220
                    Layout.preferredHeight: implicitHeight
                    spacing: 8

                    Repeater {
                        model: root.controller ? root.controller.providers : []

                        Md3Chip {
                            required property var modelData
                            text: modelData.name
                            selected: root.controller && root.controller.provider === modelData.id
                            enabled: root.controller && !root.controller.busy
                            onClicked: root.controller.setProvider(modelData.id)
                        }
                    }
                }

                SearchField {
                    id: searchField
                    Layout.fillWidth: true
                    containerColor: Md3.surfaceContainer
                    placeholder: root.controller
                                 ? qsTr("Search %1 on %2").arg(root.controller.resourceLabel)
                                       .arg(root.controller.provider === "curseforge" ? "CurseForge" : "Modrinth")
                                 : qsTr("Search")
                    enabled: root.controller && !root.controller.busy
                    onTextChanged: {
                        if (root.opened && root.controller && text !== root.controller.query)
                            searchTimer.restart();
                    }
                    onAccepted: {
                        searchTimer.stop();
                        if (root.controller)
                            root.controller.search(text);
                    }
                }

                Md3ComboBox {
                    Layout.preferredWidth: root.compact ? 170 : 230
                    label: qsTr("Sort")
                    model: root.controller ? root.controller.sortOptions : []
                    textRole: "label"
                    currentIndex: root.controller ? root.controller.sortIndex : -1
                    syncIndexOnActivate: false
                    enabled: root.controller && !root.controller.busy
                    onActivated: (index) => {
                        if (root.controller)
                            root.controller.setSortIndex(index);
                    }
                }

                Md3IconButton {
                    icon: "refresh"
                    tooltip: qsTr("Reload results")
                    accessibleName: tooltip
                    variant: "outlined"
                    enabled: root.controller && !root.controller.busy
                    onClicked: root.controller.refresh()
                }
            }

            // ---- Body ------------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.bottomMargin: 12
                spacing: 14

                // Results
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: Md3.shapeLarge
                    color: Md3.surfaceContainerLow
                    border.width: 1
                    border.color: Md3.outlineVariant
                    clip: true

                    ListView {
                        id: resultsList
                        anchors.fill: parent
                        anchors.margins: 4
                        clip: true
                        spacing: 4
                        model: root.controller ? root.controller.results : null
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
                            if (activeFocus && root.controller && currentIndex >= 0 && currentIndex < count) {
                                const id = root.controller.results.addonIdAt(currentIndex);
                                if (id.length > 0 && root.controller.selectedAddonId !== id)
                                    root.controller.selectResult(id);
                            }
                        }

                        delegate: Rectangle {
                            id: resultRow

                            required property int index
                            required property string addonId
                            required property string name
                            required property string description
                            required property string author
                            required property string logoUrl
                            required property bool selected
                            required property string selectedVersion
                            required property bool installed
                            required property string installedVersion
                            required property bool archived

                            readonly property bool current: root.controller &&
                                                            root.controller.selectedAddonId === addonId
                            readonly property bool focused: resultsList.activeFocus
                                                             && resultsList.currentIndex === index

                            width: resultsList.width
                            height: 84
                            radius: Md3.shapeMedium
                            color: current ? Md3.secondaryContainer
                                   : (resultHover.hovered ? Md3.surfaceContainerHigh : "transparent")
                            border.width: focused ? 2 : (current ? 1 : 0)
                            border.color: focused ? Md3.primary : Md3.outlineVariant
                            Behavior on color { ColorAnimation { duration: 120 } }

                            Accessible.role: Accessible.ListItem
                            Accessible.name: name
                            Accessible.description: author
                            Accessible.focusable: true
                            Accessible.onPressAction: {
                                if (root.controller)
                                    root.controller.selectResult(resultRow.addonId);
                            }

                            Rectangle {
                                id: resultLogo
                                anchors.left: parent.left
                                anchors.leftMargin: 10
                                anchors.verticalCenter: parent.verticalCenter
                                width: 52
                                height: 52
                                radius: Md3.shapeMedium
                                color: Md3.surfaceContainerHighest
                                clip: true

                                Image {
                                    id: resultLogoImage
                                    anchors.fill: parent
                                    anchors.margins: 4
                                    source: resultRow.logoUrl
                                    sourceSize: Qt.size(104, 104)
                                    fillMode: Image.PreserveAspectFit
                                    asynchronous: true
                                    cache: true
                                    smooth: true
                                    visible: status === Image.Ready
                                }

                                Md3Icon {
                                    anchors.centerIn: parent
                                    visible: !resultLogoImage.visible
                                    name: "inventory_2"
                                    size: 24
                                    color: Md3.onSurfaceVariant
                                }
                            }

                            ColumnLayout {
                                anchors.left: resultLogo.right
                                anchors.leftMargin: 12
                                anchors.right: resultBadges.left
                                anchors.rightMargin: 8
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: 3

                                Text {
                                    Layout.fillWidth: true
                                    text: resultRow.name
                                    color: current ? Md3.onSecondaryContainer : Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodyLarge
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideRight
                                }

                                Text {
                                    Layout.fillWidth: true
                                    visible: resultRow.author.length > 0
                                    text: resultRow.author
                                    color: Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.labelSmall
                                    elide: Text.ElideRight
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: resultRow.description
                                    color: Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodySmall
                                    maximumLineCount: 2
                                    elide: Text.ElideRight
                                    wrapMode: Text.Wrap
                                }
                            }

                            Row {
                                id: resultBadges
                                anchors.right: parent.right
                                anchors.rightMargin: 10
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: 6

                                Rectangle {
                                    visible: resultRow.selected
                                    implicitWidth: selectedLabel.implicitWidth + 14
                                    implicitHeight: 22
                                    radius: 11
                                    color: Md3.primary

                                    Text {
                                        id: selectedLabel
                                        anchors.centerIn: parent
                                        text: resultRow.selectedVersion.length > 0
                                              ? qsTr("Added · %1").arg(resultRow.selectedVersion)
                                              : qsTr("Added")
                                        color: Md3.onPrimary
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.labelSmall
                                        font.weight: Font.DemiBold
                                    }
                                }

                                Rectangle {
                                    visible: resultRow.installed && !resultRow.selected
                                    implicitWidth: installedLabel.implicitWidth + 14
                                    implicitHeight: 22
                                    radius: 11
                                    color: Md3.secondaryContainer

                                    Text {
                                        id: installedLabel
                                        anchors.centerIn: parent
                                        text: qsTr("Installed")
                                        color: Md3.onSecondaryContainer
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.labelSmall
                                        font.weight: Font.DemiBold
                                    }
                                }

                                Rectangle {
                                    visible: resultRow.archived
                                    implicitWidth: archivedLabel.implicitWidth + 14
                                    implicitHeight: 22
                                    radius: 11
                                    color: Md3.errorContainer

                                    Text {
                                        id: archivedLabel
                                        anchors.centerIn: parent
                                        text: qsTr("Archived")
                                        color: Md3.onErrorContainer
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.labelSmall
                                        font.weight: Font.Medium
                                    }
                                }
                            }

                            HoverHandler { id: resultHover }

                            MouseArea {
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    resultsList.forceActiveFocus();
                                    resultsList.currentIndex = resultRow.index;
                                    if (root.controller)
                                        root.controller.selectResult(resultRow.addonId);
                                }
                            }
                        }

                        footer: Item {
                            visible: root.controller && root.controller.canLoadMore
                            width: resultsList.width
                            height: visible ? 56 : 0

                            Md3Button {
                                anchors.centerIn: parent
                                text: root.controller && root.controller.searching
                                      ? qsTr("Loading…")
                                      : qsTr("Load more")
                                variant: "text"
                                enabled: root.controller && !root.controller.searching
                                onClicked: root.controller.loadMore()
                            }
                        }
                    }

                    Md3Progress {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 8
                        visible: root.controller && root.controller.searching
                        value: -1
                    }

                    EmptyState {
                        anchors.centerIn: parent
                        width: Math.min(parent.width - 40, 420)
                        visible: root.controller && !root.controller.searching &&
                                 root.controller.results.count === 0
                        compact: root.compact
                        icon: root.controller && root.controller.error.length > 0 ? "error" : "search_off"
                        title: root.controller && root.controller.error.length > 0
                               ? qsTr("Could not load results")
                               : qsTr("Nothing found")
                        description: root.controller && root.controller.error.length > 0
                                     ? root.controller.error
                                     : qsTr("Try a different search term or switch the provider.")
                        actionText: qsTr("Try again")
                        actionIcon: "refresh"
                        onActionClicked: if (root.controller) root.controller.refresh()
                    }
                }

                // Details
                Rectangle {
                    Layout.preferredWidth: root.compact ? 310 : 380
                    Layout.fillHeight: true
                    radius: Md3.shapeLarge
                    color: Md3.surfaceContainerLow
                    border.width: 1
                    border.color: Md3.outlineVariant
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 12

                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true

                            EmptyState {
                                anchors.centerIn: parent
                                width: Math.min(parent.width - 24, 300)
                                visible: !root.controller || root.controller.selectedAddonId.length === 0
                                compact: true
                                icon: "download"
                                title: qsTr("Choose a project")
                                description: qsTr("Select a project from the list to inspect its description and pick a compatible version.")
                            }

                            ColumnLayout {
                                anchors.fill: parent
                                visible: root.controller && root.controller.selectedAddonId.length > 0
                                spacing: 10

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12

                                    Rectangle {
                                        implicitWidth: 56
                                        implicitHeight: 56
                                        radius: Md3.shapeMedium
                                        color: Md3.surfaceContainerHighest
                                        clip: true

                                        Image {
                                            id: detailLogo
                                            anchors.fill: parent
                                            anchors.margins: 4
                                            source: root.controller ? root.controller.selectedLogoUrl : ""
                                            sourceSize: Qt.size(112, 112)
                                            fillMode: Image.PreserveAspectFit
                                            asynchronous: true
                                            cache: true
                                            smooth: true
                                            visible: status === Image.Ready
                                        }

                                        Md3Icon {
                                            anchors.centerIn: parent
                                            visible: !detailLogo.visible
                                            name: "inventory_2"
                                            size: 24
                                            color: Md3.onSurfaceVariant
                                        }
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2

                                        Text {
                                            Layout.fillWidth: true
                                            text: root.controller ? root.controller.selectedName : ""
                                            color: Md3.onSurface
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.titleMedium
                                            font.weight: Font.DemiBold
                                            wrapMode: Text.Wrap
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            visible: root.controller && root.controller.selectedAuthor.length > 0
                                            text: root.controller ? qsTr("by %1").arg(root.controller.selectedAuthor) : ""
                                            color: Md3.onSurfaceVariant
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.bodySmall
                                            elide: Text.ElideRight
                                        }
                                    }
                                }

                                Rectangle {
                                    visible: root.controller && root.controller.selectedArchived
                                    Layout.fillWidth: true
                                    implicitHeight: archivedNotice.implicitHeight + 16
                                    radius: Md3.shapeSmall
                                    color: Md3.errorContainer

                                    Text {
                                        id: archivedNotice
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.verticalCenter: parent.verticalCenter
                                        anchors.margins: 8
                                        text: qsTr("This project is archived and will not receive further updates.")
                                        color: Md3.onErrorContainer
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.bodySmall
                                        wrapMode: Text.Wrap
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 10

                                    Md3ComboBox {
                                        Layout.fillWidth: true
                                        label: qsTr("Version")
                                        model: root.controller ? root.controller.versions : []
                                        textRole: "label"
                                        currentIndex: root.controller ? root.controller.selectedVersionIndex : -1
                                        syncIndexOnActivate: false
                                        enabled: root.controller && root.controller.versions.length > 0 &&
                                                 !root.controller.versionsLoading && !root.controller.busy
                                        placeholderText: root.controller && root.controller.versionsLoading
                                                         ? qsTr("Loading versions…")
                                                         : qsTr("No compatible version")
                                        onActivated: (index) => {
                                            if (root.controller)
                                                root.controller.setSelectedVersionIndex(index);
                                        }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 6
                                    visible: root.currentVersion !== null

                                    Rectangle {
                                        visible: root.currentVersion !== null &&
                                                 root.currentVersion.type.length > 0
                                        implicitWidth: versionTypeLabel.implicitWidth + 12
                                        implicitHeight: 20
                                        radius: 10
                                        color: Md3.surfaceContainerHighest

                                        Text {
                                            id: versionTypeLabel
                                            anchors.centerIn: parent
                                            text: root.currentVersion ? root.currentVersion.type : ""
                                            color: Md3.onSurfaceVariant
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.labelSmall
                                            font.weight: Font.Medium
                                        }
                                    }

                                    Rectangle {
                                        visible: root.currentVersion !== null && root.currentVersion.installed
                                        implicitWidth: versionInstalledLabel.implicitWidth + 12
                                        implicitHeight: 20
                                        radius: 10
                                        color: Md3.primaryContainer

                                        Text {
                                            id: versionInstalledLabel
                                            anchors.centerIn: parent
                                            text: qsTr("Installed")
                                            color: Md3.onPrimaryContainer
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.labelSmall
                                            font.weight: Font.Medium
                                        }
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        visible: root.currentVersion !== null &&
                                                 root.currentVersion.gameVersions.length > 0
                                        text: root.currentVersion ? root.currentVersion.gameVersions : ""
                                        color: Md3.onSurfaceVariant
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.labelSmall
                                        elide: Text.ElideRight
                                    }
                                }

                                Rectangle {
                                    Layout.fillWidth: true
                                    implicitHeight: 1
                                    color: Md3.outlineVariant
                                }

                                ScrollView {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    clip: true
                                    contentWidth: availableWidth
                                    ScrollBar.vertical.policy: ScrollBar.AsNeeded

                                    ColumnLayout {
                                        width: parent.width
                                        spacing: 12

                                        Md3Progress {
                                            Layout.fillWidth: true
                                            visible: root.controller && (root.controller.infoLoading ||
                                                                         root.controller.versionsLoading)
                                            value: -1
                                            thickness: 3
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            visible: root.controller && root.controller.infoLoading &&
                                                     root.controller.selectedBody.length === 0
                                            text: qsTr("Loading description…")
                                            color: Md3.onSurfaceVariant
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.bodySmall
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: root.controller && root.controller.selectedBody.length > 0
                                                  ? root.controller.selectedBody
                                                  : (root.controller ? root.controller.selectedDescription : "")
                                            color: Md3.onSurfaceVariant
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.bodyMedium
                                            lineHeight: 1.35
                                            wrapMode: Text.Wrap
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            visible: root.currentVersion !== null &&
                                                     root.currentVersion.changelog.length > 0
                                            text: qsTr("Changelog")
                                            color: Md3.onSurface
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.titleSmall
                                            font.weight: Font.DemiBold
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            visible: root.currentVersion !== null &&
                                                     root.currentVersion.changelog.length > 0
                                            text: root.currentVersion ? root.currentVersion.changelog : ""
                                            color: Md3.onSurfaceVariant
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.bodySmall
                                            lineHeight: 1.3
                                            wrapMode: Text.Wrap
                                        }
                                    }
                                }

                                Flow {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: implicitHeight
                                    spacing: 2

                                    Md3Button {
                                        visible: root.controller && root.controller.selectedWebsiteUrl.length > 0
                                        text: qsTr("Website")
                                        icon: "open_in_new"
                                        variant: "text"
                                        onClicked: root.controller.openSelectedWebsite()
                                    }

                                    Md3Button {
                                        visible: root.controller && root.controller.selectedIssuesUrl.length > 0
                                        text: qsTr("Issues")
                                        icon: "open_in_new"
                                        variant: "text"
                                        onClicked: root.controller.openSelectedIssues()
                                    }

                                    Md3Button {
                                        visible: root.controller && root.controller.selectedSourceUrl.length > 0
                                        text: qsTr("Source")
                                        icon: "open_in_new"
                                        variant: "text"
                                        onClicked: root.controller.openSelectedSource()
                                    }

                                    Md3Button {
                                        visible: root.controller && root.controller.selectedWikiUrl.length > 0
                                        text: qsTr("Wiki")
                                        icon: "open_in_new"
                                        variant: "text"
                                        onClicked: root.controller.openSelectedWiki()
                                    }
                                }

                                Text {
                                    Layout.fillWidth: true
                                    visible: root.controller && !root.controller.versionsLoading &&
                                             root.controller.versions.length === 0 &&
                                             root.controller.selectedAddonId.length > 0
                                    text: qsTr("No version matches this instance's Minecraft version and loader.")
                                    color: Md3.error
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodySmall
                                    wrapMode: Text.Wrap
                                }
                            }
                        }

                        Md3Button {
                            Layout.fillWidth: true
                            visible: root.controller && root.controller.selectedAddonId.length > 0
                            enabled: root.controller && root.controller.selectedVersionIndex >= 0 &&
                                     !root.controller.versionsLoading && !root.controller.busy
                            text: root.controller && root.controller.currentSelected
                                  ? qsTr("Remove from downloads")
                                  : qsTr("Add to downloads")
                            icon: root.controller && root.controller.currentSelected ? "delete" : "add"
                            variant: root.controller && root.controller.currentSelected ? "outlined" : "filled"
                            onClicked: root.controller.toggleSelected()
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: Md3.outlineVariant
            }

            // ---- Footer ----------------------------------------------------
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 68
                color: Md3.surfaceContainerLow

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 20
                    anchors.rightMargin: 16
                    spacing: 12

                    Text {
                        Layout.fillWidth: true
                        text: root.controller && root.controller.selectedCount > 0
                              ? qsTr("%n resource(s) selected", "", root.controller.selectedCount)
                              : qsTr("Select a project and a version to add it to the download queue.")
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodySmall
                        elide: Text.ElideRight
                    }

                    Md3Button {
                        text: root.controller && root.controller.selectedCount > 0
                              ? qsTr("Review (%1)").arg(root.controller.selectedCount)
                              : qsTr("Review")
                        icon: "download"
                        enabled: root.controller && root.controller.selectedCount > 0 && !root.controller.busy
                        onClicked: reviewDialog.open()
                    }
                }
            }
        }

        // ---- Busy overlay ---------------------------------------------------
        Rectangle {
            anchors.fill: parent
            visible: root.controller && root.controller.busy
            color: Qt.rgba(Md3.surfaceContainerHigh.r, Md3.surfaceContainerHigh.g,
                           Md3.surfaceContainerHigh.b, 0.82)
            z: 20

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.AllButtons
            }

            Rectangle {
                anchors.centerIn: parent
                width: Math.min(parent.width - 48, 420)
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
                        text: root.controller && root.controller.busyText.length > 0
                              ? root.controller.busyText
                              : qsTr("Working…")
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
                        onClicked: root.controller.cancelOperation()
                    }
                }
            }
        }
    }

    // ---- Review selection ---------------------------------------------------
    Md3Dialog {
        id: reviewDialog
        objectName: "resourceReviewDialog"

        title: qsTr("Review downloads")
        description: root.controller && root.controller.selectedCount > 0
                     ? (root.controller.resourceKind === "mods"
                        ? qsTr("%n resource(s) will be installed. Required mod dependencies are added automatically.",
                               "", root.controller.selectedCount)
                        : qsTr("%n resource(s) will be installed.", "", root.controller.selectedCount))
                     : ""
        confirmText: qsTr("Download all")
        cancelText: qsTr("Back")
        confirmEnabled: root.controller && root.controller.selectedCount > 0 && !root.controller.busy
        onConfirmed: {
            if (root.controller)
                root.controller.installSelected();
        }

        ScrollView {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(320, reviewColumn.implicitHeight)
            clip: true
            contentWidth: availableWidth
            ScrollBar.vertical.policy: ScrollBar.AsNeeded

            ColumnLayout {
                id: reviewColumn
                width: parent.width
                spacing: 8

                Repeater {
                    model: root.controller ? root.controller.selectedResources : []

                    Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 64
                        radius: Md3.shapeMedium
                        color: Md3.surfaceContainerHigh

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 4
                            spacing: 10

                            Rectangle {
                                implicitWidth: 40
                                implicitHeight: 40
                                radius: Md3.shapeSmall
                                color: Md3.surfaceContainerHighest
                                clip: true

                                Image {
                                    id: reviewLogo
                                    anchors.fill: parent
                                    anchors.margins: 3
                                    source: modelData.logoUrl || ""
                                    sourceSize: Qt.size(80, 80)
                                    fillMode: Image.PreserveAspectFit
                                    asynchronous: true
                                    cache: true
                                    visible: status === Image.Ready
                                }

                                Md3Icon {
                                    anchors.centerIn: parent
                                    visible: !reviewLogo.visible
                                    name: "inventory_2"
                                    size: 18
                                    color: Md3.onSurfaceVariant
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1

                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.name
                                    color: Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodyMedium
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideRight
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: [modelData.providerName, modelData.version,
                                           modelData.reason === "dependency" ? qsTr("Dependency") : ""]
                                          .filter(function(part) { return part && part.length > 0; }).join(" · ")
                                    color: Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.labelSmall
                                    elide: Text.ElideRight
                                }
                            }

                            Md3IconButton {
                                icon: "delete"
                                tooltip: qsTr("Remove")
                                accessibleName: tooltip
                                onClicked: if (root.controller) root.controller.removeSelected(modelData.key)
                            }
                        }
                    }
                }
            }
        }
    }
}
