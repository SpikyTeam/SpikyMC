import SpikyMC 1.0
import QtQuick
import QtQuick.Layouts
import "../components"

/*!
    Right-hand detail panel for the selected instance.
*/
Item {
    id: root

    property var info: ({})

    readonly property string instanceId: info.id || ""
    readonly property bool running: info.running === true
    readonly property bool broken: info.broken === true
    readonly property bool canLaunch: info.canLaunch !== false
    readonly property bool launching: instanceId.length > 0 && launcher.launchBusy
                                     && launcher.launchInstanceId === instanceId

    signal menuRequested(Item source)

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            width: 96
            height: 96
            radius: Md3.shapeLarge
            color: Md3.surfaceContainerHighest
            clip: true

            Image {
                id: icon
                anchors.fill: parent
                source: root.instanceId.length > 0
                        ? "image://spikyicon/" + encodeURIComponent(root.instanceId)
                          + "?k=" + encodeURIComponent(root.info.iconKey || "")
                          + "&r=" + launcher.iconRevision
                        : ""
                sourceSize: Qt.size(192, 192)
                fillMode: Image.PreserveAspectFit
                smooth: true
                mipmap: true
                visible: status === Image.Ready
            }

            Md3Icon {
                visible: !icon.visible
                anchors.centerIn: parent
                name: "sports_esports"
                size: 44
                color: Md3.onSurfaceVariant
            }
        }

        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: root.info.name || ""
            color: Md3.onSurface
            font.family: Md3.fontFamily
            font.pixelSize: Md3.titleLarge
            font.weight: Font.DemiBold
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 6

            Rectangle {
                visible: (root.info.version || "").length > 0
                implicitWidth: detailVersion.implicitWidth + 14
                implicitHeight: 24
                radius: 7
                color: Md3.surfaceContainerHighest

                Text {
                    id: detailVersion
                    anchors.centerIn: parent
                    text: root.info.version || ""
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.labelMedium
                    font.weight: Font.Medium
                }
            }

            Rectangle {
                visible: (root.info.loader || "").length > 0
                implicitWidth: detailLoader.implicitWidth + 14
                implicitHeight: 24
                radius: 7
                color: Md3.tertiaryContainer

                Text {
                    id: detailLoader
                    anchors.centerIn: parent
                    text: root.info.loader || ""
                    color: Md3.onTertiaryContainer
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.labelMedium
                    font.weight: Font.Medium
                }
            }
        }

        Text {
            Layout.fillWidth: true
            Layout.topMargin: 4
            horizontalAlignment: Text.AlignHCenter
            visible: (root.info.group || "").length > 0
            text: root.info.group || ""
            color: Md3.onSurfaceVariant
            font.family: Md3.fontFamily
            font.pixelSize: Md3.bodySmall
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 4
            implicitHeight: 1
            color: Md3.outlineVariant
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 16
            rowSpacing: 8

            Md3Icon { name: "schedule"; size: 18; color: Md3.onSurfaceVariant }
            Text {
                Layout.fillWidth: true
                text: qsTr("Last played: %1").arg(launcher.formatLastPlayed(root.info.lastPlayed || 0))
                color: Md3.onSurface
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
                elide: Text.ElideRight
            }

            Md3Icon { name: "sports_esports"; size: 18; color: Md3.onSurfaceVariant }
            Text {
                Layout.fillWidth: true
                text: qsTr("Playtime: %1").arg(launcher.formatPlaytime(root.info.playtime || 0))
                color: Md3.onSurface
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
                elide: Text.ElideRight
            }

            Md3Icon {
                name: root.broken ? "warning" : (root.launching ? "rocket_launch" : "verified")
                size: 18
                color: root.broken ? Md3.error : (root.launching ? Md3.primary : Md3.success)
            }
            Text {
                Layout.fillWidth: true
                text: root.broken ? qsTr("This instance is broken")
                                  : (root.launching ? qsTr("Launching...")
                                                    : (root.running ? qsTr("Game is running") : qsTr("Ready to play")))
                color: root.broken ? Md3.error : Md3.onSurface
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
                elide: Text.ElideRight
            }
        }

        Text {
            Layout.fillWidth: true
            Layout.topMargin: 4
            visible: (root.info.description || "").length > 0
            text: root.info.description || ""
            color: Md3.onSurfaceVariant
            font.family: Md3.fontFamily
            font.pixelSize: Md3.bodySmall
            lineHeight: 1.3
            wrapMode: Text.Wrap
            maximumLineCount: 3
            elide: Text.ElideRight
        }

        Item { Layout.fillHeight: true }

        Md3Button {
            Layout.fillWidth: true
            enabled: !root.launching
            text: root.launching ? qsTr("Launching...")
                                 : (root.running ? qsTr("Stop") : (root.canLaunch ? qsTr("Play") : qsTr("Repair instance")))
            icon: root.launching ? "rocket_launch" : (root.running ? "stop" : (root.canLaunch ? "play_arrow" : "build"))
            variant: "filled"
            onClicked: {
                if (root.running)
                    launcher.stop(root.instanceId);
                else if (root.canLaunch)
                    launcher.launch(root.instanceId);
                else
                    launcher.editInstance(root.instanceId);
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Md3Button {
                Layout.fillWidth: true
                text: qsTr("Edit")
                icon: "edit"
                variant: "tonal"
                onClicked: launcher.editInstance(root.instanceId)
            }

            Md3IconButton {
                icon: "folder_open"
                tooltip: qsTr("Open folder")
                accessibleName: tooltip
                variant: "outlined"
                onClicked: launcher.openInstanceFolder(root.instanceId)
            }

            Md3IconButton {
                id: moreButton
                icon: "more_vert"
                tooltip: qsTr("More actions")
                accessibleName: tooltip
                variant: "outlined"
                onClicked: root.menuRequested(moreButton)
            }
        }
    }
}
