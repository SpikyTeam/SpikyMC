import SpikyMC 1.0
import QtQuick

/*!
    Material 3 press ripple.  Call burst(x, y) from a MouseArea.
*/
Item {
    id: root

    property color color: "#ffffff"
    property real maximumDiameter: Math.max(width, height) * 2.2

    clip: true

    function burst(x, y) {
        ripple.width = maximumDiameter;
        ripple.height = maximumDiameter;
        ripple.x = x - ripple.width / 2;
        ripple.y = y - ripple.height / 2;
        ripple.scale = 0.15;
        ripple.opacity = 0.18;
        animation.restart();
    }

    Rectangle {
        id: ripple
        width: 0
        height: 0
        radius: width / 2
        color: root.color
        opacity: 0
        scale: 0.15
        transformOrigin: Item.Center
        antialiasing: true
    }

    ParallelAnimation {
        id: animation
        NumberAnimation {
            target: ripple
            property: "scale"
            from: 0.15
            to: 1
            duration: 450
            easing.type: Easing.OutCubic
        }
        NumberAnimation {
            target: ripple
            property: "opacity"
            from: 0.18
            to: 0
            duration: 450
            easing.type: Easing.OutCubic
        }
    }
}
