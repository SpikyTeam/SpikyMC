import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Flickable {
    id: page

    readonly property var s: instanceSettings.settings
    readonly property bool canWorldJoin: instanceSettings.quickPlaySupported

    signal versionRequested()

    contentWidth: width
    contentHeight: content.implicitHeight + 32
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

    function worldIndex(folderName) {
        const list = instanceSettings.worlds;
        for (let i = 0; i < list.length; i++) {
            if (list[i].folderName === folderName)
                return i;
        }
        return -1;
    }

    function commitNumber(field, key, fallback, minimum) {
        const value = parseInt(field.text, 10);
        if (isNaN(value)) {
            const current = instanceSettings.settings[key];
            field.text = String(current !== undefined ? current : fallback);
            return;
        }
        const clamped = Math.max(minimum, value);
        field.text = String(clamped);
        instanceSettings.setValue(key, clamped);
    }

    ColumnLayout {
        id: content
        x: Math.max(16, (page.width - 880) / 2)
        y: 16
        width: Math.min(880, page.width - 32)
        spacing: 16

        // ---- Version summary ----------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "view_list"
            title: qsTr("Version & loader")
            description: qsTr("What this instance currently runs")

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 64
                    radius: Md3.shapeMedium
                    color: Md3.surfaceContainer

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 16
                        anchors.rightMargin: 16
                        anchors.topMargin: 10
                        spacing: 2

                        Text {
                            text: qsTr("Minecraft")
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.labelSmall
                        }

                        Text {
                            Layout.fillWidth: true
                            text: instanceSettings.minecraftVersion
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.titleMedium
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 64
                    radius: Md3.shapeMedium
                    color: Md3.surfaceContainer

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 16
                        anchors.rightMargin: 16
                        anchors.topMargin: 10
                        spacing: 2

                        Text {
                            text: qsTr("Loader")
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.labelSmall
                        }

                        Text {
                            Layout.fillWidth: true
                            text: instanceSettings.loader
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.titleMedium
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }
                    }
                }
            }

            Md3Button {
                Layout.alignment: Qt.AlignRight
                text: qsTr("Change version…")
                icon: "edit"
                variant: "outlined"
                onClicked: page.versionRequested()
            }
        }

        // ---- Game window ---------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "sports_esports"
            title: qsTr("Game window")
            description: qsTr("Window size and launch behaviour")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Override global settings")
                description: qsTr("Use custom window options for this instance")

                Md3Switch {
                    checked: page.s.OverrideWindow
                    accessibleName: qsTr("Override global window settings")
                    onToggled: instanceSettings.setValue("OverrideWindow", checked)
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Md3.outlineVariant
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 12
                enabled: page.s.OverrideWindow
                opacity: enabled ? 1.0 : 0.5

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Start maximized")
                    description: qsTr("May not be supported on all Minecraft versions")

                    Md3Switch {
                        checked: page.s.LaunchMaximized
                        accessibleName: qsTr("Start Minecraft maximized")
                        onToggled: instanceSettings.setValue("LaunchMaximized", checked)
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Md3TextField {
                        id: widthField
                        Layout.preferredWidth: 180
                        label: qsTr("Window width")
                        containerColor: Md3.surfaceContainerLow
                        text: page.s.MinecraftWinWidth
                        inputMethodHints: Qt.ImhDigitsOnly
                        onEditingFinished: page.commitNumber(widthField, "MinecraftWinWidth", 854, 1)
                    }

                    Md3TextField {
                        id: heightField
                        Layout.preferredWidth: 180
                        label: qsTr("Window height")
                        containerColor: Md3.surfaceContainerLow
                        text: page.s.MinecraftWinHeight
                        inputMethodHints: Qt.ImhDigitsOnly
                        onEditingFinished: page.commitNumber(heightField, "MinecraftWinHeight", 480, 1)
                    }

                    Item { Layout.fillWidth: true }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Hide launcher after launch")
                    description: qsTr("When the game window opens, close the launcher window")

                    Md3Switch {
                        checked: page.s.CloseAfterLaunch
                        accessibleName: qsTr("Hide launcher after launch")
                        onToggled: instanceSettings.setValue("CloseAfterLaunch", checked)
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Quit when the game closes")
                    description: qsTr("Close the launcher together with the game window")

                    Md3Switch {
                        checked: page.s.QuitAfterGameStop
                        accessibleName: qsTr("Quit launcher when the game closes")
                        onToggled: instanceSettings.setValue("QuitAfterGameStop", checked)
                    }
                }
            }
        }

        // ---- Console -------------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "terminal"
            title: qsTr("Console window")
            description: qsTr("Control the Minecraft log window")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Override global settings")
                description: qsTr("Use custom console options for this instance")

                Md3Switch {
                    checked: page.s.OverrideConsole
                    accessibleName: qsTr("Override global console settings")
                    onToggled: instanceSettings.setValue("OverrideConsole", checked)
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Md3.outlineVariant
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 12
                enabled: page.s.OverrideConsole
                opacity: enabled ? 1.0 : 0.5

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Show console on launch")
                    description: qsTr("Open the log window when the game starts")

                    Md3Switch {
                        checked: page.s.ShowConsole
                        accessibleName: qsTr("Show console on launch")
                        onToggled: instanceSettings.setValue("ShowConsole", checked)
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Show console on crash")
                    description: qsTr("Open the log window when the game crashes")

                    Md3Switch {
                        checked: page.s.ShowConsoleOnError
                        accessibleName: qsTr("Show console on crash")
                        onToggled: instanceSettings.setValue("ShowConsoleOnError", checked)
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Hide console on exit")
                    description: qsTr("Close the console window when the game stops")

                    Md3Switch {
                        checked: page.s.AutoCloseConsole
                        accessibleName: qsTr("Hide console when the game quits")
                        onToggled: instanceSettings.setValue("AutoCloseConsole", checked)
                    }
                }
            }
        }

        // ---- Playtime ------------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "schedule"
            title: qsTr("Playtime")
            description: qsTr("Tracking how long you play this instance")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Override global settings")
                description: qsTr("Use custom playtime options for this instance")

                Md3Switch {
                    checked: page.s.OverrideGameTime
                    accessibleName: qsTr("Override global playtime settings")
                    onToggled: instanceSettings.setValue("OverrideGameTime", checked)
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Md3.outlineVariant
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 12
                enabled: page.s.OverrideGameTime
                opacity: enabled ? 1.0 : 0.5

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Show playtime")
                    description: qsTr("Display time spent playing instances in the launcher")

                    Md3Switch {
                        checked: page.s.ShowGameTime
                        accessibleName: qsTr("Show playtime")
                        onToggled: instanceSettings.setValue("ShowGameTime", checked)
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Record playtime")
                    description: qsTr("Store how long the game was running")

                    Md3Switch {
                        checked: page.s.RecordGameTime
                        accessibleName: qsTr("Record playtime")
                        onToggled: instanceSettings.setValue("RecordGameTime", checked)
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Count towards total time")
                    description: qsTr("Include this instance in the launcher-wide total")

                    Md3Switch {
                        checked: page.s.CountGameTime
                        accessibleName: qsTr("Count playtime towards total")
                        onToggled: instanceSettings.setValue("CountGameTime", checked)
                    }
                }
            }
        }

        // ---- Auto-join -----------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "lan"
            title: qsTr("Auto-join")
            description: qsTr("Join a server or world right after launch")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Join on launch")
                description: qsTr("Skip the main menu when the game starts")

                Md3Switch {
                    checked: page.s.JoinServerOnLaunch
                    accessibleName: qsTr("Join on launch")
                    onToggled: instanceSettings.setValue("JoinServerOnLaunch", checked)
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 12
                enabled: page.s.JoinServerOnLaunch
                opacity: enabled ? 1.0 : 0.5

                Row {
                    spacing: 8

                    Md3Chip {
                        text: qsTr("Server address")
                        icon: "public"
                        selected: page.s.JoinMode === "server"
                        onClicked: instanceSettings.setValue("JoinMode", "server")
                    }

                    Md3Chip {
                        visible: page.canWorldJoin
                        text: qsTr("Singleplayer world")
                        icon: "map"
                        selected: page.s.JoinMode === "world"
                        onClicked: instanceSettings.setValue("JoinMode", "world")
                    }
                }

                Md3TextField {
                    visible: page.s.JoinMode !== "world" || !page.canWorldJoin
                    Layout.fillWidth: true
                    label: qsTr("Server address")
                    containerColor: Md3.surfaceContainerLow
                    placeholderText: "play.example.com"
                    text: page.s.JoinServerOnLaunchAddress
                    onEdited: instanceSettings.setValue("JoinServerOnLaunchAddress", text)
                }

                Md3ComboBox {
                    visible: page.canWorldJoin && page.s.JoinMode === "world"
                    Layout.fillWidth: true
                    label: qsTr("World")
                    model: instanceSettings.worlds
                    textRole: "folderName"
                    currentIndex: page.worldIndex(page.s.JoinWorldOnLaunch)
                    syncIndexOnActivate: false
                    onActivated: (index) => {
                        const world = instanceSettings.worlds[index];
                        if (world)
                            instanceSettings.setValue("JoinWorldOnLaunch", world.folderName);
                    }
                }

                Text {
                    visible: page.canWorldJoin && page.s.JoinMode === "world" && instanceSettings.worlds.length === 0
                    text: qsTr("No worlds found in this instance yet.")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                }
            }
        }

        // ---- Account override ---------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "account_circle"
            title: qsTr("Account")
            description: qsTr("Launch this instance with a different account")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Use a specific account")
                description: qsTr("Otherwise the launcher default is used")

                Md3Switch {
                    checked: page.s.UseAccountForInstance
                    accessibleName: qsTr("Use a specific account")
                    onToggled: instanceSettings.setValue("UseAccountForInstance", checked)
                }
            }

            Md3ComboBox {
                Layout.fillWidth: true
                visible: instanceSettings.accounts.length > 0
                enabled: page.s.UseAccountForInstance
                opacity: enabled ? 1.0 : 0.5
                label: qsTr("Account")
                model: instanceSettings.accounts
                textRole: "name"
                currentIndex: instanceSettings.accountIndex
                syncIndexOnActivate: false
                onActivated: (index) => instanceSettings.selectAccount(index)
            }

            Text {
                Layout.fillWidth: true
                visible: instanceSettings.accounts.length === 0
                text: qsTr("No accounts are configured in the launcher yet.")
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
            }
        }

        // ---- Ely.by patch --------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "shield"
            title: qsTr("Ely.by patch")
            description: qsTr("Download and apply the Ely.by compatibility patch")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Override global settings")
                description: qsTr("Choose when the patch is applied for this instance")

                Md3Switch {
                    checked: page.s.OverrideElySettings
                    accessibleName: qsTr("Override Ely.by patch settings")
                    onToggled: instanceSettings.setValue("OverrideElySettings", checked)
                }
            }

            Md3ComboBox {
                Layout.fillWidth: true
                enabled: page.s.OverrideElySettings
                opacity: enabled ? 1.0 : 0.5
                label: qsTr("Apply patch")
                model: [
                    qsTr("Always"),
                    qsTr("When using Ely.by or Offline account"),
                    qsTr("When using Ely.by account only"),
                    qsTr("Never")
                ]
                currentIndex: page.s.ElyPatchPreference
                syncIndexOnActivate: false
                onActivated: (index) => instanceSettings.setValue("ElyPatchPreference", index)
            }
        }

        // ---- Global data packs --------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "inventory_2"
            title: qsTr("Global data packs")
            description: qsTr("Install data packs for all worlds when a compatible mod is present")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Enable global data packs")
                description: qsTr("Most mods require a custom path — check the mod's documentation")

                Md3Switch {
                    checked: page.s.GlobalDataPacksEnabled
                    accessibleName: qsTr("Enable global data packs")
                    onToggled: instanceSettings.setValue("GlobalDataPacksEnabled", checked)
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8
                enabled: page.s.GlobalDataPacksEnabled
                opacity: enabled ? 1.0 : 0.5

                Md3TextField {
                    id: dataPacksField
                    Layout.fillWidth: true
                    label: qsTr("Folder path")
                    containerColor: Md3.surfaceContainerLow
                    placeholderText: "datapacks"
                    text: page.s.GlobalDataPacksPath
                    showClearButton: true
                    onEdited: instanceSettings.setValue("GlobalDataPacksPath", text)
                }

                Md3Button {
                    text: qsTr("Browse…")
                    icon: "folder_open"
                    variant: "outlined"
                    onClicked: {
                        const path = instanceSettings.browseDataPacksFolder();
                        if (path.length > 0)
                            dataPacksField.text = path;
                    }
                }
            }
        }

        Item { Layout.preferredHeight: 8 }
    }
}
