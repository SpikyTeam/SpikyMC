import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Landing page of the instance window: status, launch controls, statistics,
    shortcuts and free-form notes.
*/
Item {
    id: page

    readonly property int columns: width < 980 ? 1 : 2

    Flickable {
        anchors.fill: parent
        contentWidth: width
        contentHeight: content.implicitHeight + 48
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        Flow {
            id: content
            x: 24
            y: 12
            width: parent.width - 48
            spacing: 16

            // ---- Status and launch -----------------------------------------
            SettingsCard {
                width: content.width
                icon: instanceWindow.running ? "sports_esports"
                      : (instanceWindow.broken ? "warning"
                         : (instanceWindow.launching ? "rocket_launch" : "verified"))
                title: instanceWindow.runStatus
                description: instanceWindow.running
                             ? qsTr("Minecraft is running. Closing the game returns you to this window.")
                             : (instanceWindow.broken
                                ? qsTr("This instance is incomplete. Open the settings to repair it.")
                                : qsTr("Everything is ready. Launch the game when you want to play."))

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Md3Progress {
                        Layout.fillWidth: true
                        visible: instanceWindow.launching
                        value: instanceWindow.launchProgress
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Md3Button {
                            text: (instanceWindow.running || instanceWindow.launching) ? qsTr("Stop") : qsTr("Play")
                            icon: (instanceWindow.running || instanceWindow.launching) ? "stop" : "play_arrow"
                            variant: "filled"
                            enabled: instanceWindow.running || instanceWindow.launching || instanceWindow.canLaunch
                            onClicked: {
                                if (instanceWindow.running || instanceWindow.launching)
                                    instanceWindow.stop();
                                else
                                    instanceWindow.launch();
                            }
                        }

                        Md3Button {
                            text: qsTr("Restart")
                            icon: "restart_alt"
                            variant: "tonal"
                            enabled: instanceWindow.running || instanceWindow.launching || instanceWindow.canLaunch
                            onClicked: instanceWindow.restart()
                        }

                        Item { Layout.fillWidth: true }

                        Md3Button {
                            text: qsTr("All settings")
                            icon: "tune"
                            variant: "text"
                            onClicked: instanceWindow.openAdvancedSettings()
                        }
                    }
                }
            }

            // ---- Statistics -------------------------------------------------
            SettingsCard {
                width: page.columns === 1 ? content.width : (content.width - content.spacing) / 2
                icon: "schedule"
                title: qsTr("Statistics")
                description: qsTr("How much time you have spent in this instance")

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Playtime")
                    Text {
                        text: instanceWindow.playtimeText
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodyMedium
                        font.weight: Font.Medium
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Last played")
                    Text {
                        text: instanceWindow.lastPlayedText
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodyMedium
                        font.weight: Font.Medium
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Version")
                    Text {
                        text: instanceWindow.minecraftVersion
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodyMedium
                        font.weight: Font.Medium
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Mod loader")
                    Text {
                        text: instanceWindow.loader
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodyMedium
                        font.weight: Font.Medium
                    }
                }
            }

            // ---- Quick actions ----------------------------------------------
            SettingsCard {
                width: page.columns === 1 ? content.width : (content.width - content.spacing) / 2
                icon: "folder_open"
                title: qsTr("Folders")
                description: qsTr("Jump straight to the files behind this instance")

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    rowSpacing: 8
                    columnSpacing: 8

                    Md3Button {
                        Layout.fillWidth: true
                        text: qsTr("Instance")
                        icon: "folder_open"
                        variant: "tonal"
                        onClicked: instanceWindow.openFolder()
                    }

                    Md3Button {
                        Layout.fillWidth: true
                        text: qsTr(".minecraft")
                        icon: "folder"
                        variant: "tonal"
                        onClicked: instanceWindow.openMinecraftFolder()
                    }

                    Md3Button {
                        Layout.fillWidth: true
                        text: qsTr("Logs")
                        icon: "description"
                        variant: "tonal"
                        onClicked: instanceWindow.openLogsFolder()
                    }

                    Md3Button {
                        Layout.fillWidth: true
                        text: qsTr("Screenshots")
                        icon: "photo_camera"
                        variant: "tonal"
                        onClicked: instanceWindow.openScreenshotsFolder()
                    }
                }

                Md3Button {
                    Layout.fillWidth: true
                    text: qsTr("Copy the latest log")
                    icon: "content_copy"
                    variant: "text"
                    onClicked: instanceWindow.copyLog()
                }
            }

            // ---- Notes -------------------------------------------------------
            SettingsCard {
                width: content.width
                icon: "notes"
                title: qsTr("Notes")
                description: qsTr("Private notes about this instance — mods to try, seeds, settings that worked")

                Md3TextArea {
                    id: notesArea
                    Layout.fillWidth: true
                    Layout.preferredHeight: 148
                    label: qsTr("Notes")
                    placeholderText: qsTr("Write anything you want to remember about this instance…")
                    containerColor: Md3.surfaceContainerLow
                    text: instanceWindow.notes
                    maximumLength: 100000

                    onEdited: {
                        saveState.text = qsTr("Saving…");
                        saveTimer.restart();
                    }
                }

                RowLayout {
                    Layout.fillWidth: true

                    Text {
                        id: saveState
                        text: qsTr("Saved automatically")
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.labelSmall
                    }

                    Item { Layout.fillWidth: true }

                    Text {
                        text: notesArea.text.length + " / 100000"
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.labelSmall
                    }
                }
            }
        }
    }

    Timer {
        id: saveTimer
        interval: 700
        onTriggered: {
            instanceWindow.saveNotes(notesArea.text);
            saveState.text = qsTr("Saved automatically");
        }
    }

    Component.onDestruction: {
        if (saveTimer.running) {
            saveTimer.stop();
            instanceWindow.saveNotes(notesArea.text);
        }
    }
}
