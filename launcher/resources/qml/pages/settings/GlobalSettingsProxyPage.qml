import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../components"

Flickable {
    id: page

    readonly property var s: globalSettings.settings
    readonly property bool editable: page.s.ProxyType === "SOCKS5" || page.s.ProxyType === "HTTP"
    property bool showPassword: false

    readonly property var proxyTypes: [
        { value: "Default", label: qsTr("Use system settings"), icon: "settings" },
        { value: "None", label: qsTr("None"), icon: "block" },
        { value: "SOCKS5", label: qsTr("SOCKS5"), icon: "lan" },
        { value: "HTTP", label: qsTr("HTTP"), icon: "public" }
    ]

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

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: noticeRow.implicitHeight + 24
            radius: Md3.shapeMedium
            color: Md3.secondaryContainer

            RowLayout {
                id: noticeRow
                anchors.fill: parent
                anchors.margins: 12
                spacing: 12

                Md3Icon {
                    name: "info"
                    size: 20
                    color: Md3.onSecondaryContainer
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("These settings only apply to the launcher. Minecraft does not use the launcher proxy settings.")
                    color: Md3.onSecondaryContainer
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyMedium
                    wrapMode: Text.Wrap
                }
            }
        }

        SettingsCard {
            Layout.fillWidth: true
            icon: "lan"
            title: qsTr("Proxy type")
            description: qsTr("Choose how the launcher connects to the network")

            Flow {
                Layout.fillWidth: true
                spacing: 8

                Repeater {
                    model: page.proxyTypes

                    delegate: Md3Chip {
                        required property var modelData

                        text: modelData.label
                        icon: modelData.icon
                        selected: page.s.ProxyType === modelData.value
                        onClicked: globalSettings.setValue("ProxyType", modelData.value)
                    }
                }
            }
        }

        SettingsCard {
            Layout.fillWidth: true
            icon: "public"
            title: qsTr("Address and port")
            description: qsTr("Server used for HTTP or SOCKS5 proxy connections")

            Md3TextField {
                Layout.fillWidth: true
                enabled: page.editable
                label: qsTr("Proxy host")
                placeholderText: qsTr("127.0.0.1")
                text: page.s.ProxyAddr
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("ProxyAddr", text)
            }

            SettingRow {
                Layout.fillWidth: true
                enabled: page.editable
                opacity: enabled ? 1 : 0.5
                title: qsTr("Proxy port")
                description: qsTr("TCP port of the proxy server")

                Md3NumberField {
                    width: 150
                    value: page.s.ProxyPort
                    from: 1
                    to: 65535
                    label: qsTr("Port")
                    onValueEdited: (value) => globalSettings.setValue("ProxyPort", value)
                }
            }
        }

        SettingsCard {
            Layout.fillWidth: true
            icon: "shield"
            title: qsTr("Authentication")
            description: qsTr("Optional username and password for the proxy server")

            Md3TextField {
                Layout.fillWidth: true
                enabled: page.editable
                label: qsTr("Username")
                text: page.s.ProxyUser
                containerColor: Md3.surfaceContainerLow
                showClearButton: true
                onEdited: globalSettings.setValue("ProxyUser", text)
            }

            Md3TextField {
                Layout.fillWidth: true
                enabled: page.editable
                label: qsTr("Password")
                text: page.s.ProxyPass
                echoMode: page.showPassword ? TextInput.Normal : TextInput.Password
                trailingIcon: page.showPassword ? "visibility_off" : "visibility"
                trailingTooltip: page.showPassword ? qsTr("Hide password") : qsTr("Show password")
                containerColor: Md3.surfaceContainerLow
                onTrailingClicked: page.showPassword = !page.showPassword
                onEdited: globalSettings.setValue("ProxyPass", text)
            }
        }

        Item {
            Layout.fillWidth: true
            implicitHeight: 8
        }
    }
}
