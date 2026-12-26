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
            icon: "terminal"
            title: qsTr("Environment variables")
            description: qsTr("Extra variables exposed to the game process")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Override global settings")
                description: qsTr("Use a custom environment for this instance")

                Md3Switch {
                    checked: page.s.OverrideEnv
                    accessibleName: qsTr("Override global environment variables")
                    onToggled: instanceSettings.setValue("OverrideEnv", checked)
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
                enabled: page.s.OverrideEnv
                opacity: enabled ? 1.0 : 0.5

                Md3TextArea {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 220
                    label: qsTr("Variables")
                    placeholderText: "KEY=value\nMESA_GL_VERSION_OVERRIDE=4.5"
                    containerColor: Md3.surfaceContainerLow
                    monospace: true
                    text: page.s.EnvText
                    onEdited: instanceSettings.setValue("EnvText", text)
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("One KEY=value pair per line. Lines starting with # are ignored.")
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
