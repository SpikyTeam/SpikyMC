import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Flickable {
    id: page

    readonly property var s: instanceSettings.settings

    contentWidth: width
    contentHeight: content.implicitHeight + 32
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

    ColumnLayout {
        id: content
        x: Math.max(16, (page.width - 880) / 2)
        y: 16
        width: Math.min(880, page.width - 32)
        spacing: 16

        SettingsCard {
            Layout.fillWidth: true
            icon: "code"
            title: qsTr("Custom commands")
            description: qsTr("Run commands around the game process")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Override global settings")
                description: qsTr("Use custom commands for this instance")

                Md3Switch {
                    checked: page.s.OverrideCommands
                    accessibleName: qsTr("Override global command settings")
                    onToggled: instanceSettings.setValue("OverrideCommands", checked)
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
                enabled: page.s.OverrideCommands
                opacity: enabled ? 1.0 : 0.5

                Md3TextField {
                    Layout.fillWidth: true
                    label: qsTr("Pre-launch command")
                    containerColor: Md3.surfaceContainerLow
                    helperText: qsTr("Runs before the game starts")
                    text: page.s.PreLaunchCommand
                    showClearButton: true
                    onEdited: instanceSettings.setValue("PreLaunchCommand", text)
                }

                Md3TextField {
                    Layout.fillWidth: true
                    label: qsTr("Pre-load command")
                    containerColor: Md3.surfaceContainerLow
                    helperText: qsTr("Runs while the instance is being prepared")
                    text: page.s.PreLoadCommand
                    showClearButton: true
                    onEdited: instanceSettings.setValue("PreLoadCommand", text)
                }

                Md3TextField {
                    Layout.fillWidth: true
                    label: qsTr("Wrapper command")
                    containerColor: Md3.surfaceContainerLow
                    helperText: qsTr("Wraps the Java executable, for example gamemoderun")
                    text: page.s.WrapperCommand
                    showClearButton: true
                    onEdited: instanceSettings.setValue("WrapperCommand", text)
                }

                Md3TextField {
                    Layout.fillWidth: true
                    label: qsTr("Post-exit command")
                    containerColor: Md3.surfaceContainerLow
                    helperText: qsTr("Runs after the game has stopped")
                    text: page.s.PostExitCommand
                    showClearButton: true
                    onEdited: instanceSettings.setValue("PostExitCommand", text)
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Commands use the same syntax as your shell. Variables like $INST_NAME are expanded before running.")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    wrapMode: Text.Wrap
                }
            }
        }

        Item { Layout.preferredHeight: 8 }
    }
}
