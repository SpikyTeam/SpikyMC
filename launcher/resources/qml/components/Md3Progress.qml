import SpikyMC 1.0
import QtQuick

/*!
    Material 3 linear progress indicator.
    value < 0 shows the indeterminate animation.
*/
Item {
    id: root

    property real value: -1
    property color color: Md3.primary
    property color trackColor: Md3.surfaceContainerHighest
    property real thickness: 4

    implicitWidth: 200
    implicitHeight: thickness
    clip: true

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: root.trackColor
    }

    Rectangle {
        id: determinate
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        height: parent.height
        radius: height / 2
        width: root.value >= 0 ? Math.max(parent.height, parent.width * Math.min(root.value, 1)) : 0
        color: root.color
        visible: root.value >= 0
        Behavior on width { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }
    }

    Rectangle {
        id: indeterminate
        anchors.verticalCenter: parent.verticalCenter
        width: Math.max(parent.width * 0.35, 48)
        height: parent.height
        radius: height / 2
        color: root.color
        visible: root.value < 0
        x: -width

        SequentialAnimation on x {
            running: root.value < 0
            loops: Animation.Infinite
            NumberAnimation { from: -indeterminate.width; to: root.width; duration: 1400; easing.type: Easing.InOutCubic }
            PauseAnimation { duration: 250 }
        }
    }
}
