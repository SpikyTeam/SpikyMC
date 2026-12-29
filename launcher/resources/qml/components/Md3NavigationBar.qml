import SpikyMC 1.0
import QtQuick
import QtQuick.Layouts

/*!
    Material 3 navigation bar for the compact layout.
*/
Item {
    id: root

    property var items: []
    property int currentIndex: 0

    signal activated(int index)

    implicitHeight: 80

    Rectangle {
        anchors.fill: parent
        color: Md3.surfaceContainer
        border.width: 0
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        spacing: 0

        Repeater {
            model: root.items

            delegate: Item {
                id: entry
                required property var modelData
                required property int index

                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                activeFocusOnTab: true

                Accessible.role: Accessible.PageTab
                Accessible.name: entry.modelData.label
                Accessible.selected: root.currentIndex === entry.index
                Accessible.focusable: true
                Accessible.onPressAction: root.activated(entry.index)

                Keys.onReturnPressed: root.activated(entry.index)
                Keys.onEnterPressed: root.activated(entry.index)
                Keys.onSpacePressed: root.activated(entry.index)

                Column {
                    anchors.centerIn: parent
                    spacing: 4

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 64
                        height: 32
                        radius: 16
                        color: root.currentIndex === entry.index ? Md3.secondaryContainer : "transparent"
                        border.width: entry.activeFocus ? 2 : 0
                        border.color: Md3.primary
                        Behavior on color { ColorAnimation { duration: 140 } }

                        Md3Icon {
                            anchors.centerIn: parent
                            name: entry.modelData.icon
                            size: 22
                            color: root.currentIndex === entry.index ? Md3.onSecondaryContainer : Md3.onSurfaceVariant
                        }

                        Rectangle {
                            visible: (entry.modelData.badge || 0) > 0
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.rightMargin: 8
                            anchors.topMargin: 2
                            width: 8
                            height: 8
                            radius: 4
                            color: Md3.error
                        }
                    }

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: Math.min(implicitWidth, Math.max(0, entry.width - 8))
                        text: entry.modelData.label
                        color: root.currentIndex === entry.index ? Md3.onSurface : Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.labelMedium
                        font.weight: root.currentIndex === entry.index ? Font.DemiBold : Font.Medium
                        elide: Text.ElideRight
                        maximumLineCount: 1
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        entry.forceActiveFocus();
                        root.activated(entry.index);
                    }
                }
            }
        }
    }
}
