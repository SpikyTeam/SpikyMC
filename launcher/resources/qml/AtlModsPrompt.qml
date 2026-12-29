import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"

Rectangle {
    color: Md3.surface

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14
        Text {
            text: qsTr("Optional mods")
            color: Md3.onSurface
            font.family: Md3.fontFamily
            font.pixelSize: Md3.headlineSmall
            font.weight: Font.DemiBold
        }
        RowLayout {
            Layout.fillWidth: true
            enabled: !atlMods.loading
            Md3TextField {
                id: code
                containerColor: Md3.surface
                Layout.fillWidth: true
                label: qsTr("ATLauncher share code")
                showClearButton: true
                onAccepted: atlMods.useShareCode(text)
            }
            Md3Button {
                text: qsTr("Apply code")
                variant: "tonal"
                enabled: code.text.trim().length > 0
                onClicked: atlMods.useShareCode(code.text)
            }
        }
        Md3Progress {
            Layout.fillWidth: true
            visible: atlMods.loading
            value: -1
        }
        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: atlMods.error
            textFormat: Text.PlainText
            color: Md3.error
            font.family: Md3.fontFamily
            font.pixelSize: Md3.bodySmall
            wrapMode: Text.Wrap
        }
        RowLayout {
            Layout.fillWidth: true
            enabled: !atlMods.loading
            Md3Button {
                icon: "star"
                text: qsTr("Select recommended")
                variant: "outlined"
                onClicked: atlMods.selectRecommended()
            }
            Md3Button {
                text: qsTr("Clear all")
                variant: "text"
                onClicked: atlMods.clearAll()
            }
        }
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ListView {
                id: mods
                anchors.fill: parent
                clip: true
                enabled: !atlMods.loading
                model: atlMods
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                delegate: Item {
                    id: row
                    required property int index
                    required property string modName
                    required property string description
                    required property bool chosen
                    required property bool recommended
                    required property bool hiddenMod
                    required property string accent
                    width: mods.width - 12
                    height: hiddenMod ? 0 : content.implicitHeight + 32
                    visible: !hiddenMod
                    Rectangle {
                        anchors.fill: parent
                        anchors.bottomMargin: 8
                        color: row.chosen ? Md3.secondaryContainer : Md3.surfaceContainerLow
                        radius: Md3.shapeMedium
                        RowLayout {
                            id: content
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 12
                            Rectangle {
                                visible: row.accent.length > 0
                                color: row.accent || "transparent"
                                implicitWidth: 4
                                radius: 2
                                Layout.fillHeight: true
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                Text {
                                    Layout.fillWidth: true
                                    text: row.modName
                                    textFormat: Text.PlainText
                                    wrapMode: Text.Wrap
                                    color: row.chosen ? Md3.onSecondaryContainer : Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.titleSmall
                                    font.weight: Font.DemiBold
                                }
                                Text {
                                    Layout.fillWidth: true
                                    visible: text.length > 0
                                    text: row.description
                                    textFormat: Text.PlainText
                                    color: Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodySmall
                                    wrapMode: Text.Wrap
                                }
                            }
                            Md3Icon {
                                visible: row.recommended
                                name: "star"
                                size: 20
                                color: Md3.primary
                            }
                            Md3Switch {
                                checked: row.chosen
                                enabled: !atlMods.loading
                                accessibleName: row.recommended ? qsTr("%1 (recommended)").arg(row.modName) : row.modName
                                onToggled: atlMods.toggle(row.index)
                            }
                        }
                    }
                }
            }

            ColumnLayout {
                anchors.centerIn: parent
                width: parent.width - 32
                visible: mods.count === 0 && !atlMods.loading
                spacing: 8

                Md3Icon {
                    Layout.alignment: Qt.AlignHCenter
                    name: "extension_off"
                    size: 36
                    color: Md3.onSurfaceVariant
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("No optional mods are available for this pack version.")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyMedium
                    wrapMode: Text.Wrap
                }
            }
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            Md3Button {
                text: qsTr("Cancel")
                variant: "text"
                onClicked: atlMods.cancel()
            }
            Md3Button {
                icon: "download"
                text: qsTr("Install")
                enabled: !atlMods.loading
                onClicked: atlMods.install()
            }
        }
    }
}
