import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*!
    Material 3 snackbar.  Shows a short message with an optional action and
    auto-dismisses.  The caller simply assigns `text` and calls showMessage().
*/
Popup {
    id: root

    property string text: ""
    property string actionText: ""
    property int duration: 5000
    property real bottomOffset: 0
    signal actionClicked()

    parent: Overlay.overlay
    width: Math.min(parent ? Math.max(0, parent.width - 32) : 480, 560)
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.max(8, parent.height - height - 24 - bottomOffset) : 0
    padding: 0
    modal: false
    dim: false
    focus: false
    closePolicy: Popup.NoAutoClose

    function showMessage(message, action) {
        text = message;
        actionText = action === undefined ? "" : action;
        open();
        hideTimer.restart();
    }

    Timer {
        id: hideTimer
        interval: root.duration
        onTriggered: root.close()
    }

    onClosed: hideTimer.stop()

    background: null

    contentItem: Rectangle {
        implicitHeight: 52
        HoverHandler {
            id: actionHover
            onHoveredChanged: {
                if (hovered)
                    hideTimer.stop();
                else if (root.opened)
                    hideTimer.restart();
            }
        }
        radius: Md3.shapeExtraSmall
        color: Md3.inverseSurface

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 8
            spacing: 12

            Text {
                Layout.fillWidth: true
                text: root.text
                color: Md3.inverseOnSurface
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodyMedium
                elide: Text.ElideRight
                maximumLineCount: 2
                wrapMode: Text.Wrap
            }

            Md3Button {
                id: actionButton
                visible: root.actionText.length > 0
                text: root.actionText
                variant: "text"
                foregroundOverride: Md3.inversePrimary
                onActiveFocusChanged: {
                    if (activeFocus)
                        hideTimer.stop();
                    else if (root.opened && !actionHover.hovered)
                        hideTimer.restart();
                }
                onClicked: {
                    root.close();
                    root.actionClicked();
                }
            }
        }
    }

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 180; easing.type: Easing.OutCubic }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 140 }
    }
}
