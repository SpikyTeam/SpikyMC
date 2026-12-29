import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Live game console with filtering, follow mode and copy/clear actions.
*/
Item {
    id: page

    readonly property bool live: instanceWindow.log.live

    function levelColor(level) {
        if (level >= 9)
            return Md3.error;
        if (level === 8)
            return Md3.tertiary;
        if (level <= 5)
            return Md3.onSurfaceVariant;
        return Md3.onSurface;
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 16
            spacing: 8

            Md3TextField {
                id: searchField
                Layout.preferredWidth: 300
                Layout.minimumWidth: 160
                label: qsTr("Filter log")
                containerColor: Md3.surface
                leadingIcon: "search"
                showClearButton: true
                onEdited: instanceWindow.setLogFilter(text)
            }

            Md3Chip {
                id: followChip
                text: qsTr("Follow")
                icon: "arrow_forward"
                selected: follow
                property bool follow: true
                onClicked: {
                    follow = !follow;
                    if (follow)
                        Qt.callLater(logList.positionViewAtEnd);
                }
            }

            Md3Chip {
                id: wrapChip
                text: qsTr("Wrap")
                icon: "view_list"
                selected: wrap
                property bool wrap: true
                onClicked: wrap = !wrap
            }

            Item { Layout.fillWidth: true }

            Md3IconButton {
                icon: "content_copy"
                tooltip: qsTr("Copy log")
                accessibleName: tooltip
                variant: "outlined"
                onClicked: instanceWindow.copyLog()
            }

            Md3IconButton {
                icon: "cloud"
                tooltip: qsTr("Share log")
                accessibleName: tooltip
                variant: "outlined"
                onClicked: instanceWindow.uploadLog()
            }

            Md3IconButton {
                icon: "delete"
                tooltip: qsTr("Clear view")
                accessibleName: tooltip
                variant: "outlined"
                onClicked: instanceWindow.clearLog()
            }

            Md3IconButton {
                icon: "folder_open"
                tooltip: qsTr("Open logs folder")
                accessibleName: tooltip
                variant: "outlined"
                onClicked: instanceWindow.openLogsFolder()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 20
            Layout.bottomMargin: 8
            spacing: 8

            Rectangle {
                width: 8
                height: 8
                radius: 4
                color: page.live ? Md3.success : Md3.outline
            }

            Text {
                text: instanceWindow.log.sourceLabel
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.labelMedium
                font.weight: Font.Medium
            }

            Text {
                text: qsTr("%1 lines").arg(logList.count)
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.labelSmall
            }

            Item { Layout.fillWidth: true }

            Md3IconButton {
                visible: !page.live
                icon: "refresh"
                tooltip: qsTr("Reload log")
                accessibleName: tooltip
                implicitWidth: 36
                implicitHeight: 36
                onClicked: instanceWindow.log.reload()
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ListView {
                id: logList
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 8
                clip: true
                model: instanceWindow.logView
                boundsBehavior: Flickable.StopAtBounds
                cacheBuffer: 1200
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                onCountChanged: {
                    if (followChip.follow)
                        Qt.callLater(positionViewAtEnd);
                }

                delegate: Item {
                    id: line
                    required property string text
                    required property int level
                    width: logList.width
                    height: lineText.implicitHeight + 6

                    Rectangle {
                        visible: line.level >= 9
                        width: 3
                        height: parent.height - 2
                        y: 1
                        radius: 2
                        color: Md3.error
                    }

                    Text {
                        id: lineText
                        anchors.left: parent.left
                        anchors.leftMargin: line.level >= 9 ? 10 : 4
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        text: line.text
                        color: page.levelColor(line.level)
                        font.family: launcher.consoleFont
                        font.pointSize: launcher.consoleFontSize
                        lineHeight: 1.15
                        wrapMode: wrapChip.wrap ? Text.WrapAnywhere : Text.NoWrap
                        textFormat: Text.PlainText
                    }
                }
            }

            EmptyState {
                anchors.centerIn: parent
                width: Math.min(parent.width - 48, 420)
                visible: logList.count === 0
                icon: "terminal"
                title: searchField.text.length > 0 ? qsTr("No matching lines") : qsTr("Nothing in the console yet")
                description: searchField.text.length > 0
                             ? qsTr("Try a different filter, or clear it to see the whole log.")
                             : qsTr("Start the game and its log will appear here in real time.")
                compact: true
            }
        }
    }
}
