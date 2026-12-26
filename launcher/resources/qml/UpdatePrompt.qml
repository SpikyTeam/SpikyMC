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
        spacing: 16

        RowLayout {
            spacing: 16
            Md3Icon { name: "update"; size: 36; color: Md3.primary }
            ColumnLayout {
                Layout.fillWidth: true
                Text {
                    Layout.fillWidth: true
                    text: updatePrompt.headline
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.headlineSmall
                    color: Md3.onSurface
                    wrapMode: Text.Wrap
                }
                Text {
                    Layout.fillWidth: true
                    text: updatePrompt.summary
                    textFormat: Text.PlainText
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyMedium
                    color: Md3.onSurfaceVariant
                    wrapMode: Text.Wrap
                }
            }
        }

        Text {
            text: qsTr("Release notes")
            color: Md3.onSurface
            font.family: Md3.fontFamily
            font.pixelSize: Md3.titleSmall
            font.weight: Font.DemiBold
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Md3.shapeLarge
            color: Md3.surfaceContainerLow

            Flickable {
                anchors.fill: parent
                anchors.margins: 16
                clip: true
                contentWidth: width
                contentHeight: notes.implicitHeight
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                TextEdit {
                    id: notes
                    width: parent.width - 12
                    readOnly: true
                    selectByMouse: true
                    textFormat: TextEdit.MarkdownText
                    text: updatePrompt.notes || qsTr("No release notes were provided.")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyMedium
                    wrapMode: TextEdit.Wrap
                    onLinkActivated: link => {
                        if (/^https?:\/\//i.test(link))
                            Qt.openUrlExternally(link);
                    }
                }
            }
        }

        Flow {
            Layout.fillWidth: true
            Layout.preferredHeight: implicitHeight
            layoutDirection: Qt.RightToLeft
            spacing: 8
            Md3Button {
                text: qsTr("Install update")
                icon: "download"
                onClicked: updatePrompt.install()
            }
            Md3Button {
                text: qsTr("Remind me later")
                variant: "tonal"
                onClicked: updatePrompt.later()
            }
            Md3Button {
                text: qsTr("Skip this version")
                variant: "text"
                onClicked: updatePrompt.skip()
            }
        }
    }
}
