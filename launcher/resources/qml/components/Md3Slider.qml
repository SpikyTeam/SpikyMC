import SpikyMC 1.0
import QtQuick
import QtQuick.Controls

/*!
    Material 3 slider.  Wraps Qt's accessible Slider and replaces its visuals.
*/
Slider {
    id: control

    implicitHeight: 48
    implicitWidth: 200
    stepSize: 1

    background: Item {
        x: control.leftPadding
        y: control.topPadding + control.availableHeight / 2 - height / 2
        width: control.availableWidth
        height: 16

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width
            height: 4
            radius: 2
            color: Md3.surfaceContainerHighest
        }

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: Math.max(0, control.visualPosition * parent.width)
            height: 4
            radius: 2
            color: Md3.primary
        }
    }

    handle: Rectangle {
        x: control.leftPadding + control.visualPosition * (control.availableWidth - width)
        y: control.topPadding + control.availableHeight / 2 - height / 2
        implicitWidth: control.pressed ? 22 : 20
        implicitHeight: implicitWidth
        radius: width / 2
        color: control.enabled ? Md3.primary : Md3.outline
        border.width: control.activeFocus ? 2 : 0
        border.color: Md3.onPrimary
        Behavior on implicitWidth { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
    }
}
