import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Complete settings screen.  All launcher configuration lives here: a
    category sidebar on wide windows, a category strip on compact ones, a
    centred brand button for update checks and one Save action for the draft.
*/
Item {
    id: root
    objectName: "settingsPage"

    property int categoryIndex: 0
    property bool compact: width < 1040
    property bool leaving: false
    property bool categoryTransitionsEnabled: true
    property int categoryTransitionDuration: 180
    property int categoryTransitionDirection: 1
    property real categoryTransitionProgress: 1
    property int lastCategoryIndex: 0

    NumberAnimation {
        id: categoryTransition
        target: root
        property: "categoryTransitionProgress"
        from: 0
        to: 1
        duration: root.categoryTransitionDuration
        easing.type: Easing.OutCubic
    }

    readonly property bool dialogOpen: discardDialog.opened
                                       || (pageLoader.item !== null && pageLoader.item.dialogOpen !== undefined
                                           && pageLoader.item.dialogOpen)
    readonly property bool hasUnsavedChanges: globalSettings.dirty

    signal leaveAccepted()
    signal leaveCancelled()

    readonly property var categories: [
        { id: "launcher-settings", label: qsTr("Launcher"), icon: "settings",
          source: "settings/GlobalSettingsLauncherPage.qml" },
        { id: "language-settings", label: qsTr("Language"), icon: "language",
          source: "settings/GlobalSettingsLanguagePage.qml" },
        { id: "appearance-settings", label: qsTr("Appearance"), icon: "palette",
          source: "settings/GlobalSettingsAppearancePage.qml" },
        { id: "minecraft-settings", label: qsTr("Minecraft"), icon: "sports_esports",
          source: "settings/GlobalSettingsMinecraftPage.qml" },
        { id: "java-settings", label: qsTr("Java"), icon: "memory",
          source: "settings/GlobalSettingsJavaPage.qml" },
        { id: "accounts", label: qsTr("Accounts"), icon: "account_circle",
          source: "AccountsPage.qml" },
        { id: "apis", label: qsTr("API"), icon: "public",
          source: "settings/GlobalSettingsApiPage.qml" },
        { id: "external-tools", label: qsTr("External tools"), icon: "build",
          source: "settings/GlobalSettingsExternalToolsPage.qml" },
        { id: "proxy-settings", label: qsTr("Proxy"), icon: "lan",
          source: "settings/GlobalSettingsProxyPage.qml" },
        { id: "discord-rpc", label: qsTr("Discord RPC"), icon: "link",
          source: "settings/GlobalSettingsDiscordPage.qml" }
    ]

    function openPage(pageId) {
        let target = 0;
        const id = String(pageId || "");
        if (id.length > 0 && id !== "global-settings") {
            for (let i = 0; i < root.categories.length; ++i) {
                if (root.categories[i].id === id) {
                    target = i;
                    break;
                }
            }
        }
        root.categoryIndex = target;
        if (globalSettings.loadRevision === 0)
            globalSettings.loadSettings();
    }

    function setCategory(index) {
        const count = root.categories.length;
        if (count === 0)
            return;
        const next = Math.max(0, Math.min(count - 1, index));
        if (next === root.categoryIndex)
            return;
        root.categoryIndex = next;
    }

    function stepCategory(delta) {
        root.setCategory(root.categoryIndex + delta);
    }

    function discardChanges() {
        if (globalSettings.dirty)
            globalSettings.loadSettings();
        Md3.restore();
        // Recreate the current settings page so fields with imperative text
        // updates pick up the freshly loaded values again.
        pageLoader.active = false;
        pageLoader.active = true;
    }

    function finishLeave() {
        root.leaving = false;
        root.discardChanges();
        root.leaveAccepted();
    }

    function requestLeave() {
        if (globalSettings.dirty) {
            root.leaving = true;
            discardDialog.open();
        } else {
            root.finishLeave();
        }
    }

    function cancel() {
        if (globalSettings.dirty) {
            root.leaving = false;
            discardDialog.open();
        } else {
            Md3.restore();
        }
    }

    function save() {
        // Commit any pending inline editor (e.g. MapEntriesEditor fields)
        // before saving the settings snapshot.
        root.forceActiveFocus();
        globalSettings.saveSettings();
    }

    onCategoryIndexChanged: {
        const from = root.lastCategoryIndex;
        root.lastCategoryIndex = root.categoryIndex;
        if (from === root.categoryIndex || !root.categoryTransitionsEnabled) {
            categoryTransition.stop();
            root.categoryTransitionProgress = 1;
        } else {
            root.categoryTransitionDirection = root.categoryIndex > from ? 1 : -1;
            root.categoryTransitionProgress = 0;
            categoryTransition.restart();
        }
        Qt.callLater(function() {
            if (!root || !root.visible)
                return;
            if (root.compact) {
                compactCategoryList.positionViewAtIndex(root.categoryIndex, ListView.Contain);
                compactCategoryList.forceActiveFocus();
            } else {
                categoryList.positionViewAtIndex(root.categoryIndex, ListView.Contain);
                categoryList.forceActiveFocus();
            }
        });
    }

    Component.onCompleted: {
        globalSettings.loadSettings();
    }

    component BrandButton: AbstractButton {
        id: brand
        implicitHeight: root.compact ? 56 : 112
        implicitWidth: root.compact ? 240 : 320
        hoverEnabled: true
        Accessible.name: qsTr("SpikyMC v%1 — Check for updates").arg(launcher.launcherVersion)
        ToolTip.visible: hovered || visualFocus
        ToolTip.delay: 450
        ToolTip.text: qsTr("Check for launcher updates")
        onClicked: launcher.checkForUpdates()
        background: Rectangle {
            radius: Md3.shapeLarge
            color: brand.down ? "#314b34" : brand.hovered ? "#243b29" : "#17251b"
            border.width: brand.visualFocus ? 2 : 0
            border.color: "#94df74"
        }
        contentItem: Column {
            spacing: root.compact ? 0 : 4
            topPadding: Math.max(0, (height - logo.height - version.height - spacing) / 2)
            Image {
                id: logo
                anchors.horizontalCenter: parent.horizontalCenter
                width: root.compact ? 96 : 156
                height: root.compact ? 32 : 52
                source: "qrc:/qml/spikymc-logo.svg"
                sourceSize: Qt.size(Math.ceil(width * 2), Math.ceil(height * 2))
                fillMode: Image.PreserveAspectFit
                scale: brand.down ? 0.94 : brand.hovered ? 1.05 : 1
                Behavior on scale { NumberAnimation { duration: 120 } }
            }
            Text {
                id: version
                anchors.horizontalCenter: parent.horizontalCenter
                font.family: Md3.fontFamily
                font.pixelSize: root.compact ? 11 : 13
                font.weight: Font.Medium
                color: "#c7dfc2"
                text: qsTr("v%1").arg(launcher.launcherVersion)
            }
        }
    }

    Shortcut {
        sequence: "Esc"
        enabled: root.visible && !root.dialogOpen
        onActivated: root.requestLeave()
    }

    Shortcut {
        sequence: "Ctrl+S"
        enabled: root.visible && !root.dialogOpen
        onActivated: if (globalSettings.dirty) root.save()
    }

    Rectangle {
        anchors.fill: parent
        color: Md3.surface

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // ---- Top bar ---------------------------------------------------
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: root.compact ? 56 : 72
                    color: Md3.surface

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: root.compact ? 8 : 16
                        anchors.rightMargin: 16
                        spacing: 8

                        Md3IconButton {
                            icon: "arrow_back"
                            tooltip: qsTr("Back")
                            accessibleName: qsTr("Back")
                            onClicked: root.requestLeave()
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.leftMargin: 4
                            spacing: 0

                            Text {
                                Layout.fillWidth: true
                                text: qsTr("Settings")
                                color: Md3.onSurface
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.titleLarge
                                font.weight: Font.DemiBold
                            }

                            Text {
                                Layout.fillWidth: true
                                text: root.categories[root.categoryIndex].label
                                color: Md3.onSurfaceVariant
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.bodySmall
                                elide: Text.ElideRight
                            }
                        }

                        Rectangle {
                            visible: globalSettings.dirty
                            implicitWidth: dirtyRow.implicitWidth + 20
                            implicitHeight: 28
                            radius: Md3.shapeFull
                            color: Md3.tertiaryContainer

                            RowLayout {
                                id: dirtyRow
                                anchors.centerIn: parent
                                spacing: 6

                                Md3Icon {
                                    name: "edit"
                                    size: 14
                                    color: Md3.onTertiaryContainer
                                }

                                Text {
                                    text: qsTr("Unsaved")
                                    color: Md3.onTertiaryContainer
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.labelSmall
                                    font.weight: Font.Medium
                                }
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 1
                    color: Md3.outlineVariant
                }

                // ---- Centred brand header --------------------------------------
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: root.compact ? 72 : 128
                    color: Md3.surface

                    BrandButton {
                        anchors.centerIn: parent
                    }
                }

                // ---- Body ------------------------------------------------------
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 0

                    ListView {
                        id: compactCategoryList
                        visible: root.compact
                        Layout.fillWidth: true
                        Layout.preferredHeight: 32
                        Layout.topMargin: 14
                        Layout.bottomMargin: 14
                        orientation: ListView.Horizontal
                        clip: true
                        model: root.categories
                        spacing: 8
                        boundsBehavior: Flickable.StopAtBounds
                        leftMargin: 16
                        rightMargin: 16
                        activeFocusOnTab: true

                        Keys.onLeftPressed: (event) => {
                            root.stepCategory(-1);
                            event.accepted = true;
                        }
                        Keys.onRightPressed: (event) => {
                            root.stepCategory(1);
                            event.accepted = true;
                        }
                        Keys.onPressed: (event) => {
                            if (event.key === Qt.Key_Home) {
                                root.setCategory(0);
                                event.accepted = true;
                            } else if (event.key === Qt.Key_End) {
                                root.setCategory(root.categories.length - 1);
                                event.accepted = true;
                            }
                        }

                        delegate: Md3Chip {
                            required property var modelData
                            required property int index

                            text: modelData.label
                            icon: modelData.icon
                            selected: index === root.categoryIndex
                            onClicked: root.setCategory(index)
                            Keys.onLeftPressed: (event) => {
                                root.stepCategory(-1);
                                event.accepted = true;
                            }
                            Keys.onRightPressed: (event) => {
                                root.stepCategory(1);
                                event.accepted = true;
                            }
                        }
                    }

                    Rectangle {
                        visible: root.compact
                        Layout.fillWidth: true
                        implicitHeight: 1
                        color: Md3.outlineVariant
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 0

                        Rectangle {
                            visible: !root.compact
                            Layout.preferredWidth: 248
                            Layout.fillHeight: true
                            color: Md3.surfaceContainerLow

                            ListView {
                                id: categoryList
                                anchors.fill: parent
                                anchors.topMargin: 12
                                anchors.bottomMargin: 12
                                clip: true
                                model: root.categories
                                boundsBehavior: Flickable.StopAtBounds
                                activeFocusOnTab: true
                                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                                Keys.onUpPressed: (event) => {
                                    root.stepCategory(-1);
                                    event.accepted = true;
                                }
                                Keys.onDownPressed: (event) => {
                                    root.stepCategory(1);
                                    event.accepted = true;
                                }
                                Keys.onPressed: (event) => {
                                    if (event.key === Qt.Key_Home) {
                                        root.setCategory(0);
                                        event.accepted = true;
                                    } else if (event.key === Qt.Key_End) {
                                        root.setCategory(root.categories.length - 1);
                                        event.accepted = true;
                                    }
                                }

                                delegate: Item {
                                    id: categoryDelegate
                                    required property var modelData
                                    required property int index

                                    width: categoryList.width
                                    height: 52

                                    Accessible.role: Accessible.ListItem
                                    Accessible.name: categoryDelegate.modelData.label
                                    Accessible.selected: categoryDelegate.index === root.categoryIndex
                                    Accessible.focusable: true
                                    Accessible.onPressAction: root.setCategory(categoryDelegate.index)

                                    Rectangle {
                                        anchors.fill: parent
                                        anchors.leftMargin: 12
                                        anchors.rightMargin: 12
                                        anchors.topMargin: 2
                                        anchors.bottomMargin: 2
                                        radius: Md3.shapeFull
                                        color: categoryDelegate.index === root.categoryIndex
                                               ? Md3.secondaryContainer
                                               : (catHover.hovered ? Qt.rgba(Md3.onSurface.r, Md3.onSurface.g, Md3.onSurface.b, 0.08)
                                                                   : "transparent")
                                        border.width: categoryDelegate.index === root.categoryIndex && categoryList.activeFocus ? 2 : 0
                                        border.color: Md3.primary

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: 16
                                            anchors.rightMargin: 16
                                            spacing: 12

                                            Md3Icon {
                                                name: categoryDelegate.modelData.icon
                                                size: 20
                                                color: categoryDelegate.index === root.categoryIndex
                                                       ? Md3.onSecondaryContainer
                                                       : Md3.onSurfaceVariant
                                            }

                                            Text {
                                                Layout.fillWidth: true
                                                text: categoryDelegate.modelData.label
                                                color: categoryDelegate.index === root.categoryIndex
                                                       ? Md3.onSecondaryContainer
                                                       : Md3.onSurface
                                                font.family: Md3.fontFamily
                                                font.pixelSize: Md3.labelLarge
                                                font.weight: categoryDelegate.index === root.categoryIndex
                                                             ? Font.DemiBold : Font.Normal
                                                elide: Text.ElideRight
                                            }
                                        }
                                    }

                                    HoverHandler { id: catHover }

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: root.setCategory(categoryDelegate.index)
                                    }
                                }
                            }
                        }

                        Rectangle {
                            visible: !root.compact
                            Layout.preferredWidth: 1
                            Layout.fillHeight: true
                            color: Md3.outlineVariant
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            color: Md3.surface

                            Loader {
                                id: pageLoader
                                anchors.fill: parent
                                active: true
                                source: root.categories[root.categoryIndex].source
                                opacity: root.categoryTransitionProgress
                                transform: Translate {
                                    x: root.categoryTransitionProgress >= 1
                                       ? 0
                                       : (1 - root.categoryTransitionProgress) * 16 * root.categoryTransitionDirection
                                }
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 1
                    color: Md3.outlineVariant
                }

                // ---- Footer ----------------------------------------------------
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: root.compact ? 56 : 72
                    color: Md3.surfaceContainerLow

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: root.compact ? 16 : 24
                        anchors.rightMargin: root.compact ? 16 : 24
                        spacing: 8

                        Text {
                            Layout.fillWidth: true
                            text: root.compact ? ""
                                              : (globalSettings.dirty
                                                 ? qsTr("You have unsaved changes")
                                                 : qsTr("Changes are applied when you press Save"))
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            elide: Text.ElideRight
                        }

                        Md3Button {
                            text: qsTr("Cancel")
                            variant: "text"
                            onClicked: root.cancel()
                        }

                        Md3Button {
                            text: qsTr("Save")
                            icon: "check"
                            enabled: globalSettings.dirty
                            onClicked: root.save()
                        }
                    }
                }
            }
    }

    Md3Dialog {
        id: discardDialog
        objectName: "discardSettingsDialog"

        title: qsTr("Discard changes?")
        description: qsTr("You have unsaved global settings. Closing now will discard them.")
        confirmText: qsTr("Discard")
        cancelText: qsTr("Keep editing")
        destructive: true
        onConfirmed: {
            if (root.leaving)
                root.finishLeave();
            else
                root.discardChanges();
        }
        onCancelled: {
            if (root.leaving) {
                root.leaving = false;
                root.leaveCancelled();
            }
        }
    }
}
