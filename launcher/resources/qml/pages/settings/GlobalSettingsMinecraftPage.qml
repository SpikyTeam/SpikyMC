import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../components"

Flickable {
    id: page

    readonly property var s: globalSettings.settings

    readonly property var elyModes: [
        { value: 0, label: qsTr("Always") },
        { value: 1, label: qsTr("When using Ely.by or Offline account only") },
        { value: 2, label: qsTr("When using Ely.by account only") },
        { value: 3, label: qsTr("Never") }
    ]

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

        // ---- Game window ---------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "sports_esports"
            title: qsTr("Game window")
            description: qsTr("Default window size and launcher behaviour while playing")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Start maximized")
                description: qsTr("Open the game in a maximized window")

                Md3Switch {
                    checked: page.s.LaunchMaximized
                    accessibleName: qsTr("Start maximized")
                    onToggled: globalSettings.setValue("LaunchMaximized", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Window width")
                description: qsTr("Default width of the game window in pixels")

                Md3NumberField {
                    width: 160
                    value: page.s.MinecraftWinWidth
                    from: 1
                    to: 16384
                    label: qsTr("Pixels")
                    onValueEdited: (value) => globalSettings.setValue("MinecraftWinWidth", value)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Window height")
                description: qsTr("Default height of the game window in pixels")

                Md3NumberField {
                    width: 160
                    value: page.s.MinecraftWinHeight
                    from: 1
                    to: 16384
                    label: qsTr("Pixels")
                    onValueEdited: (value) => globalSettings.setValue("MinecraftWinHeight", value)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Close launcher after launch")
                description: qsTr("Exit the launcher as soon as the game starts")

                Md3Switch {
                    checked: page.s.CloseAfterLaunch
                    accessibleName: qsTr("Close launcher after launch")
                    onToggled: globalSettings.setValue("CloseAfterLaunch", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Quit launcher after game stops")
                description: qsTr("Exit the launcher when Minecraft closes")

                Md3Switch {
                    checked: page.s.QuitAfterGameStop
                    accessibleName: qsTr("Quit launcher after game stops")
                    onToggled: globalSettings.setValue("QuitAfterGameStop", checked)
                }
            }
        }

        // ---- Game time -----------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "schedule"
            title: qsTr("Game time")
            description: qsTr("Track and display how long you have been playing")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Show game time")
                description: qsTr("Display the time counter while the game is running")

                Md3Switch {
                    checked: page.s.ShowGameTime
                    accessibleName: qsTr("Show game time")
                    onToggled: globalSettings.setValue("ShowGameTime", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Record game time")
                description: qsTr("Keep per-instance playtime statistics")

                Md3Switch {
                    checked: page.s.RecordGameTime
                    accessibleName: qsTr("Record game time")
                    onToggled: globalSettings.setValue("RecordGameTime", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Show total game time")
                description: qsTr("Accumulate playtime across all instances")

                Md3Switch {
                    checked: page.s.ShowGlobalGameTime
                    accessibleName: qsTr("Show total game time")
                    onToggled: globalSettings.setValue("ShowGlobalGameTime", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Show time without days")
                description: qsTr("Display playtime in hours and minutes only")

                Md3Switch {
                    checked: page.s.ShowGameTimeWithoutDays
                    accessibleName: qsTr("Show time without days")
                    onToggled: globalSettings.setValue("ShowGameTimeWithoutDays", checked)
                }
            }
        }

        // ---- Console -------------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "terminal"
            title: qsTr("Game console")
            description: qsTr("When the Minecraft log window should appear")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Show console")
                description: qsTr("Show the game log while the game is running")

                Md3Switch {
                    checked: page.s.ShowConsole
                    accessibleName: qsTr("Show console")
                    onToggled: globalSettings.setValue("ShowConsole", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Close console automatically")
                description: qsTr("Hide the game console once the game has started")

                Md3Switch {
                    checked: page.s.AutoCloseConsole
                    accessibleName: qsTr("Close console automatically")
                    onToggled: globalSettings.setValue("AutoCloseConsole", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Show console on error")
                description: qsTr("Open the game console if the game exits with an error")

                Md3Switch {
                    checked: page.s.ShowConsoleOnError
                    accessibleName: qsTr("Show console on error")
                    onToggled: globalSettings.setValue("ShowConsoleOnError", checked)
                }
            }
        }

        // ---- Ely.by patch --------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "shield"
            title: qsTr("Ely.by patch")
            description: qsTr("Apply the authlib patch used for Ely.by skins and offline play")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Apply patch")
                description: qsTr("Controls when the patch library is injected")

                Md3ComboBox {
                    width: 300
                    label: qsTr("When to apply")
                    model: page.elyModes
                    textRole: "label"
                    valueRole: "value"
                    syncIndexOnActivate: false
                    currentIndex: page.indexOfValue(page.elyModes, page.s.ElyPatchPreference)
                    onActivated: (index) => globalSettings.setValue("ElyPatchPreference", page.elyModes[index].value)
                }
            }
        }

        // ---- Commands ------------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "code"
            title: qsTr("Commands and environment")
            description: qsTr("Run custom commands around each game launch")

            Md3TextField {
                Layout.fillWidth: true
                label: qsTr("Pre-launch command")
                helperText: qsTr("Runs before the game starts")
                text: page.s.PreLaunchCommand
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("PreLaunchCommand", text)
            }

            Md3TextField {
                Layout.fillWidth: true
                label: qsTr("Wrapper command")
                helperText: qsTr("Wraps the Java process, for example gamemoderun")
                text: page.s.WrapperCommand
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("WrapperCommand", text)
            }

            Md3TextField {
                Layout.fillWidth: true
                label: qsTr("Post-exit command")
                helperText: qsTr("Runs after the game exits")
                text: page.s.PostExitCommand
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("PostExitCommand", text)
            }

            Md3TextField {
                Layout.fillWidth: true
                label: qsTr("Preload command")
                helperText: qsTr("Runs before instance components are checked")
                text: page.s.PreLoadCommand
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("PreLoadCommand", text)
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Md3.outlineVariant
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("Environment variables")
                color: Md3.onSurface
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodyLarge
                font.weight: Font.Medium
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("Extra variables passed to the game process")
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
                wrapMode: Text.Wrap
            }

            MapEntriesEditor {
                Layout.fillWidth: true
                mapKey: "Env"
                keyLabel: qsTr("Variable")
                valueLabel: qsTr("Value")
            }
        }

        // ---- Native libraries ----------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "memory"
            title: qsTr("Native libraries")
            description: qsTr("Override GLFW, OpenAL or SDL libraries used by the game")

            Text {
                Layout.fillWidth: true
                text: qsTr("GLFW")
                color: Md3.onSurface
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodyLarge
                font.weight: Font.Medium
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Use system GLFW")
                description: qsTr("Use your system installation instead of the bundled library")

                Md3Switch {
                    checked: page.s.UseNativeGLFW
                    accessibleName: qsTr("Use system GLFW")
                    onToggled: globalSettings.setValue("UseNativeGLFW", checked)
                }
            }

            Md3TextField {
                id: glfwField
                Layout.fillWidth: true
                enabled: page.s.UseNativeGLFW
                label: qsTr("Custom GLFW library")
                text: page.s.CustomGLFWPath
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("CustomGLFWPath", text)
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Md3Button {
                    text: qsTr("Browse…")
                    icon: "folder_open"
                    variant: "outlined"
                    enabled: page.s.UseNativeGLFW
                    onClicked: {
                        const path = globalSettings.selectFile(qsTr("Select GLFW library"), page.s.CustomGLFWPath);
                        if (path.length > 0) {
                            globalSettings.setValue("CustomGLFWPath", path);
                            glfwField.text = path;
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    visible: globalSettings.detectedGlfwPath.length > 0
                    text: qsTr("Detected: %1").arg(globalSettings.detectedGlfwPath)
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    elide: Text.ElideMiddle
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Md3.outlineVariant
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("OpenAL")
                color: Md3.onSurface
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodyLarge
                font.weight: Font.Medium
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Use system OpenAL")
                description: qsTr("Use your system OpenAL library instead of the bundled one")

                Md3Switch {
                    checked: page.s.UseNativeOpenAL
                    accessibleName: qsTr("Use system OpenAL")
                    onToggled: globalSettings.setValue("UseNativeOpenAL", checked)
                }
            }

            Md3TextField {
                id: openAlField
                Layout.fillWidth: true
                enabled: page.s.UseNativeOpenAL
                label: qsTr("Custom OpenAL library")
                text: page.s.CustomOpenALPath
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("CustomOpenALPath", text)
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Md3Button {
                    text: qsTr("Browse…")
                    icon: "folder_open"
                    variant: "outlined"
                    enabled: page.s.UseNativeOpenAL
                    onClicked: {
                        const path = globalSettings.selectFile(qsTr("Select OpenAL library"), page.s.CustomOpenALPath);
                        if (path.length > 0) {
                            globalSettings.setValue("CustomOpenALPath", path);
                            openAlField.text = path;
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    visible: globalSettings.detectedOpenALPath.length > 0
                    text: qsTr("Detected: %1").arg(globalSettings.detectedOpenALPath)
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    elide: Text.ElideMiddle
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Md3.outlineVariant
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("SDL")
                color: Md3.onSurface
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodyLarge
                font.weight: Font.Medium
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Use system SDL")
                description: qsTr("Use your system SDL library instead of the bundled one")

                Md3Switch {
                    checked: page.s.UseNativeSDL
                    accessibleName: qsTr("Use system SDL")
                    onToggled: globalSettings.setValue("UseNativeSDL", checked)
                }
            }

            Md3TextField {
                id: sdlField
                Layout.fillWidth: true
                enabled: page.s.UseNativeSDL
                label: qsTr("Custom SDL library")
                text: page.s.CustomSDLPath
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("CustomSDLPath", text)
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Md3Button {
                    text: qsTr("Browse…")
                    icon: "folder_open"
                    variant: "outlined"
                    enabled: page.s.UseNativeSDL
                    onClicked: {
                        const path = globalSettings.selectFile(qsTr("Select SDL library"), page.s.CustomSDLPath);
                        if (path.length > 0) {
                            globalSettings.setValue("CustomSDLPath", path);
                            sdlField.text = path;
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    visible: globalSettings.detectedSdlPath.length > 0
                    text: qsTr("Detected: %1").arg(globalSettings.detectedSdlPath)
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    elide: Text.ElideMiddle
                }
            }
        }

        // ---- Performance and graphics --------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "rocket_launch"
            title: qsTr("Performance and graphics")
            description: qsTr("Optional Linux gaming and rendering integrations")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Enable Feral GameMode")
                description: qsTr("Let GameMode optimise CPU and GPU settings while playing")

                Md3Switch {
                    checked: page.s.EnableFeralGamemode
                    accessibleName: qsTr("Enable Feral GameMode")
                    onToggled: globalSettings.setValue("EnableFeralGamemode", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Enable MangoHud")
                description: qsTr("Show the MangoHud performance overlay in game")

                Md3Switch {
                    checked: page.s.EnableMangoHud
                    accessibleName: qsTr("Enable MangoHud")
                    onToggled: globalSettings.setValue("EnableMangoHud", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Use discrete GPU")
                description: qsTr("Request the dedicated graphics card on hybrid systems")

                Md3Switch {
                    checked: page.s.UseDiscreteGpu
                    accessibleName: qsTr("Use discrete GPU")
                    onToggled: globalSettings.setValue("UseDiscreteGpu", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Use Zink")
                description: qsTr("Use the Zink OpenGL implementation over Vulkan")

                Md3Switch {
                    checked: page.s.UseZink
                    accessibleName: qsTr("Use Zink")
                    onToggled: globalSettings.setValue("UseZink", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Online fixes")
                description: qsTr("Apply compatibility fixes for online play")

                Md3Switch {
                    checked: page.s.OnlineFixes
                    accessibleName: qsTr("Online fixes")
                    onToggled: globalSettings.setValue("OnlineFixes", checked)
                }
            }
        }

        Item {
            Layout.fillWidth: true
            implicitHeight: 8
        }
    }
}
