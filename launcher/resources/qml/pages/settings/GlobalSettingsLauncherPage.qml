import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../components"

Flickable {
    id: page

    readonly property var s: globalSettings.settings
    readonly property var sortModes: [
        { value: "Name", label: qsTr("Instance name") },
        { value: "LastLaunch", label: qsTr("Last launched") },
        { value: "Playtime", label: qsTr("Playtime") }
    ]
    readonly property var renamingModes: [
        { value: "AskEverytime", label: qsTr("Ask every time") },
        { value: "PhysicalDir", label: qsTr("Rename the instance folder") },
        { value: "MetadataOnly", label: qsTr("Update the name only") }
    ]
    readonly property var updateChannels: [
        { value: 0, label: qsTr("Only the current version") },
        { value: 1, label: qsTr("Stable releases") },
        { value: 2, label: qsTr("Stable releases and betas") }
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

        // ---- Launcher updates --------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            visible: globalSettings.updaterAvailable
            icon: "update"
            title: qsTr("Launcher updates")
            description: qsTr("How SpikyMC looks for new launcher versions")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Check for updates automatically")
                description: qsTr("Look for new launcher releases in the background")

                Md3Switch {
                    checked: page.s.AutoUpdateCheck
                    accessibleName: qsTr("Check for updates automatically")
                    onToggled: globalSettings.setValue("AutoUpdateCheck", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Check interval")
                description: qsTr("Hours between automatic update checks")

                Md3NumberField {
                    width: 150
                    value: page.s.UpdateIntervalHours
                    from: 1
                    to: 168
                    label: qsTr("Hours")
                    onValueEdited: (value) => globalSettings.setValue("UpdateIntervalHours", value)
                }
            }
        }

        // ---- Behaviour ----------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "view_list"
            title: qsTr("Launcher behaviour")
            description: qsTr("Defaults for the instance list and the launcher window")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Use menu bar instead of tool bar")
                description: qsTr("Prefer the classic menu bar in desktop windows")

                Md3Switch {
                    checked: page.s.MenuBarInsteadOfToolBar
                    accessibleName: qsTr("Use menu bar instead of tool bar")
                    onToggled: globalSettings.setValue("MenuBarInsteadOfToolBar", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Sort instances by")
                description: qsTr("Order of instances in the library")

                Md3ComboBox {
                    width: 230
                    model: page.sortModes
                    textRole: "label"
                    valueRole: "value"
                    syncIndexOnActivate: false
                    currentIndex: page.indexOfValue(page.sortModes, page.s.InstSortMode)
                    onActivated: (index) => globalSettings.setValue("InstSortMode", page.sortModes[index].value)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Renaming instances")
                description: qsTr("What happens to the folder when an instance is renamed")

                Md3ComboBox {
                    width: 250
                    model: page.renamingModes
                    textRole: "label"
                    valueRole: "value"
                    syncIndexOnActivate: false
                    currentIndex: page.indexOfValue(page.renamingModes, page.s.InstRenamingMode)
                    onActivated: (index) => globalSettings.setValue("InstRenamingMode", page.renamingModes[index].value)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Edit instance on double click")
                description: qsTr("Otherwise a double click launches the game")

                Md3Switch {
                    checked: page.s.EditInstanceOnDoubleClick
                    accessibleName: qsTr("Edit instance on double click")
                    onToggled: globalSettings.setValue("EditInstanceOnDoubleClick", checked)
                }
            }
        }

        // ---- Concurrency & network ---------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "cloud"
            title: qsTr("Tasks and network")
            description: qsTr("Concurrency limits and request timeouts")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Concurrent tasks")
                description: qsTr("Maximum number of background tasks running at once")

                Md3NumberField {
                    width: 150
                    value: page.s.NumberOfConcurrentTasks
                    from: 1
                    to: 64
                    label: qsTr("Tasks")
                    onValueEdited: (value) => globalSettings.setValue("NumberOfConcurrentTasks", value)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Concurrent downloads")
                description: qsTr("Maximum number of files downloaded at once")

                Md3NumberField {
                    width: 150
                    value: page.s.NumberOfConcurrentDownloads
                    from: 1
                    to: 64
                    label: qsTr("Downloads")
                    onValueEdited: (value) => globalSettings.setValue("NumberOfConcurrentDownloads", value)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Retry limit")
                description: qsTr("How many times a failed download is retried")

                Md3NumberField {
                    width: 150
                    value: page.s.NumberOfManualRetries
                    from: 0
                    to: 10
                    label: qsTr("Retries")
                    onValueEdited: (value) => globalSettings.setValue("NumberOfManualRetries", value)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Request timeout")
                description: qsTr("Seconds to wait until a request is terminated")

                Md3NumberField {
                    width: 150
                    value: page.s.RequestTimeout
                    from: 5
                    to: 600
                    label: qsTr("Seconds")
                    onValueEdited: (value) => globalSettings.setValue("RequestTimeout", value)
                }
            }
        }

        // ---- Launcher console ---------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "terminal"
            title: qsTr("Launcher console")
            description: qsTr("Log limits for the launcher's own console")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Maximum log lines")
                description: qsTr("Old lines are discarded once this limit is reached")

                Md3NumberField {
                    width: 170
                    value: page.s.ConsoleMaxLines
                    from: 1000
                    to: 10000000
                    label: qsTr("Lines")
                    onValueEdited: (value) => globalSettings.setValue("ConsoleMaxLines", value)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Stop logging when the log overflows")
                description: qsTr("Prevent a runaway log from filling your disk")

                Md3Switch {
                    checked: page.s.ConsoleOverflowStop
                    accessibleName: qsTr("Stop logging when the log overflows")
                    onToggled: globalSettings.setValue("ConsoleOverflowStop", checked)
                }
            }
        }

        // ---- Folders ------------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "folder_open"
            title: qsTr("Folders")
            description: qsTr("Where the launcher keeps instances, mods and assets")

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Instance folder")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyLarge
                    font.weight: Font.Medium
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Primary folder that contains your instances")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    wrapMode: Text.Wrap
                }

                Md3TextField {
                    id: instanceDirField
                    Layout.fillWidth: true
                    label: qsTr("Instance folder")
                    text: page.s.InstanceDir
                    containerColor: Md3.surfaceContainerLow
                    showClearButton: true
                    onEdited: globalSettings.setValue("InstanceDir", text)
                }

                Md3Button {
                    text: qsTr("Browse…")
                    icon: "folder_open"
                    variant: "outlined"
                    onClicked: {
                        const path = globalSettings.browseDirectory("InstanceDir", qsTr("Instance Folder"));
                        if (path.length > 0)
                            instanceDirField.text = path;
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Md3.outlineVariant
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Additional instance folders")
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodyLarge
                            font.weight: Font.Medium
                        }

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Other folders scanned for instances")
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            wrapMode: Text.Wrap
                        }
                    }

                    Md3Button {
                        text: qsTr("Add folder")
                        icon: "add"
                        variant: "outlined"
                        onClicked: globalSettings.addAdditionalInstanceDir()
                    }
                }

                Repeater {
                    model: page.s.AdditionalInstanceDirs

                    delegate: RowLayout {
                        required property string modelData
                        required property int index

                        Layout.fillWidth: true
                        spacing: 8

                        Md3TextField {
                            Layout.fillWidth: true
                            label: qsTr("Folder %1").arg(index + 1)
                            text: modelData
                            readOnly: true
                            containerColor: Md3.surfaceContainerLow
                        }

                        Md3IconButton {
                            icon: "folder_open"
                            tooltip: qsTr("Change folder")
                            accessibleName: qsTr("Change additional instance folder")
                            onClicked: globalSettings.browseAdditionalInstanceDir(index)
                        }

                        Md3IconButton {
                            icon: "delete"
                            tooltip: qsTr("Remove folder")
                            accessibleName: qsTr("Remove additional instance folder")
                            onClicked: globalSettings.removeAdditionalInstanceDir(index)
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Md3.outlineVariant
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Mods folder")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyLarge
                    font.weight: Font.Medium
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Central folder for shared mods")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    wrapMode: Text.Wrap
                }

                Md3TextField {
                    id: centralModsDirField
                    Layout.fillWidth: true
                    label: qsTr("Mods folder")
                    text: page.s.CentralModsDir
                    containerColor: Md3.surfaceContainerLow
                    showClearButton: true
                    onEdited: globalSettings.setValue("CentralModsDir", text)
                }

                Md3Button {
                    text: qsTr("Browse…")
                    icon: "folder_open"
                    variant: "outlined"
                    onClicked: {
                        const path = globalSettings.browseDirectory("CentralModsDir", qsTr("Mods Folder"));
                        if (path.length > 0)
                            centralModsDirField.text = path;
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Md3.outlineVariant
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Icons folder")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyLarge
                    font.weight: Font.Medium
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Custom instance icons")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    wrapMode: Text.Wrap
                }

                Md3TextField {
                    id: iconsDirField
                    Layout.fillWidth: true
                    label: qsTr("Icons folder")
                    text: page.s.IconsDir
                    containerColor: Md3.surfaceContainerLow
                    showClearButton: true
                    onEdited: globalSettings.setValue("IconsDir", text)
                }

                Md3Button {
                    text: qsTr("Browse…")
                    icon: "folder_open"
                    variant: "outlined"
                    onClicked: {
                        const path = globalSettings.browseDirectory("IconsDir", qsTr("Icons Folder"));
                        if (path.length > 0)
                            iconsDirField.text = path;
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Md3.outlineVariant
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Downloads folder")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyLarge
                    font.weight: Font.Medium
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Folder watched for downloaded mods and modpacks")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    wrapMode: Text.Wrap
                }

                Md3TextField {
                    id: downloadsDirField
                    Layout.fillWidth: true
                    label: qsTr("Downloads folder")
                    text: page.s.DownloadsDir
                    containerColor: Md3.surfaceContainerLow
                    showClearButton: true
                    onEdited: globalSettings.setValue("DownloadsDir", text)
                }

                Md3Button {
                    text: qsTr("Browse…")
                    icon: "folder_open"
                    variant: "outlined"
                    onClicked: {
                        const path = globalSettings.browseDirectory("DownloadsDir", qsTr("Downloads Folder"));
                        if (path.length > 0)
                            downloadsDirField.text = path;
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Watch downloads recursively")
                    description: qsTr("Also look inside subfolders of the downloads folder")

                    Md3Switch {
                        checked: page.s.DownloadsDirWatchRecursive
                        accessibleName: qsTr("Watch downloads recursively")
                        onToggled: globalSettings.setValue("DownloadsDirWatchRecursive", checked)
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Move mods from downloads")
                    description: qsTr("Move detected mods into the mods folder automatically")

                    Md3Switch {
                        checked: page.s.MoveModsFromDownloadsDir
                        accessibleName: qsTr("Move mods from downloads")
                        onToggled: globalSettings.setValue("MoveModsFromDownloadsDir", checked)
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Md3.outlineVariant
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Skins folder")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyLarge
                    font.weight: Font.Medium
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Local skin files for your accounts")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    wrapMode: Text.Wrap
                }

                Md3TextField {
                    id: skinsDirField
                    Layout.fillWidth: true
                    label: qsTr("Skins folder")
                    text: page.s.SkinsDir
                    containerColor: Md3.surfaceContainerLow
                    showClearButton: true
                    onEdited: globalSettings.setValue("SkinsDir", text)
                }

                Md3Button {
                    text: qsTr("Browse…")
                    icon: "folder_open"
                    variant: "outlined"
                    onClicked: {
                        const path = globalSettings.browseDirectory("SkinsDir", qsTr("Skins Folder"));
                        if (path.length > 0)
                            skinsDirField.text = path;
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Md3.outlineVariant
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Java folder")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyLarge
                    font.weight: Font.Medium
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Managed Java runtimes downloaded by the launcher")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    wrapMode: Text.Wrap
                }

                Md3TextField {
                    id: javaDirField
                    Layout.fillWidth: true
                    label: qsTr("Java folder")
                    text: page.s.JavaDir
                    containerColor: Md3.surfaceContainerLow
                    showClearButton: true
                    onEdited: globalSettings.setValue("JavaDir", text)
                }

                Md3Button {
                    text: qsTr("Browse…")
                    icon: "folder_open"
                    variant: "outlined"
                    onClicked: {
                        const path = globalSettings.browseDirectory("JavaDir", qsTr("Java Folder"));
                        if (path.length > 0)
                            javaDirField.text = path;
                    }
                }
            }
        }

        // ---- Mods ---------------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "inventory_2"
            title: qsTr("Mods")
            description: qsTr("Metadata, dependencies and update channels")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Enable mod metadata")
                description: qsTr("Read names, versions and icons from mod files")

                Md3Switch {
                    checked: !page.s.ModMetadataDisabled
                    accessibleName: qsTr("Enable mod metadata")
                    onToggled: globalSettings.setValue("ModMetadataDisabled", !checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Enable mod dependency checks")
                description: qsTr("Warn about missing or conflicting dependencies")

                Md3Switch {
                    checked: !page.s.ModDependenciesDisabled
                    accessibleName: qsTr("Enable mod dependency checks")
                    onToggled: globalSettings.setValue("ModDependenciesDisabled", !checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Show incompatible mod warnings")
                description: qsTr("List mods that are known to conflict with each other")

                Md3Switch {
                    checked: page.s.ShowModIncompat
                    accessibleName: qsTr("Show incompatible mod warnings")
                    onToggled: globalSettings.setValue("ShowModIncompat", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Prompt before modpack updates")
                description: qsTr("Ask before updating mods when a modpack changes")

                Md3Switch {
                    checked: !page.s.SkipModpackUpdatePrompt
                    accessibleName: qsTr("Prompt before modpack updates")
                    onToggled: globalSettings.setValue("SkipModpackUpdatePrompt", !checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Download game files during instance creation")
                description: qsTr("Fetch Minecraft libraries and assets while creating an instance")

                Md3Switch {
                    checked: page.s.DownloadGameFilesDuringInstanceCreation
                    accessibleName: qsTr("Download game files during instance creation")
                    onToggled: globalSettings.setValue("DownloadGameFilesDuringInstanceCreation", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Mod update channel")
                description: qsTr("Release types offered when updating mods")

                Md3ComboBox {
                    width: 260
                    model: page.updateChannels
                    textRole: "label"
                    valueRole: "value"
                    syncIndexOnActivate: false
                    currentIndex: page.indexOfValue(page.updateChannels, page.s.ModUpdateReleaseTypesMode)
                    onActivated: (index) => globalSettings.setValue("ModUpdateReleaseTypesMode", page.updateChannels[index].value)
                }
            }
        }

        Item {
            Layout.fillWidth: true
            implicitHeight: 8
        }
    }
}
