import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Modpack search, details and version picker embedded in the New Instance
    dialog.  The selected modpack is exposed through the controller and the
    dialog footer creates the instance.
*/
Item {
    id: root

    property var browser: null
    property bool compact: width < 760
    readonly property bool popupOpen: sortCombo.opened || versionCombo.opened

    readonly property var currentVersion: {
        if (!browser || browser.selectedVersionIndex < 0 ||
            browser.selectedVersionIndex >= browser.versions.length)
            return null;
        return browser.versions[browser.selectedVersionIndex];
    }

    Connections {
        target: root.browser
        ignoreUnknownSignals: true
        function onQueryChanged() {
            if (searchField.text !== root.browser.query)
                searchField.text = root.browser.query;
        }
        function onProviderChanged() {
            if (root.browser && searchField.text !== root.browser.query)
                searchField.text = root.browser.query;
        }
    }

    Timer {
        id: searchTimer
        interval: 350
        repeat: false
        onTriggered: if (root.browser) root.browser.search(searchField.text)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        // ---- Toolbar -------------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Flow {
                Layout.maximumWidth: root.compact ? 166 : 230
                Layout.preferredWidth: root.compact ? 166 : 220
                Layout.preferredHeight: implicitHeight
                spacing: 8

                Repeater {
                    model: root.browser ? root.browser.providers : []

                    Md3Chip {
                        required property var modelData
                        text: modelData.name
                        selected: root.browser && root.browser.provider === modelData.id
                        onClicked: if (root.browser) root.browser.setProvider(modelData.id)
                    }
                }
            }

            SearchField {
                id: searchField
                Layout.fillWidth: true
                containerColor: Md3.surfaceContainer
                placeholder: root.browser
                             ? qsTr("Search modpacks on %1").arg(root.browser.provider === "curseforge"
                                                                 ? "CurseForge" : "Modrinth")
                             : qsTr("Search modpacks")
                onTextChanged: {
                    if (root.browser && text !== root.browser.query)
                        searchTimer.restart();
                }
                onAccepted: {
                    searchTimer.stop();
                    if (root.browser)
                        root.browser.search(text);
                }
            }

            Md3ComboBox {
                id: sortCombo
                Layout.preferredWidth: root.compact ? 150 : 220
                label: qsTr("Sort")
                model: root.browser ? root.browser.sortOptions : []
                textRole: "label"
                currentIndex: root.browser ? root.browser.sortIndex : -1
                syncIndexOnActivate: false
                onActivated: (index) => {
                    if (root.browser)
                        root.browser.setSortIndex(index);
                }
            }

            Md3IconButton {
                icon: "refresh"
                tooltip: qsTr("Reload results")
                accessibleName: tooltip
                variant: "outlined"
                onClicked: if (root.browser) root.browser.refresh()
            }
        }

        // ---- Results and details ------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: Md3.shapeLarge
                color: Md3.surfaceContainer
                border.width: 1
                border.color: Md3.outlineVariant
                clip: true

                ListView {
                    id: packList
                    anchors.fill: parent
                    anchors.margins: 4
                    clip: true
                    spacing: 4
                    model: root.browser ? root.browser.results : null
                    boundsBehavior: Flickable.StopAtBounds
                    activeFocusOnTab: true
                    currentIndex: -1
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                    function selectCurrent() {
                        if (!root.browser || currentIndex < 0 || currentIndex >= count)
                            return;
                        const id = root.browser.results.addonIdAt(currentIndex);
                        if (id.length > 0 && root.browser.selectedAddonId !== id)
                            root.browser.selectResult(id);
                    }

                    onCountChanged: {
                        if (count > 0 && (currentIndex < 0 || currentIndex >= count))
                            currentIndex = 0;
                        else if (count === 0)
                            currentIndex = -1;
                    }
                    onActiveFocusChanged: if (activeFocus) selectCurrent()
                    onCurrentIndexChanged: if (activeFocus) selectCurrent()
                    Keys.onReturnPressed: (event) => { selectCurrent(); event.accepted = true; }
                    Keys.onEnterPressed: (event) => { selectCurrent(); event.accepted = true; }
                    Keys.onSpacePressed: (event) => { selectCurrent(); event.accepted = true; }

                    delegate: Rectangle {
                        id: packRow

                        required property int index
                        required property string addonId
                        required property string name
                        required property string description
                        required property string author
                        required property string logoUrl
                        required property bool archived

                        readonly property bool current: root.browser && root.browser.selectedAddonId === addonId
                        readonly property bool focused: packList.activeFocus && packList.currentIndex === index

                        width: packList.width
                        height: 76
                        radius: Md3.shapeMedium
                        color: current ? Md3.secondaryContainer
                               : (packHover.hovered ? Md3.surfaceContainerHigh : "transparent")
                        border.width: focused ? 2 : (current ? 1 : 0)
                        border.color: focused ? Md3.primary : Md3.outlineVariant
                        Behavior on color { ColorAnimation { duration: 120 } }

                        Accessible.role: Accessible.ListItem
                        Accessible.name: name
                        Accessible.description: author
                        Accessible.focusable: true
                        Accessible.onPressAction: {
                            packList.forceActiveFocus();
                            packList.currentIndex = packRow.index;
                            if (root.browser)
                                root.browser.selectResult(packRow.addonId);
                        }

                        Rectangle {
                            id: packLogo
                            anchors.left: parent.left
                            anchors.leftMargin: 10
                            anchors.verticalCenter: parent.verticalCenter
                            width: 48
                            height: 48
                            radius: Md3.shapeMedium
                            color: Md3.surfaceContainerHighest
                            clip: true

                            Image {
                                id: packLogoImage
                                anchors.fill: parent
                                anchors.margins: 4
                                source: packRow.logoUrl
                                sourceSize: Qt.size(96, 96)
                                fillMode: Image.PreserveAspectFit
                                asynchronous: true
                                cache: true
                                smooth: true
                                visible: status === Image.Ready
                            }

                            Md3Icon {
                                anchors.centerIn: parent
                                visible: !packLogoImage.visible
                                name: "inventory_2"
                                size: 22
                                color: Md3.onSurfaceVariant
                            }
                        }

                        ColumnLayout {
                            anchors.left: packLogo.right
                            anchors.leftMargin: 12
                            anchors.right: parent.right
                            anchors.rightMargin: 10
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 3

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                Text {
                                    Layout.fillWidth: true
                                    text: packRow.name
                                    color: packRow.current ? Md3.onSecondaryContainer : Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodyLarge
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideRight
                                }

                                Rectangle {
                                    visible: packRow.archived
                                    implicitWidth: archivedPackLabel.implicitWidth + 14
                                    implicitHeight: 20
                                    radius: 10
                                    color: Md3.errorContainer

                                    Text {
                                        id: archivedPackLabel
                                        anchors.centerIn: parent
                                        text: qsTr("Archived")
                                        color: Md3.onErrorContainer
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.labelSmall
                                        font.weight: Font.Medium
                                    }
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                visible: packRow.author.length > 0
                                text: packRow.author
                                color: Md3.onSurfaceVariant
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.labelSmall
                                elide: Text.ElideRight
                            }

                            Text {
                                Layout.fillWidth: true
                                text: packRow.description
                                color: Md3.onSurfaceVariant
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.bodySmall
                                maximumLineCount: 2
                                elide: Text.ElideRight
                                wrapMode: Text.Wrap
                            }
                        }

                        HoverHandler { id: packHover }

                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                packList.forceActiveFocus();
                                packList.currentIndex = packRow.index;
                                if (root.browser)
                                    root.browser.selectResult(packRow.addonId);
                            }
                        }
                    }

                    footer: Item {
                        visible: root.browser && root.browser.canLoadMore
                        width: packList.width
                        height: visible ? 52 : 0

                        Md3Button {
                            anchors.centerIn: parent
                            text: root.browser && root.browser.searching ? qsTr("Loading…") : qsTr("Load more")
                            variant: "text"
                            enabled: root.browser && !root.browser.searching
                            onClicked: root.browser.loadMore()
                        }
                    }
                }

                Md3Progress {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 8
                    visible: root.browser && root.browser.searching
                    value: -1
                }

                EmptyState {
                    anchors.centerIn: parent
                    width: Math.min(parent.width - 40, 380)
                    visible: root.browser && !root.browser.searching && root.browser.results.count === 0
                    compact: true
                    icon: root.browser && root.browser.error.length > 0 ? "error" : "search_off"
                    title: root.browser && root.browser.error.length > 0
                           ? qsTr("Could not load modpacks")
                           : qsTr("No modpacks found")
                    description: root.browser && root.browser.error.length > 0
                                 ? root.browser.error
                                 : qsTr("Try another search term or switch between Modrinth and CurseForge.")
                    actionText: qsTr("Try again")
                    actionIcon: "refresh"
                    onActionClicked: if (root.browser) root.browser.refresh()
                }
            }

            Rectangle {
                Layout.preferredWidth: root.compact ? 290 : 350
                Layout.fillHeight: true
                radius: Md3.shapeLarge
                color: Md3.surfaceContainer
                border.width: 1
                border.color: Md3.outlineVariant
                clip: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 10

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        EmptyState {
                            anchors.centerIn: parent
                            width: Math.min(parent.width - 24, 280)
                            visible: !root.browser || root.browser.selectedAddonId.length === 0
                            compact: true
                            icon: "inventory_2"
                            title: qsTr("Choose a modpack")
                            description: qsTr("Pick a modpack and version to install it as a new instance.")
                        }

                        ColumnLayout {
                            anchors.fill: parent
                            visible: root.browser && root.browser.selectedAddonId.length > 0
                            spacing: 10

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                Rectangle {
                                    implicitWidth: 52
                                    implicitHeight: 52
                                    radius: Md3.shapeMedium
                                    color: Md3.surfaceContainerHighest
                                    clip: true

                                    Image {
                                        id: detailLogo
                                        anchors.fill: parent
                                        anchors.margins: 4
                                        source: root.browser ? root.browser.selectedLogoUrl : ""
                                        sourceSize: Qt.size(104, 104)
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
                                        size: 22
                                        color: Md3.onSurfaceVariant
                                    }
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2

                                    Text {
                                        Layout.fillWidth: true
                                        text: root.browser ? root.browser.selectedName : ""
                                        color: Md3.onSurface
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.titleMedium
                                        font.weight: Font.DemiBold
                                        wrapMode: Text.Wrap
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        visible: root.browser && root.browser.selectedAuthor.length > 0
                                        text: root.browser ? qsTr("by %1").arg(root.browser.selectedAuthor) : ""
                                        color: Md3.onSurfaceVariant
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.bodySmall
                                        elide: Text.ElideRight
                                    }
                                }
                            }

                            Md3ComboBox {
                                id: versionCombo
                                Layout.fillWidth: true
                                label: qsTr("Version")
                                model: root.browser ? root.browser.versions : []
                                textRole: "label"
                                currentIndex: root.browser ? root.browser.selectedVersionIndex : -1
                                syncIndexOnActivate: false
                                enabled: root.browser && root.browser.versions.length > 0 &&
                                         !root.browser.versionsLoading
                                placeholderText: root.browser && root.browser.versionsLoading
                                                 ? qsTr("Loading versions…")
                                                 : qsTr("No downloadable version")
                                onActivated: (index) => {
                                    if (root.browser)
                                        root.browser.setSelectedVersionIndex(index);
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                visible: root.currentVersion !== null

                                Rectangle {
                                    visible: root.currentVersion !== null &&
                                             root.currentVersion.type.length > 0
                                    implicitWidth: packTypeLabel.implicitWidth + 12
                                    implicitHeight: 20
                                    radius: 10
                                    color: Md3.surfaceContainerHighest

                                    Text {
                                        id: packTypeLabel
                                        anchors.centerIn: parent
                                        text: root.currentVersion ? root.currentVersion.type : ""
                                        color: Md3.onSurfaceVariant
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.labelSmall
                                        font.weight: Font.Medium
                                    }
                                }

                                Text {
                                    Layout.fillWidth: true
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
                                    spacing: 10

                                    Md3Progress {
                                        Layout.fillWidth: true
                                        visible: root.browser && (root.browser.infoLoading ||
                                                                  root.browser.versionsLoading)
                                        value: -1
                                        thickness: 3
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: root.browser && root.browser.selectedBody.length > 0
                                              ? root.browser.selectedBody
                                              : (root.browser ? root.browser.selectedDescription : "")
                                        color: Md3.onSurfaceVariant
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.bodySmall
                                        lineHeight: 1.3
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
                                    visible: root.browser && root.browser.selectedWebsiteUrl.length > 0
                                    text: qsTr("Website")
                                    icon: "open_in_new"
                                    variant: "text"
                                    onClicked: root.browser.openSelectedWebsite()
                                }

                                Md3Button {
                                    visible: root.browser && root.browser.selectedIssuesUrl.length > 0
                                    text: qsTr("Issues")
                                    icon: "open_in_new"
                                    variant: "text"
                                    onClicked: root.browser.openSelectedIssues()
                                }

                                Md3Button {
                                    visible: root.browser && root.browser.selectedSourceUrl.length > 0
                                    text: qsTr("Source")
                                    icon: "open_in_new"
                                    variant: "text"
                                    onClicked: root.browser.openSelectedSource()
                                }

                                Md3Button {
                                    visible: root.browser && root.browser.selectedWikiUrl.length > 0
                                    text: qsTr("Wiki")
                                    icon: "open_in_new"
                                    variant: "text"
                                    onClicked: root.browser.openSelectedWiki()
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                visible: root.browser && !root.browser.versionsLoading &&
                                         root.browser.selectedAddonId.length > 0 &&
                                         root.browser.versions.length === 0
                                text: qsTr("No version of this modpack is available for third-party downloads.")
                                color: Md3.error
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.bodySmall
                                wrapMode: Text.Wrap
                            }
                        }
                    }
                }
            }
        }
    }
}
