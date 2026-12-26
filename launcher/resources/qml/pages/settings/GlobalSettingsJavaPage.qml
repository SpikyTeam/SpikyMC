import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../components"

Flickable {
    id: page

    readonly property var s: globalSettings.settings

    function setMinimumMemory(value) {
        globalSettings.setValue("MinMemAlloc", value);
        if (value > globalSettings.settings.MaxMemAlloc)
            globalSettings.setValue("MaxMemAlloc", value);
    }

    function setMaximumMemory(value) {
        globalSettings.setValue("MaxMemAlloc", value);
        if (value < globalSettings.settings.MinMemAlloc)
            globalSettings.setValue("MinMemAlloc", value);
    }

    contentWidth: width
    contentHeight: content.implicitHeight + 32
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

    Component.onCompleted: {
        if (!globalSettings.javaDetecting && globalSettings.javaInstallations.length === 0)
            globalSettings.refreshJava();
    }

    ColumnLayout {
        id: content
        x: Math.max(16, (page.width - 860) / 2)
        y: 16
        width: Math.min(860, page.width - 32)
        spacing: 16

        // ---- Java installation ---------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "memory"
            title: qsTr("Java installation")
            description: qsTr("Choose the Java executable used to run Minecraft")

            Md3TextField {
                id: javaPathField
                Layout.fillWidth: true
                label: qsTr("Java executable")
                helperText: qsTr("Leave empty to let the launcher pick a suitable runtime automatically")
                text: page.s.JavaPath
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("JavaPath", text)
            }

            Flow {
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                spacing: 8

                Md3Button {
                    text: qsTr("Browse…")
                    icon: "folder_open"
                    variant: "outlined"
                    onClicked: {
                        const path = globalSettings.browseFile("JavaPath", qsTr("Select Java executable"));
                        if (path.length > 0)
                            javaPathField.text = path;
                    }
                }

                Md3Button {
                    text: qsTr("Refresh detected Java")
                    icon: "refresh"
                    variant: "outlined"
                    enabled: !globalSettings.javaDetecting
                    onClicked: globalSettings.refreshJava()
                }

                Md3Button {
                    visible: globalSettings.javaDownloaderEnabled
                    text: qsTr("Install Java…")
                    icon: "download"
                    variant: "outlined"
                    enabled: !globalSettings.javaDetecting
                    onClicked: globalSettings.installJava()
                }

            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Auto-detect Java version")
                description: qsTr("Pick a compatible Java installation when launching")

                Md3Switch {
                    checked: page.s.AutomaticJavaSwitch
                    accessibleName: qsTr("Auto-detect Java version")
                    onToggled: globalSettings.setValue("AutomaticJavaSwitch", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Auto-download Mojang Java")
                description: qsTr("Automatically download the Java build recommended by Mojang")

                Md3Switch {
                    checked: page.s.AutomaticJavaDownload
                    accessibleName: qsTr("Auto-download Mojang Java")
                    onToggled: globalSettings.setValue("AutomaticJavaDownload", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Skip Java compatibility checks")
                description: qsTr("Do not warn when an instance is incompatible with the selected Java version")

                Md3Switch {
                    checked: page.s.IgnoreJavaCompatibility
                    accessibleName: qsTr("Skip Java compatibility checks")
                    onToggled: globalSettings.setValue("IgnoreJavaCompatibility", checked)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Skip Java setup prompt on startup")
                description: qsTr("Do not ask for a Java version when none is found")

                Md3Switch {
                    checked: page.s.IgnoreJavaWizard
                    accessibleName: qsTr("Skip Java setup prompt on startup")
                    onToggled: globalSettings.setValue("IgnoreJavaWizard", checked)
                }
            }
        }

        // ---- Detected installations ----------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "view_list"
            title: qsTr("Detected Java installations")
            description: qsTr("Runtimes found on your system and the ones managed by the launcher")

            Md3Progress {
                Layout.fillWidth: true
                visible: globalSettings.javaDetecting
                value: -1
            }

            Text {
                Layout.fillWidth: true
                visible: !globalSettings.javaDetecting && globalSettings.javaInstallations.length === 0
                text: qsTr("No Java installations were detected. Press Refresh detected Java to scan again.")
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
                wrapMode: Text.Wrap
            }

            Repeater {
                model: globalSettings.javaInstallations

                delegate: Rectangle {
                    id: javaRow
                    required property var modelData

                    readonly property bool selected: page.s.JavaPath === modelData.path

                    Layout.fillWidth: true
                    implicitHeight: javaRowLayout.implicitHeight + 24
                    radius: Md3.shapeMedium
                    color: javaRow.selected ? Md3.secondaryContainer : Md3.surfaceContainerLow
                    border.width: 1
                    border.color: javaRow.selected ? Md3.primary : Md3.outlineVariant

                    RowLayout {
                        id: javaRowLayout
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 12

                        Md3Icon {
                            name: javaRow.selected ? "check_circle" : "memory"
                            size: 22
                            color: javaRow.selected ? Md3.onSecondaryContainer : Md3.onSurfaceVariant
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                Text {
                                    Layout.fillWidth: true
                                    text: javaRow.modelData.label
                                    color: javaRow.selected ? Md3.onSecondaryContainer : Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodyMedium
                                    font.weight: Font.Medium
                                    elide: Text.ElideRight
                                }

                                Rectangle {
                                    visible: javaRow.modelData.managed === true
                                    implicitWidth: managedText.implicitWidth + 14
                                    implicitHeight: 22
                                    radius: Md3.shapeExtraSmall
                                    color: javaRow.selected ? Md3.surfaceContainerLow : Md3.secondaryContainer

                                    Text {
                                        id: managedText
                                        anchors.centerIn: parent
                                        text: qsTr("Managed")
                                        color: javaRow.selected ? Md3.onSurfaceVariant : Md3.onSecondaryContainer
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.labelSmall
                                        font.weight: Font.Medium
                                    }
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: javaRow.modelData.path
                                color: javaRow.selected ? Md3.onSecondaryContainer : Md3.onSurfaceVariant
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.bodySmall
                                elide: Text.ElideMiddle
                            }
                        }

                        Md3Button {
                            text: javaRow.selected ? qsTr("In use") : qsTr("Use")
                            variant: javaRow.selected ? "tonal" : "outlined"
                            enabled: !javaRow.selected
                            onClicked: globalSettings.useJava(javaRow.modelData.path)
                        }

                        Md3IconButton {
                            visible: javaRow.modelData.managed === true
                            enabled: !globalSettings.javaDetecting
                            icon: "delete"
                            tooltip: qsTr("Remove managed Java installation")
                            accessibleName: qsTr("Remove managed Java installation")
                            onClicked: globalSettings.removeJava(javaRow.modelData.path)
                        }
                    }
                }
            }
        }

        // ---- Memory --------------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "memory"
            title: qsTr("Memory")
            description: qsTr("Memory allocated to Minecraft on every launch")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Minimum memory")
                description: qsTr("Initial heap size passed as -Xms (your system has limit %1 MiB)")
                            .arg(globalSettings.memoryLimit)

                Md3NumberField {
                    width: 160
                    value: page.s.MinMemAlloc
                    from: 256
                    to: globalSettings.memoryLimit
                    label: qsTr("MiB")
                    onValueEdited: (value) => page.setMinimumMemory(value)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Maximum memory")
                description: qsTr("Upper heap limit passed as -Xmx")

                Md3NumberField {
                    width: 160
                    value: page.s.MaxMemAlloc
                    from: 256
                    to: globalSettings.memoryLimit
                    label: qsTr("MiB")
                    onValueEdited: (value) => page.setMaximumMemory(value)
                }
            }

            Rectangle {
                Layout.fillWidth: true
                visible: page.s.MinMemAlloc > page.s.MaxMemAlloc
                implicitHeight: warningRow.implicitHeight + 20
                radius: Md3.shapeSmall
                color: Md3.errorContainer

                RowLayout {
                    id: warningRow
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 8

                    Md3Icon {
                        name: "warning"
                        size: 18
                        color: Md3.onErrorContainer
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Minimum memory is higher than maximum memory. The values will be swapped when saving.")
                        color: Md3.onErrorContainer
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodySmall
                        wrapMode: Text.Wrap
                    }
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("PermGen size")
                description: qsTr("Heap reserved for loaded Java classes on old Java versions")

                Md3NumberField {
                    width: 160
                    value: page.s.PermGen
                    from: 0
                    to: 4096
                    label: qsTr("MiB")
                    onValueEdited: (value) => globalSettings.setValue("PermGen", value)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Warn when there is not enough free memory")
                description: qsTr("Show a notice if the chosen memory exceeds available RAM")

                Md3Switch {
                    checked: page.s.LowMemWarning
                    accessibleName: qsTr("Warn when there is not enough free memory")
                    onToggled: globalSettings.setValue("LowMemWarning", checked)
                }
            }

            Md3TextField {
                Layout.fillWidth: true
                label: qsTr("Java arguments")
                helperText: qsTr("Extra command-line options passed to the JVM")
                text: page.s.JvmArgs
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("JvmArgs", text)
            }
        }

        Item {
            Layout.fillWidth: true
            implicitHeight: 8
        }
    }
}
