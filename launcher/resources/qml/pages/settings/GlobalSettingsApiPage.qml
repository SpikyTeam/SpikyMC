import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../components"

Flickable {
    id: page

    readonly property var s: globalSettings.settings

    function indexOfValue(list, value) {
        for (let i = 0; i < list.length; ++i) {
            if (list[i].value === value)
                return i;
        }
        return 0;
    }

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

        // ---- Paste service -------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "content_copy"
            title: qsTr("Pastebin service")
            description: qsTr("Where logs are uploaded when you share them")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Paste service type")
                description: qsTr("Upload provider used by the Share log action")

                Md3ComboBox {
                    width: 240
                    label: qsTr("Service")
                    model: globalSettings.pasteServices
                    textRole: "label"
                    valueRole: "value"
                    syncIndexOnActivate: false
                    currentIndex: page.indexOfValue(globalSettings.pasteServices, page.s.PastebinType)
                    onActivated: (index) => globalSettings.setValue("PastebinType", globalSettings.pasteServices[index].value)
                }
            }

            Md3TextField {
                Layout.fillWidth: true
                label: qsTr("Custom base URL")
                helperText: qsTr("Leave empty to use the provider default. Check this value after changing the service type.")
                text: page.s.PastebinCustomAPIBase
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("PastebinCustomAPIBase", text)
            }
        }

        // ---- Metadata server -----------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "public"
            title: qsTr("Metadata server")
            description: qsTr("Set a third-party metadata server to use patched libraries or other hacks")

            Md3TextField {
                Layout.fillWidth: true
                label: qsTr("Metadata URL")
                helperText: qsTr("Leave empty to use the default server")
                text: page.s.MetaURLOverride
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("MetaURLOverride", text)
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Refresh on launch")
                description: qsTr("Check the metadata server for updates every time the launcher starts")

                Md3Switch {
                    checked: page.s.MetaRefreshOnLaunch
                    accessibleName: qsTr("Refresh on launch")
                    onToggled: globalSettings.setValue("MetaRefreshOnLaunch", checked)
                }
            }
        }

        // ---- Assets and legacy libraries -----------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "cloud"
            title: qsTr("Assets and legacy libraries")
            description: qsTr("Alternate download servers for game assets and old Minecraft versions")

            Md3TextField {
                Layout.fillWidth: true
                label: qsTr("Assets server URL")
                helperText: qsTr("Leave empty to use the default server")
                text: page.s.ResourceURLOverride
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("ResourceURLOverride", text)
            }

            Md3TextField {
                Layout.fillWidth: true
                label: qsTr("Legacy FML libraries URL")
                helperText: qsTr("Used for Minecraft 1.5.2 and earlier when the default server is unavailable")
                text: page.s.LegacyFMLLibsURLOverride
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("LegacyFMLLibsURLOverride", text)
            }
        }

        // ---- User agent ----------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "description"
            title: qsTr("User agent")
            description: qsTr("Custom HTTP user agent sent with launcher requests")

            Md3TextField {
                Layout.fillWidth: true
                label: qsTr("User agent")
                helperText: qsTr("Leave empty to use the default. $LAUNCHER_VER is replaced with the launcher version.")
                text: page.s.UserAgentOverride
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("UserAgentOverride", text)
            }
        }

        // ---- API keys ------------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "shield"
            title: qsTr("API keys")
            description: qsTr("Replace the built-in client identifiers used by login and mod platforms")

            Md3TextField {
                Layout.fillWidth: true
                label: qsTr("Microsoft authentication client ID")
                helperText: qsTr("Leave empty to use the default application")
                text: page.s.MSAClientIDOverride
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("MSAClientIDOverride", text)
            }

            Md3TextField {
                Layout.fillWidth: true
                label: qsTr("Ely.by authentication client ID")
                helperText: qsTr("Leave empty to use the default application")
                text: page.s.ElyClientIDOverride
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("ElyClientIDOverride", text)
            }

            Md3TextField {
                Layout.fillWidth: true
                label: qsTr("CurseForge API key")
                helperText: qsTr("Leave empty to use the default key")
                text: page.s.FlameKeyOverride
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("FlameKeyOverride", text)
            }

            Md3TextField {
                Layout.fillWidth: true
                label: qsTr("Modrinth token")
                helperText: qsTr("Only needed to access private Modrinth data")
                text: page.s.ModrinthToken
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("ModrinthToken", text)
            }

            Md3TextField {
                Layout.fillWidth: true
                label: qsTr("Technic client ID")
                helperText: qsTr("Only needed to access private Technic data")
                text: page.s.TechnicClientID
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("TechnicClientID", text)
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Fallback to Modrinth for blocked mods")
                description: qsTr("Look for mods on Modrinth when CurseForge blocks third-party downloads")

                Md3Switch {
                    checked: page.s.FallbackMRBlockedMods
                    accessibleName: qsTr("Fallback to Modrinth for blocked mods")
                    onToggled: globalSettings.setValue("FallbackMRBlockedMods", checked)
                }
            }
        }

        Item {
            Layout.fillWidth: true
            implicitHeight: 8
        }
    }
}
