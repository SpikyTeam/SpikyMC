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

        // ---- Editors -------------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "edit"
            title: qsTr("Editors")
            description: qsTr("Tools used to edit component JSON files")

            Md3TextField {
                id: jsonEditorField
                Layout.fillWidth: true
                label: qsTr("Text editor")
                helperText: qsTr("Executable used to open component JSON files")
                text: page.s.JsonEditor
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("JsonEditor", text)
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Md3Button {
                    text: qsTr("Browse…")
                    icon: "folder_open"
                    variant: "outlined"
                    onClicked: {
                        const path = globalSettings.selectExecutable(qsTr("Select text editor"), page.s.JsonEditor);
                        if (path.length > 0) {
                            globalSettings.setValue("JsonEditor", path);
                            jsonEditorField.text = path;
                        }
                    }
                }

                Item { Layout.fillWidth: true }
            }
        }

        // ---- Profilers -----------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "bug_report"
            title: qsTr("Profilers")
            description: qsTr("Profilers are accessible from the Launch dropdown menu")

            Text {
                Layout.fillWidth: true
                text: qsTr("JProfiler")
                color: Md3.onSurface
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodyLarge
                font.weight: Font.Medium
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("Select the JProfiler installation folder")
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
                wrapMode: Text.Wrap
            }

            Md3TextField {
                id: jprofilerField
                Layout.fillWidth: true
                label: qsTr("JProfiler folder")
                text: page.s.JProfilerPath
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("JProfilerPath", text)
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Md3Button {
                    text: qsTr("Browse…")
                    icon: "folder_open"
                    variant: "outlined"
                    onClicked: {
                        const path = globalSettings.browseDirectory("JProfilerPath", qsTr("Select JProfiler folder"));
                        if (path.length > 0)
                            jprofilerField.text = path;
                    }
                }

                Md3Button {
                    text: qsTr("Check")
                    icon: "check"
                    variant: "outlined"
                    onClicked: globalSettings.checkProfiler("jprofiler")
                }

                Item { Layout.fillWidth: true }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Md3.outlineVariant
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("VisualVM")
                color: Md3.onSurface
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodyLarge
                font.weight: Font.Medium
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("Select the VisualVM executable (jvisualvm)")
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
                wrapMode: Text.Wrap
            }

            Md3TextField {
                id: visualVmField
                Layout.fillWidth: true
                label: qsTr("VisualVM executable")
                text: page.s.JVisualVMPath
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("JVisualVMPath", text)
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Md3Button {
                    text: qsTr("Browse…")
                    icon: "folder_open"
                    variant: "outlined"
                    onClicked: {
                        const path = globalSettings.browseFile("JVisualVMPath", qsTr("Select VisualVM executable"));
                        if (path.length > 0)
                            visualVmField.text = path;
                    }
                }

                Md3Button {
                    text: qsTr("Check")
                    icon: "check"
                    variant: "outlined"
                    onClicked: globalSettings.checkProfiler("jvisualvm")
                }

                Item { Layout.fillWidth: true }
            }
        }

        // ---- World tools ---------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "build"
            title: qsTr("World tools")
            description: qsTr("Custom tools launchable on worlds from the instance Worlds menu. Commands support the ${WORLD_PATH} placeholder.")

            MapEntriesEditor {
                Layout.fillWidth: true
                mapKey: "WorldTools"
                requireValue: true
                keyLabel: qsTr("Name")
                valueLabel: qsTr("Command")
            }
        }

        Item {
            Layout.fillWidth: true
            implicitHeight: 8
        }
    }
}
