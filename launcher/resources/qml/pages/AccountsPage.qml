import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Account overview: the active account, the full account list and actions to
    add, switch, refresh, re-authenticate, manage skins and remove accounts.
*/
Item {
    id: page
    objectName: "accountsPage"

    property bool compact: width < 900
    property bool embedded: false

    readonly property bool dialogOpen: addAccountMenu.opened || accountMenu.opened
                                       || offlineDialog.opened || removeDialog.opened

    function openAccountMenuFor(anchor, account) {
        accountMenu.accountId = account.internalId;
        accountMenu.accountName = account.name;
        accountMenu.provider = account.provider;
        accountMenu.isDefault = account.isDefault;
        accountMenu.active = account.active;
        accountMenu.canMoveUp = account.rowIndex > 0;
        accountMenu.canMoveDown = account.rowIndex < launcher.accounts.count - 1;
        accountMenu.openAnchored(anchor);
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: page.compact ? 16 : 24
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                visible: !page.embedded
                spacing: 2

                Text {
                    text: qsTr("Accounts")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.headlineMedium
                    font.weight: Font.DemiBold
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Choose who is playing. The active account is used for every launch.")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyMedium
                    elide: Text.ElideRight
                }
            }

            Item { Layout.fillWidth: true }

            Md3Button {
                id: addAccountButton
                text: page.compact ? qsTr("Add") : qsTr("Add account")
                icon: "person_add"
                onClicked: addAccountMenu.openAnchored(addAccountButton)
            }
        }

        // Active account hero
        Rectangle {
            Layout.fillWidth: true
            visible: launcher.hasAccounts
            implicitHeight: 96
            radius: Md3.shapeLarge
            color: Md3.primaryContainer

            RowLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 16

                Md3Avatar {
                    accountId: launcher.defaultAccountId
                    name: launcher.defaultAccountName
                    hasFace: launcher.defaultAccountHasFace
                    revision: launcher.accounts.revision
                    size: 56
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignLeft | Qt.AlignVCenter
                    spacing: 2

                    Text {
                        Layout.alignment: Qt.AlignLeft
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignLeft
                        text: launcher.defaultAccountName.length > 0 ? launcher.defaultAccountName : qsTr("No active account")
                        color: Md3.onPrimaryContainer
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.titleMedium
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }

                    Text {
                        Layout.alignment: Qt.AlignLeft
                        text: launcher.defaultAccountName.length > 0
                              ? qsTr("Active account")
                              : qsTr("Pick an account below to make it active")
                        color: Md3.onPrimaryContainer
                        opacity: 0.85
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodySmall
                    }
                }

                Md3Icon {
                    visible: launcher.defaultAccountName.length > 0
                    name: "verified"
                    size: 24
                    color: Md3.onPrimaryContainer
                }
            }
        }

        // Account list
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Md3.shapeLarge
            color: Md3.surfaceContainerLow
            border.width: 1
            border.color: Md3.outlineVariant

            ListView {
                id: accountList
                anchors.fill: parent
                anchors.margins: 8
                clip: true
                spacing: 4
                model: launcher.accounts
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                delegate: Item {
                    id: accountRow
                    readonly property string internalId: model.internalId
                    readonly property string name: model.name
                    readonly property string type: model.type
                    readonly property string typeLabel: model.typeLabel
                    readonly property string provider: model.provider
                    readonly property string status: model.status
                    readonly property bool isDefault: model.isDefault
                    readonly property bool needsRefresh: model.needsRefresh
                    readonly property bool active: model.active
                    readonly property string error: model.error
                    readonly property bool hasFace: model.hasFace
                    readonly property int rowIndex: index

                    width: accountList.width
                    height: accountRow.error.length > 0 ? 88 : 72

                    Accessible.role: Accessible.ListItem
                    Accessible.name: accountRow.name
                    Accessible.description: accountRow.typeLabel
                                            + (accountRow.status.length > 0 ? " · " + accountRow.status : "")
                                            + (accountRow.error.length > 0 ? " · " + accountRow.error : "")

                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 4
                        radius: Md3.shapeMedium
                        color: accountRow.isDefault
                               ? Md3.secondaryContainer
                               : (accountHover.hovered ? Md3.surfaceContainerHigh : "transparent")
                        Behavior on color { ColorAnimation { duration: 140 } }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 8
                            spacing: 12

                            Md3Avatar {
                                accountId: accountRow.internalId
                                name: accountRow.name
                                hasFace: accountRow.hasFace
                                revision: launcher.accounts.revision
                                size: 44
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                RowLayout {
                                    spacing: 8

                                    Text {
                                        Layout.maximumWidth: Math.max(80, accountRow.width - 300)
                                        text: accountRow.name
                                        color: Md3.onSurface
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.titleSmall
                                        font.weight: Font.DemiBold
                                        elide: Text.ElideRight
                                    }

                                    Rectangle {
                                        visible: accountRow.isDefault
                                        implicitWidth: defaultText.implicitWidth + 12
                                        implicitHeight: 18
                                        radius: 9
                                        color: Md3.primary

                                        Text {
                                            id: defaultText
                                            anchors.centerIn: parent
                                            text: qsTr("Active")
                                            color: Md3.onPrimary
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.labelSmall
                                            font.weight: Font.DemiBold
                                        }
                                    }

                                    Rectangle {
                                        visible: accountRow.needsRefresh
                                        implicitWidth: refreshText.implicitWidth + 12
                                        implicitHeight: 18
                                        radius: 9
                                        color: Md3.errorContainer

                                        Text {
                                            id: refreshText
                                            anchors.centerIn: parent
                                            text: qsTr("Needs refresh")
                                            color: Md3.onErrorContainer
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.labelSmall
                                            font.weight: Font.Medium
                                        }
                                    }

                                    Item { Layout.fillWidth: true }
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: accountRow.typeLabel + (accountRow.status.length > 0 ? " · " + accountRow.status : "")
                                    color: accountRow.error.length > 0 ? Md3.error : Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodySmall
                                    elide: Text.ElideRight
                                }

                                Text {
                                    Layout.fillWidth: true
                                    visible: accountRow.error.length > 0
                                    text: accountRow.error
                                    color: Md3.error
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodySmall
                                    elide: Text.ElideRight
                                }
                            }

                            Md3Button {
                                visible: !accountRow.isDefault
                                text: qsTr("Use")
                                variant: "text"
                                enabled: !accountRow.active
                                onClicked: accountController.setDefaultAccount(accountRow.internalId)
                            }

                            Md3IconButton {
                                visible: accountRow.provider !== "offline"
                                icon: accountRow.active ? "pending" : "refresh"
                                enabled: !accountRow.active
                                tooltip: accountRow.active ? qsTr("Refreshing...") : qsTr("Refresh session")
                                accessibleName: tooltip
                                onClicked: accountController.refreshAccount(accountRow.internalId)
                            }

                            Md3IconButton {
                                id: menuButton
                                icon: "more_vert"
                                tooltip: qsTr("Account actions")
                                accessibleName: tooltip
                                onClicked: page.openAccountMenuFor(menuButton, accountRow)
                            }
                        }

                        HoverHandler { id: accountHover }
                    }
                }
            }

            EmptyState {
                anchors.centerIn: parent
                visible: !launcher.hasAccounts
                icon: "account_circle"
                title: qsTr("No accounts yet")
                description: qsTr("Sign in with Microsoft or Ely.by for online play, or add an offline account to play locally.")
                actionText: qsTr("Add account")
                actionIcon: "person_add"
                onActionClicked: addAccountMenu.openAnchored(addAccountButton)
            }
        }

        Text {
            Layout.fillWidth: true
            visible: launcher.hasAccounts
            text: qsTr("Use the account menu to re-authenticate, manage skins, reorder or remove accounts. Sessions refresh automatically before they expire.")
            color: Md3.onSurfaceVariant
            font.family: Md3.fontFamily
            font.pixelSize: Md3.bodySmall
            wrapMode: Text.Wrap
        }
    }

    // Add account menu
    Md3Menu {
        id: addAccountMenu
        items: [
            {
                text: qsTr("Microsoft account"),
                icon: "account_circle",
                enabled: accountController.canSignInMicrosoft
            },
            {
                text: qsTr("Ely.by account"),
                icon: "public",
                enabled: accountController.canSignInEly
            },
            { separator: true },
            {
                text: qsTr("Offline account"),
                icon: "person_add"
            }
        ]
        onTriggered: (index) => {
            if (index === 0)
                accountController.signIn("msa");
            else if (index === 1)
                accountController.signIn("ely");
            else if (index === 3)
                offlineDialog.open();
        }
    }

    // Per-account actions menu
    Md3Menu {
        id: accountMenu
        property string accountId: ""
        property string accountName: ""
        property string provider: ""
        property bool isDefault: false
        property bool active: false
        property bool canMoveUp: false
        property bool canMoveDown: false

        items: [
            {
                text: qsTr("Set as active"),
                icon: "check_circle",
                enabled: !accountMenu.isDefault && !accountMenu.active,
                action: "default"
            },
            {
                text: qsTr("Sign in again"),
                icon: "account_circle",
                enabled: accountMenu.provider !== "offline" && !accountMenu.active,
                action: "reauth"
            },
            {
                text: qsTr("Refresh session"),
                icon: "sync",
                enabled: accountMenu.provider !== "offline" && !accountMenu.active,
                action: "refresh"
            },
            {
                text: qsTr("Manage skins"),
                icon: "palette",
                enabled: accountMenu.provider !== "offline" && !accountMenu.active,
                action: "skins"
            },
            {
                text: qsTr("Move up"),
                icon: "arrow_upward",
                enabled: accountMenu.canMoveUp,
                action: "up"
            },
            {
                text: qsTr("Move down"),
                icon: "arrow_downward",
                enabled: accountMenu.canMoveDown,
                action: "down"
            },
            { separator: true },
            {
                text: qsTr("Remove account"),
                icon: "delete",
                destructive: true,
                enabled: !accountMenu.active,
                action: "remove"
            }
        ]
        onTriggered: (index) => {
            const item = items[index];
            if (!item || !item.action)
                return;
            const action = item.action;
            if (action === "default") {
                accountController.setDefaultAccount(accountId);
            } else if (action === "reauth") {
                accountController.reauthenticate(accountId);
            } else if (action === "refresh") {
                accountController.refreshAccount(accountId);
            } else if (action === "skins") {
                accountController.skins.openFor(accountId);
            } else if (action === "up") {
                accountController.moveAccount(accountId, -1);
            } else if (action === "down") {
                accountController.moveAccount(accountId, 1);
            } else if (action === "remove") {
                removeDialog.accountId = accountId;
                removeDialog.accountName = accountName;
                removeDialog.open();
            }
        }
    }

    // Offline account dialog
    Md3Dialog {
        id: offlineDialog
        objectName: "offlineDialog"

        readonly property bool validUsername: /^[A-Za-z0-9_]{3,16}$/.test(username.text.trim())

        title: qsTr("Add offline account")
        description: qsTr("Offline accounts let you play single-player and on servers that run in offline mode. No password is required.")
        confirmText: qsTr("Add account")
        confirmEnabled: validUsername

        onConfirmed: {
            accountController.addOfflineAccount(username.text);
            username.text = "";
        }

        onOpened: username.forceInputFocus()
        onClosed: username.text = ""

        Md3TextField {
            id: username
            Layout.fillWidth: true
            label: qsTr("Username")
            placeholderText: "Steve"
            containerColor: Md3.surfaceContainerHigh
            error: username.text.length > 0 && !offlineDialog.validUsername
            helperText: qsTr("3–16 characters: letters, numbers and underscores.")
            maximumLength: 16
            onAccepted: if (offlineDialog.confirmEnabled) offlineDialog.confirm()
        }
    }

    // Remove account confirmation
    Md3Dialog {
        id: removeDialog
        objectName: "removeAccountDialog"

        property string accountId: ""
        property string accountName: ""

        title: qsTr("Remove account?")
        description: qsTr("Remove \"%1\" from SpikyMC? Stored game data and instances are not affected.").arg(accountName)
        confirmText: qsTr("Remove")
        cancelText: qsTr("Cancel")
        destructive: true

        onConfirmed: accountController.removeAccount(accountId)
        onClosed: {
            accountId = "";
            accountName = "";
        }
    }
}
