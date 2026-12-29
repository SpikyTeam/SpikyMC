import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Launcher log viewer with a live-ish tail, copy and refresh actions.
*/
Item {
    id: page
    objectName: "logsPage"

    readonly property bool dialogOpen: false
    property bool compact: width < 900
    property bool follow: true
    property bool _autoScroll: false
    property string logText: ""

    function isAtEnd() {
        return logFlick.contentHeight <= logFlick.height + 1
               || logFlick.contentY + logFlick.height >= logFlick.contentHeight - 4;
    }

    function scrollToEnd() {
        if (!page.follow)
            return;
        Qt.callLater(function() {
            if (!page.follow)
                return;
            page._autoScroll = true;
            logFlick.contentY = Math.max(0, logFlick.contentHeight - logFlick.height);
            page._autoScroll = false;
        });
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: page.compact ? 16 : 24
        spacing: 12

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 12

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Launcher log")
                        color: Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.headlineMedium
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Diagnostics from the launcher itself. Game logs are available per instance.")
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodyMedium
                        wrapMode: Text.Wrap
                    }
                }

                Md3IconButton {
                    icon: "refresh"
                    tooltip: qsTr("Reload log")
                    accessibleName: tooltip
                    onClicked: page.reload()
                }
            }

            Flow {
                Layout.fillWidth: true
                spacing: 8

                Md3Button {
                    text: qsTr("Copy")
                    icon: "content_copy"
                    variant: "tonal"
                    onClicked: launcher.copyLauncherLog()
                }

                Md3Button {
                    text: qsTr("Share log")
                    icon: "cloud"
                    variant: "tonal"
                    onClicked: launcher.uploadLauncherLog()
                }

                Md3Button {
                    text: qsTr("Open log window")
                    icon: "open_in_new"
                    onClicked: launcher.showLauncherLogWindow()
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Md3.shapeLarge
            color: Md3.surfaceContainerLowest
            border.width: 1
            border.color: Md3.outlineVariant
            clip: true

            Flickable {
                id: logFlick
                anchors.fill: parent
                anchors.margins: 12
                clip: true
                contentWidth: Math.max(width, logArea.contentWidth)
                contentHeight: Math.max(height, logArea.contentHeight)
                boundsBehavior: Flickable.StopAtBounds
                onContentYChanged: {
                    if (page._autoScroll)
                        return;
                    page.follow = page.isAtEnd();
                }
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }

                TextEdit {
                    id: logArea
                    width: Math.max(logFlick.width, logArea.contentWidth)
                    readOnly: true
                    activeFocusOnTab: true
                    selectByMouse: true
                    wrapMode: TextEdit.NoWrap
                    color: Md3.onSurface
                    selectionColor: Md3.primary
                    selectedTextColor: Md3.onPrimary
                    font.family: launcher.consoleFont
                    font.pointSize: launcher.consoleFontSize
                    text: page.logText
                }
            }

            Text {
                anchors.centerIn: parent
                visible: logArea.text.length === 0
                text: qsTr("No log output yet")
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodyMedium
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Md3Icon {
                name: "info"
                size: 16
                color: Md3.onSurfaceVariant
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("Logs can contain personal information such as paths and account names. Review before sharing.")
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
                wrapMode: Text.Wrap
            }

            Md3Button {
                text: qsTr("Report a problem")
                icon: "bug_report"
                variant: "text"
                onClicked: launcher.openUrl("https://github.com/SpikyMC/SpikyMC/issues")
            }
        }
    }

    Component.onCompleted: reload()
    onVisibleChanged: {
        if (visible)
            reload();
    }
    onLogTextChanged: {
        if (page.follow)
            scrollToEnd();
    }

    function reload() {
        page.logText = launcher.launcherLogTail(600);
        if (page.follow)
            scrollToEnd();
    }
}
