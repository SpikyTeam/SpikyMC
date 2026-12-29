import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Flickable {
    id: page

    readonly property var s: instanceSettings.settings
    readonly property var allLoaders: [
        { id: "fabric", label: "Fabric" },
        { id: "quilt", label: "Quilt" },
        { id: "forge", label: "Forge" },
        { id: "neoforge", label: "NeoForge" },
        { id: "liteloader", label: "LiteLoader" },
        { id: "babric", label: "Babric" },
        { id: "bta-babric", label: "BTA Fabric" },
        { id: "legacy-fabric", label: "Legacy Fabric" },
        { id: "ornithe", label: "Ornithe" },
        { id: "rift", label: "Rift" }
    ]

    contentWidth: width
    contentHeight: content.implicitHeight + 32
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

    function hasLoader(id) {
        const list = page.s.ModDownloadLoaders || [];
        return list.indexOf(id) >= 0;
    }

    function toggleLoader(id) {
        const list = (page.s.ModDownloadLoaders || []).slice();
        const index = list.indexOf(id);
        if (index >= 0)
            list.splice(index, 1);
        else
            list.push(id);
        instanceSettings.setValue("ModDownloadLoaders", list);
    }

    ColumnLayout {
        id: content
        x: Math.max(16, (page.width - 880) / 2)
        y: 16
        width: Math.min(880, page.width - 32)
        spacing: 16

        // ---- Mod download loaders -----------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "download"
            title: qsTr("Mod download loaders")
            description: qsTr("Which loaders are considered when downloading mods")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Override loader selection")
                description: qsTr("Otherwise loaders compatible with the instance are used")

                Md3Switch {
                    checked: page.s.OverrideModDownloadLoaders
                    accessibleName: qsTr("Override mod download loaders")
                    onToggled: instanceSettings.setValue("OverrideModDownloadLoaders", checked)
                }
            }

            Flow {
                Layout.fillWidth: true
                spacing: 8
                enabled: page.s.OverrideModDownloadLoaders
                opacity: enabled ? 1.0 : 0.5

                Repeater {
                    model: page.allLoaders

                    delegate: Md3Chip {
                        required property var modelData
                        text: modelData.label
                        selected: page.hasLoader(modelData.id)
                        onClicked: page.toggleLoader(modelData.id)
                    }
                }
            }
        }

        // ---- Latest Minecraft version -------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "update"
            title: qsTr("Minecraft updates")
            description: qsTr("How the version changer picks the newest release")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Use latest Minecraft version")
                description: qsTr("Offer the newest compatible version when changing components")

                Md3Switch {
                    checked: page.s.UseLatestMinecraftVersion
                    accessibleName: qsTr("Use latest Minecraft version")
                    onToggled: instanceSettings.setValue("UseLatestMinecraftVersion", checked)
                }
            }

            Row {
                spacing: 8
                enabled: page.s.UseLatestMinecraftVersion
                opacity: enabled ? 1.0 : 0.5

                Md3Chip {
                    text: qsTr("Stable releases only")
                    icon: "verified"
                    selected: page.s.UseLatestMinecraftVersionType === "release"
                    onClicked: instanceSettings.setValue("UseLatestMinecraftVersionType", "release")
                }

                Md3Chip {
                    text: qsTr("Any version")
                    icon: "public"
                    selected: page.s.UseLatestMinecraftVersionType === "any"
                    onClicked: instanceSettings.setValue("UseLatestMinecraftVersionType", "any")
                }
            }
        }

        // ---- Native workarounds -------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "build"
            title: qsTr("Native libraries")
            description: qsTr("Use system GLFW, OpenAL and SDL instead of bundled copies")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Override global settings")
                description: qsTr("Use custom native library options for this instance")

                Md3Switch {
                    checked: page.s.OverrideNativeWorkarounds
                    accessibleName: qsTr("Override native library settings")
                    onToggled: instanceSettings.setValue("OverrideNativeWorkarounds", checked)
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
                enabled: page.s.OverrideNativeWorkarounds
                opacity: enabled ? 1.0 : 0.5

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Use system GLFW")
                    description: qsTr("Replaces the bundled windowing library")

                    Md3Switch {
                        checked: page.s.UseNativeGLFW
                        accessibleName: qsTr("Use system GLFW")
                        onToggled: instanceSettings.setValue("UseNativeGLFW", checked)
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    visible: page.s.UseNativeGLFW
                    spacing: 8

                    Md3TextField {
                        id: glfwPathField
                        Layout.fillWidth: true
                        label: qsTr("Custom GLFW library")
                        containerColor: Md3.surfaceContainerLow
                        placeholderText: instanceSettings.detectedGlfwPath.length > 0
                                         ? instanceSettings.detectedGlfwPath
                                         : qsTr("Detected automatically")
                        text: page.s.CustomGLFWPath
                        showClearButton: true
                        onEdited: instanceSettings.setValue("CustomGLFWPath", text)
                    }

                    Md3Button {
                        text: qsTr("Browse…")
                        icon: "folder_open"
                        variant: "outlined"
                        onClicked: {
                            const path = instanceSettings.selectNativeLibrary(qsTr("Select GLFW library"),
                                                                              page.s.CustomGLFWPath);
                            if (path.length > 0) {
                                instanceSettings.setValue("CustomGLFWPath", path);
                                glfwPathField.text = path;
                            }
                        }
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Use system OpenAL")
                    description: qsTr("Replaces the bundled audio library")

                    Md3Switch {
                        checked: page.s.UseNativeOpenAL
                        accessibleName: qsTr("Use system OpenAL")
                        onToggled: instanceSettings.setValue("UseNativeOpenAL", checked)
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    visible: page.s.UseNativeOpenAL
                    spacing: 8

                    Md3TextField {
                        id: openAlPathField
                        Layout.fillWidth: true
                        label: qsTr("Custom OpenAL library")
                        containerColor: Md3.surfaceContainerLow
                        placeholderText: instanceSettings.detectedOpenALPath.length > 0
                                         ? instanceSettings.detectedOpenALPath
                                         : qsTr("Detected automatically")
                        text: page.s.CustomOpenALPath
                        showClearButton: true
                        onEdited: instanceSettings.setValue("CustomOpenALPath", text)
                    }

                    Md3Button {
                        text: qsTr("Browse…")
                        icon: "folder_open"
                        variant: "outlined"
                        onClicked: {
                            const path = instanceSettings.selectNativeLibrary(qsTr("Select OpenAL library"),
                                                                              page.s.CustomOpenALPath);
                            if (path.length > 0) {
                                instanceSettings.setValue("CustomOpenALPath", path);
                                openAlPathField.text = path;
                            }
                        }
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Use system SDL")
                    description: qsTr("Replaces the bundled SDL library")

                    Md3Switch {
                        checked: page.s.UseNativeSDL
                        accessibleName: qsTr("Use system SDL")
                        onToggled: instanceSettings.setValue("UseNativeSDL", checked)
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    visible: page.s.UseNativeSDL
                    spacing: 8

                    Md3TextField {
                        id: sdlPathField
                        Layout.fillWidth: true
                        label: qsTr("Custom SDL library")
                        containerColor: Md3.surfaceContainerLow
                        placeholderText: instanceSettings.detectedSdlPath.length > 0
                                         ? instanceSettings.detectedSdlPath
                                         : qsTr("Detected automatically")
                        text: page.s.CustomSDLPath
                        showClearButton: true
                        onEdited: instanceSettings.setValue("CustomSDLPath", text)
                    }

                    Md3Button {
                        text: qsTr("Browse…")
                        icon: "folder_open"
                        variant: "outlined"
                        onClicked: {
                            const path = instanceSettings.selectNativeLibrary(qsTr("Select SDL library"),
                                                                              page.s.CustomSDLPath);
                            if (path.length > 0) {
                                instanceSettings.setValue("CustomSDLPath", path);
                                sdlPathField.text = path;
                            }
                        }
                    }
                }
            }
        }

        // ---- Legacy tweaks -------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "bug_report"
            title: qsTr("Legacy tweaks")
            description: qsTr("Fixes for older Minecraft versions")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Override global settings")
                description: qsTr("Use custom legacy tweaks for this instance")

                Md3Switch {
                    checked: page.s.OverrideLegacySettings
                    accessibleName: qsTr("Override legacy settings")
                    onToggled: instanceSettings.setValue("OverrideLegacySettings", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                enabled: page.s.OverrideLegacySettings
                opacity: enabled ? 1.0 : 0.5
                title: qsTr("Online fixes")
                description: qsTr("Apply compatibility patches for online play on old versions")

                Md3Switch {
                    checked: page.s.OnlineFixes
                    enabled: page.s.OverrideLegacySettings
                    accessibleName: qsTr("Online fixes")
                    onToggled: instanceSettings.setValue("OnlineFixes", checked)
                }
            }
        }

        Item { Layout.preferredHeight: 8 }
    }
}
