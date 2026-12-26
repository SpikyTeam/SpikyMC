import SpikyMC 1.0
import QtQuick
import QtQuick.Layouts

/*!
    Top-of-page banner that reflects the launcher's launch state.  It shows the
    progress of the currently launching instance and offers a cancel action, or
    a "game is running" state with a stop button.
*/
Item {
    id: root

    readonly property bool busy: launcher.launchBusy
    readonly property bool visibleState: launcher.launchProgress >= 0 || launcher.launchBusy
                                         || launcher.launchStatus.length > 0

    visible: visibleState
    implicitHeight: visible ? content.implicitHeight + 32 : 0
    Behavior on implicitHeight { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }

    signal launchRequested()

    Rectangle {
        anchors.fill: parent
        radius: Md3.shapeLarge
        color: Md3.primaryContainer
        clip: true

        RowLayout {
            id: content
            anchors.fill: parent
            anchors.margins: 16
            spacing: 16

            Rectangle {
                Layout.alignment: Qt.AlignVCenter
                width: 48
                height: 48
                radius: 24
                color: Md3.primary

                Md3Icon {
                    anchors.centerIn: parent
                    name: launcher.launchBusy ? "rocket_launch" : "sports_esports"
                    size: 24
                    color: Md3.onPrimary
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                Text {
                    Layout.fillWidth: true
                    text: launcher.launchInstanceName.length > 0
                          ? launcher.launchInstanceName
                          : launcher.launchStatus
                    color: Md3.onPrimaryContainer
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.titleMedium
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }

                Text {
                    Layout.fillWidth: true
                    visible: text.length > 0
                    text: launcher.launchDetails.length > 0
                          ? launcher.launchDetails
                          : (launcher.launchBusy ? qsTr("Working...") : launcher.launchStatus)
                    color: Md3.onPrimaryContainer
                    opacity: 0.85
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    elide: Text.ElideRight
                }

                Md3Progress {
                    Layout.fillWidth: true
                    Layout.topMargin: 4
                    visible: launcher.launchBusy || launcher.launchProgress >= 0
                    value: launcher.launchBusy ? launcher.launchProgress : 1
                    color: Md3.primary
                    trackColor: Qt.rgba(0, 0, 0, 0.12)
                    thickness: 6
                }
            }

            Md3Button {
                visible: launcher.launchBusy
                text: qsTr("Cancel")
                variant: "text"
                onClicked: launcher.stop(launcher.launchInstanceId)
            }

            Md3Button {
                visible: !launcher.launchBusy && launcher.launchStatus.length > 0
                text: qsTr("Dismiss")
                variant: "text"
                onClicked: launcher.clearLaunchInfo()
            }
        }
    }
}
