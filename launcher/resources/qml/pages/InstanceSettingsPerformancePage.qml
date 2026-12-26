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
            icon: "rocket_launch"
            title: qsTr("Performance")
            description: qsTr("Linux compositor, GPU and rendering helpers")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Override global settings")
                description: qsTr("Use custom performance options for this instance")

                Md3Switch {
                    checked: page.s.OverridePerformance
                    accessibleName: qsTr("Override global performance settings")
                    onToggled: instanceSettings.setValue("OverridePerformance", checked)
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
                enabled: page.s.OverridePerformance
                opacity: enabled ? 1.0 : 0.5

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Feral GameMode")
                    description: instanceSettings.gameModeSupported
                                 ? qsTr("Request CPU and GPU optimisations while playing")
                                 : qsTr("GameMode was not found on this system")

                    Md3Switch {
                        checked: page.s.EnableFeralGamemode
                        enabled: instanceSettings.gameModeSupported
                        accessibleName: qsTr("Feral GameMode")
                        onToggled: instanceSettings.setValue("EnableFeralGamemode", checked)
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("MangoHud overlay")
                    description: instanceSettings.mangoHudSupported
                                 ? qsTr("Show the MangoHud performance overlay in game")
                                 : qsTr("MangoHud was not found on this system")

                    Md3Switch {
                        checked: page.s.EnableMangoHud
                        enabled: instanceSettings.mangoHudSupported
                        accessibleName: qsTr("MangoHud overlay")
                        onToggled: instanceSettings.setValue("EnableMangoHud", checked)
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Use discrete GPU")
                    description: qsTr("Ask PRIME to render with the dedicated graphics card")

                    Md3Switch {
                        checked: page.s.UseDiscreteGpu
                        accessibleName: qsTr("Use discrete GPU")
                        onToggled: instanceSettings.setValue("UseDiscreteGpu", checked)
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Use Zink")
                    description: qsTr("Enable the Zink OpenGL-on-Vulkan driver")

                    Md3Switch {
                        checked: page.s.UseZink
                        accessibleName: qsTr("Use Zink")
                        onToggled: instanceSettings.setValue("UseZink", checked)
                    }
                }
            }
        }

        Item { Layout.preferredHeight: 8 }
    }
}
