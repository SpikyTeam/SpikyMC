import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../components"

Flickable {
    id: page

    readonly property var s: globalSettings.settings

    contentWidth: width
    contentHeight: content.implicitHeight + 32
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

    ColumnLayout {
        id: content
        x: Math.max(16, (page.width - 860) / 2)
        y: 16
        width: Math.min(860, page.width - 32)
        spacing: 16

        SettingsCard {
            Layout.fillWidth: true
            icon: "link"
            title: qsTr("Discord Rich Presence")
            description: qsTr("Show what you are doing in SpikyMC on your Discord profile")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Enable Discord RPC")
                description: qsTr("Requires Discord to be running on the same computer")

                Md3Switch {
                    checked: page.s.DiscordPresence
                    accessibleName: qsTr("Enable Discord RPC")
                    onToggled: globalSettings.setValue("DiscordPresence", checked)
                }
            }
        }

        SettingsCard {
            Layout.fillWidth: true
            icon: "visibility"
            title: qsTr("What to show")
            description: qsTr("Choose which details are visible to other Discord users")

            ColumnLayout {
                Layout.fillWidth: true
                enabled: page.s.DiscordPresence
                opacity: enabled ? 1 : 0.5
                spacing: 16

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Show status while browsing the launcher")
                    description: qsTr("Display a presence while no game is running")

                    Md3Switch {
                        checked: page.s.DiscordShowLauncherPresence
                        accessibleName: qsTr("Show status while browsing the launcher")
                        onToggled: globalSettings.setValue("DiscordShowLauncherPresence", checked)
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Show status while playing")
                    description: qsTr("Display the active instance while a game is running")

                    Md3Switch {
                        checked: page.s.DiscordShowGamePresence
                        accessibleName: qsTr("Show status while playing")
                        onToggled: globalSettings.setValue("DiscordShowGamePresence", checked)
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Show instance name")
                    description: qsTr("Include the name of the running instance")

                    Md3Switch {
                        checked: page.s.DiscordShowInstanceName
                        accessibleName: qsTr("Show instance name")
                        onToggled: globalSettings.setValue("DiscordShowInstanceName", checked)
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Show instance version")
                    description: qsTr("Include the Minecraft version of the running instance")

                    Md3Switch {
                        checked: page.s.DiscordShowVersion
                        accessibleName: qsTr("Show instance version")
                        onToggled: globalSettings.setValue("DiscordShowVersion", checked)
                    }
                }
            }
        }

        Item {
            Layout.fillWidth: true
            implicitHeight: 8
        }
    }
}
