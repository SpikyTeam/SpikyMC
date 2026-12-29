import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"
import "pages"

/*!
    Root of the SpikyMC Material 3 shell.

    The layout adapts between a navigation rail (wide windows) and a navigation
    bar (compact windows).  All pages stay alive so switching is instant and
    scroll positions survive navigation.
*/
Rectangle {
    id: root

    color: Md3.surface

    property int pageIndex: 0
    property bool compact: width < 900
    property bool railExtended: width >= 1280

    // Page transition state (shared axis X: short slide + cross-fade).
    property bool pageTransitionsEnabled: true
    property int pageTransitionDuration: 220
    property int transitionFromIndex: -1
    property int transitionDirection: 1
    property real pageTransitionProgress: 1
    property int lastPageIndex: 0

    onPageIndexChanged: {
        const from = root.lastPageIndex;
        root.lastPageIndex = root.pageIndex;
        if (from === root.pageIndex || !root.pageTransitionsEnabled) {
            pageTransition.stop();
            root.transitionFromIndex = -1;
            root.pageTransitionProgress = 1;
            return;
        }
        root.transitionFromIndex = from;
        root.transitionDirection = root.pageIndex > from ? 1 : -1;
        root.pageTransitionProgress = 0;
        pageTransition.restart();
    }

    NumberAnimation {
        id: pageTransition
        target: root
        property: "pageTransitionProgress"
        from: 0
        to: 1
        duration: root.pageTransitionDuration
        easing.type: Easing.OutCubic
    }

    // The outgoing page fades out over the first 35% of the transition, then
    // the incoming page fades in while both slide slightly (Material shared
    // axis X, fade-through style).  This avoids a "double exposure" where two
    // page headers overlap in the middle of the switch.
    function pageVisible(slot) {
        if (root.pageIndex === slot)
            return true;
        return root.transitionFromIndex === slot && root.pageTransitionProgress < 0.35;
    }

    function pageOpacity(slot) {
        const p = root.pageTransitionProgress;
        if (root.pageIndex === slot) {
            if (p <= 0.28)
                return 0;
            return Math.min(1, (p - 0.28) / 0.72);
        }
        if (root.transitionFromIndex === slot)
            return Math.max(0, Math.min(1, 1 - p / 0.35));
        return 0;
    }

    function pageOffset(slot) {
        const p = root.pageTransitionProgress;
        if (p >= 1 || root.transitionFromIndex < 0)
            return 0;
        if (root.pageIndex === slot)
            return (1 - p) * 24 * root.transitionDirection;
        if (root.transitionFromIndex === slot)
            return -p * 24 * root.transitionDirection;
        return 0;
    }

    readonly property bool modalOpen: errorDialog.opened
                                      || (signInLoader.item !== null && signInLoader.item.opened)
                                      || (skinManagerLoader.item !== null && skinManagerLoader.item.opened)
                                      || (newInstanceLoader.item !== null && newInstanceLoader.item.opened)
                                      || (homeLoader.item !== null && homeLoader.item.dialogOpen)
                                      || (accountsLoader.item !== null && accountsLoader.item.dialogOpen)
                                      || (logsLoader.item !== null && logsLoader.item.dialogOpen !== undefined
                                          && logsLoader.item.dialogOpen)
                                      || (settingsLoader.item !== null && settingsLoader.item.dialogOpen)

    // Pages are created on first visit and kept alive afterwards.  Dialogs are
    // created on demand and reused, which keeps startup memory low without
    // changing any of the interactions.
    property bool accountsLoaded: false
    property bool settingsLoaded: false
    property bool logsLoaded: false
    property bool pendingSkinManagerOpen: false
    property string pendingGlobalSettingsPage: ""
    property bool pendingNewInstanceOpen: false
    property int pendingPageIndex: -1

    readonly property var destinations: [
        { label: qsTr("Library"), icon: "home" },
        { label: qsTr("Accounts"), icon: "account_circle" },
        { label: qsTr("Settings"), icon: "settings" },
        { label: qsTr("Logs"), icon: "terminal" }
    ]

    function showSkinManager() {
        if (skinManagerLoader.item) {
            skinManagerLoader.item.open();
            return;
        }
        pendingSkinManagerOpen = true;
        skinManagerLoader.active = true;
    }

    function navigateTo(index) {
        if (index < 0 || index >= root.destinations.length || index === root.pageIndex)
            return;
        if (root.pageIndex === 2 && settingsLoader.item && settingsLoader.item.hasUnsavedChanges) {
            root.pendingPageIndex = index;
            settingsLoader.item.requestLeave();
            return;
        }
        root.pageIndex = index;
    }

    function onSettingsLeaveAccepted() {
        const target = root.pendingPageIndex;
        root.pendingPageIndex = -1;
        root.pageIndex = target >= 0 && target < root.destinations.length ? target : 0;
    }

    function showGlobalSettings(page) {
        const target = page || "";
        if (root.pageIndex === 2 && settingsLoader.item) {
            settingsLoader.item.openPage(target);
            return;
        }
        root.pendingGlobalSettingsPage = target;
        root.navigateTo(2);
        if (root.pageIndex === 2 && settingsLoader.item) {
            root.pendingGlobalSettingsPage = "";
            settingsLoader.item.openPage(target);
        }
    }

    function showNewInstance() {
        if (newInstanceLoader.item) {
            newInstanceLoader.item.open();
            return;
        }
        pendingNewInstanceOpen = true;
        newInstanceLoader.active = true;
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Md3NavigationRail {
            visible: !root.compact
            Layout.fillHeight: true
            extended: root.railExtended
            items: root.destinations
            currentIndex: root.pageIndex
            accountName: launcher.defaultAccountName
            accountId: launcher.defaultAccountId
            accountHasFace: launcher.defaultAccountHasFace
            accountRevision: launcher.accounts.revision
            onActivated: (index) => root.navigateTo(index)
            onAccountClicked: root.navigateTo(1)
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Compact top app bar (the settings page brings its own header)
            Rectangle {
                visible: root.compact && root.pageIndex !== 2
                Layout.fillWidth: true
                Layout.preferredHeight: 64
                color: Md3.surface

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 12

                    Rectangle {
                        implicitWidth: 40
                        implicitHeight: 40
                        radius: 12
                        color: Md3.primaryContainer

                        Md3Icon {
                            anchors.centerIn: parent
                            name: "sports_esports"
                            size: 24
                            color: Md3.onPrimaryContainer
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0

                        Text {
                            Layout.fillWidth: true
                            text: root.destinations[Math.max(0, root.pageIndex)].label
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.titleLarge
                            font.weight: Font.DemiBold
                        }

                        Text {
                            Layout.fillWidth: true
                            text: launcher.launcherDisplayName
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.labelSmall
                        }
                    }

                    Md3Avatar {
                        id: compactAvatar
                        accountId: launcher.defaultAccountId
                        name: launcher.defaultAccountName
                        hasFace: launcher.defaultAccountHasFace
                        revision: launcher.accounts.revision
                        size: 36
                        scale: avatarMouse.containsMouse ? 1.05 : 1
                        activeFocusOnTab: true
                        Accessible.role: Accessible.Button
                        Accessible.name: launcher.defaultAccountName.length > 0
                                         ? launcher.defaultAccountName : qsTr("Accounts")
                        Accessible.focusable: true
                        Accessible.onPressAction: root.navigateTo(1)
                        Keys.onReturnPressed: root.navigateTo(1)
                        Keys.onEnterPressed: root.navigateTo(1)
                        Keys.onSpacePressed: root.navigateTo(1)
                        Behavior on scale { NumberAnimation { duration: 120 } }

                        Rectangle {
                            anchors.fill: parent
                            radius: width / 2
                            color: "transparent"
                            border.width: compactAvatar.activeFocus ? 2 : 0
                            border.color: Md3.primary
                        }

                        MouseArea {
                            id: avatarMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onPressed: (mouse) => {
                                if (mouse.button === Qt.LeftButton)
                                    compactAvatar.forceActiveFocus();
                            }
                            onClicked: root.navigateTo(1)
                        }
                    }
                }
            }

            // ---- Long-running operation banner -----------------------------
            Rectangle {
                id: operationBar
                Layout.fillWidth: true
                Layout.preferredHeight: launcher.operationBusy ? 64 : 0
                visible: Layout.preferredHeight > 0
                color: Md3.secondaryContainer
                clip: true

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 20
                    anchors.rightMargin: 8
                    spacing: 12

                    Md3Icon {
                        name: "sync"
                        size: 22
                        color: Md3.onSecondaryContainer
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6

                        Text {
                            Layout.fillWidth: true
                            text: launcher.operationStatus
                            color: Md3.onSecondaryContainer
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodyMedium
                            font.weight: Font.Medium
                            elide: Text.ElideRight
                        }

                        Md3Progress {
                            Layout.fillWidth: true
                            value: launcher.operationProgress
                            color: Md3.primary
                            trackColor: Qt.rgba(Md3.onSecondaryContainer.r, Md3.onSecondaryContainer.g, Md3.onSecondaryContainer.b, 0.15)
                            thickness: 3
                        }
                    }

                    Md3IconButton {
                        icon: "cancel"
                        tooltip: qsTr("Cancel operation")
                        onClicked: launcher.cancelOperation()
                    }
                }
            }

            Item {
                id: pageStack
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true

                Loader {
                    id: homeLoader
                    anchors.fill: parent
                    active: true
                    source: "pages/HomePage.qml"

                    readonly property int pageSlot: 0
                    readonly property bool isCurrentPage: root.pageIndex === pageSlot
                    visible: root.pageVisible(pageSlot)
                    enabled: isCurrentPage
                    opacity: root.pageOpacity(pageSlot)
                    transform: Translate { x: root.pageOffset(homeLoader.pageSlot) }
                }
                Loader {
                    id: accountsLoader
                    anchors.fill: parent
                    active: root.pageIndex === 1 || root.accountsLoaded
                    source: "pages/AccountsPage.qml"
                    onLoaded: root.accountsLoaded = true

                    readonly property int pageSlot: 1
                    readonly property bool isCurrentPage: root.pageIndex === pageSlot
                    visible: root.pageVisible(pageSlot)
                    enabled: isCurrentPage
                    opacity: root.pageOpacity(pageSlot)
                    transform: Translate { x: root.pageOffset(accountsLoader.pageSlot) }
                }
                Loader {
                    id: settingsLoader
                    anchors.fill: parent
                    active: root.pageIndex === 2 || root.settingsLoaded
                    source: "pages/SettingsPage.qml"
                    onLoaded: {
                        root.settingsLoaded = true;
                        item.leaveAccepted.connect(root.onSettingsLeaveAccepted);
                        item.leaveCancelled.connect(function() { root.pendingPageIndex = -1; });
                        const page = root.pendingGlobalSettingsPage;
                        root.pendingGlobalSettingsPage = "";
                        if (page.length > 0)
                            item.openPage(page);
                    }

                    readonly property int pageSlot: 2
                    readonly property bool isCurrentPage: root.pageIndex === pageSlot
                    visible: root.pageVisible(pageSlot)
                    enabled: isCurrentPage
                    opacity: root.pageOpacity(pageSlot)
                    transform: Translate { x: root.pageOffset(settingsLoader.pageSlot) }
                }
                Loader {
                    id: logsLoader
                    anchors.fill: parent
                    active: root.pageIndex === 3 || root.logsLoaded
                    source: "pages/LogsPage.qml"
                    onLoaded: root.logsLoaded = true

                    readonly property int pageSlot: 3
                    readonly property bool isCurrentPage: root.pageIndex === pageSlot
                    visible: root.pageVisible(pageSlot)
                    enabled: isCurrentPage
                    opacity: root.pageOpacity(pageSlot)
                    transform: Translate { x: root.pageOffset(logsLoader.pageSlot) }
                }
            }

            Md3NavigationBar {
                visible: root.compact
                Layout.fillWidth: true
                Layout.preferredHeight: 80
                items: root.destinations
                currentIndex: root.pageIndex
                onActivated: (index) => root.navigateTo(index)
            }
        }
    }

    // ---- Global snackbar ---------------------------------------------------
    Md3Snackbar {
        id: globalToast
        objectName: "globalToast"
        bottomOffset: root.compact ? 80 : 0
    }

    Connections {
        target: launcher
        function onToastRequested(message) {
            globalToast.showMessage(message);
        }
        function onErrorOccurred(title, message) {
            errorDialog.errorTitle = title;
            errorDialog.errorMessage = message;
            errorDialog.open();
        }
        function onNewInstanceRequested() {
            root.showNewInstance();
        }
    }

    Connections {
        target: accountController
        function onSignInChanged() {
            if (accountController.signingIn || accountController.signInFormActive
                    || accountController.signInError.length > 0)
                signInLoader.active = true;
        }
    }

    Connections {
        target: accountController.skins
        function onOpenRequested() {
            if (!skinManagerLoader.item)
                root.showSkinManager();
        }
    }

    // ---- Error dialog ------------------------------------------------------
    Md3Dialog {
        id: errorDialog
        objectName: "errorDialog"
        property string errorTitle: qsTr("Something went wrong")
        property string errorMessage: ""

        title: errorTitle
        description: errorMessage
        confirmText: qsTr("Close")
        cancelText: ""
        onConfirmed: { }

        Md3Button {
            Layout.alignment: Qt.AlignRight
            text: qsTr("Copy details")
            icon: "content_copy"
            variant: "text"
            onClicked: launcher.copyToClipboard(errorDialog.errorTitle + "\n\n" + errorDialog.errorMessage)
        }
    }

    // ---- Sign-in (Microsoft, Ely.by, device code and browser fallback) -----
    Loader {
        id: signInLoader
        active: false
        source: "pages/SignInDialog.qml"
        onLoaded: item.syncOpenState()
    }

    // ---- Skin & cape manager -----------------------------------------------
    Loader {
        id: skinManagerLoader
        active: false
        source: "pages/SkinManagerDialog.qml"
        onLoaded: {
            item.controller = accountController.skins;
            if (root.pendingSkinManagerOpen) {
                root.pendingSkinManagerOpen = false;
                item.open();
            }
        }
    }

    Connections {
        target: launcher
        function onGlobalSettingsRequested(page) {
            root.showGlobalSettings(page);
        }
    }

    Connections {
        target: launcher.globalSettings
        function onErrorOccurred(title, message) {
            errorDialog.errorTitle = title;
            errorDialog.errorMessage = message;
            errorDialog.open();
        }
        function onInfoOccurred(title, message) {
            globalToast.showMessage(title.length > 0 ? title + " — " + message : message);
        }
    }

    // ---- New instance ------------------------------------------------------
    Loader {
        id: newInstanceLoader
        active: false
        source: "pages/NewInstanceDialog.qml"
        onLoaded: {
            if (root.pendingNewInstanceOpen) {
                root.pendingNewInstanceOpen = false;
                item.open();
            }
        }
    }

    // ---- Shortcuts ---------------------------------------------------------
    Shortcut { sequence: "Ctrl+1"; enabled: !root.modalOpen; onActivated: root.navigateTo(0) }
    Shortcut { sequence: "Ctrl+2"; enabled: !root.modalOpen; onActivated: root.navigateTo(1) }
    Shortcut { sequence: "Ctrl+3"; enabled: !root.modalOpen; onActivated: root.navigateTo(2) }
    Shortcut { sequence: "Ctrl+4"; enabled: !root.modalOpen; onActivated: root.navigateTo(3) }
    Shortcut { sequence: "Ctrl+,"; enabled: !root.modalOpen; onActivated: launcher.openGlobalSettings() }
    Shortcut { sequence: "Ctrl+Tab"; enabled: !root.modalOpen; onActivated: root.navigateTo((root.pageIndex + 1) % 4) }
}
