import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*!
    Material 3 modal dialog.  Content passed as default children is placed in
    the body of the card; the action row is generated from confirm/cancel text.
    Long bodies scroll while the title and action row stay visible.
*/
Popup {
    id: root

    property string title: ""
    property string description: ""
    property string confirmText: qsTr("OK")
    property string cancelText: qsTr("Cancel")
    property bool destructive: false
    property bool confirmEnabled: true
    property bool focusConfirm: false
    property bool closeOnConfirm: true

    signal confirmed()
    signal cancelled()

    default property alias body: bodyColumn.data

    readonly property real maxAvailableHeight: parent ? Math.max(240, parent.height - 48) : 640
    readonly property int headerCount: (titleText.visible ? 1 : 0) + (descriptionText.visible ? 1 : 0)
    readonly property real topContentHeight: (titleText.visible ? titleText.implicitHeight : 0)
                                             + (descriptionText.visible ? descriptionText.implicitHeight : 0)
    readonly property real bodyMaxHeight: Math.max(96, maxAvailableHeight - 48 - topContentHeight
                                                   - 16 * (headerCount + 1) - footerRow.implicitHeight)
    readonly property real bodyHeight: Math.min(bodyColumn.implicitHeight, bodyMaxHeight)
    readonly property bool hasBody: bodyHeight > 0
    readonly property int layoutGaps: headerCount + (hasBody ? 1 : 0)

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(parent ? parent.width - 48 : 560, 560)
    padding: 0
    modal: true
    dim: true
    closePolicy: Popup.NoAutoClose
    focus: true

    Overlay.modal: Rectangle {
        color: Qt.rgba(0, 0, 0, 0.4)
    }

    function confirm() {
        if (!root.confirmEnabled)
            return;
        if (root.closeOnConfirm)
            close();
        confirmed();
    }

    function cancel() {
        close();
        cancelled();
    }

    onOpened: {
        if (root.focusConfirm && confirmButton.visible && confirmButton.enabled)
            confirmButton.forceActiveFocus();
        else if (cancelButton.visible && cancelButton.enabled)
            cancelButton.forceActiveFocus();
        else if (confirmButton.visible && confirmButton.enabled)
            confirmButton.forceActiveFocus();
        else
            contentItem.forceActiveFocus();
    }

    background: null

    contentItem: Rectangle {
        focus: true
        Keys.onEscapePressed: (event) => {
            if (root.opened) {
                root.cancel();
                event.accepted = true;
            }
        }
        implicitWidth: root.width
        implicitHeight: Math.min(48 + root.topContentHeight + root.bodyHeight
                                 + 16 * root.layoutGaps + footerRow.implicitHeight,
                                 root.maxAvailableHeight)
        color: Md3.surfaceContainerHigh
        radius: Md3.shapeExtraLarge

        ColumnLayout {
            id: dialogLayout
            anchors.fill: parent
            anchors.margins: 24
            spacing: 16

            Text {
                id: titleText
                visible: root.title.length > 0
                Layout.fillWidth: true
                text: root.title
                color: Md3.onSurface
                font.family: Md3.fontFamily
                font.pixelSize: Md3.headlineSmall
                font.weight: Font.Medium
                wrapMode: Text.Wrap
            }

            Text {
                id: descriptionText
                visible: root.description.length > 0
                Layout.fillWidth: true
                text: root.description
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodyMedium
                lineHeight: 1.35
                wrapMode: Text.Wrap
            }

            Flickable {
                id: bodyScroll
                Layout.fillWidth: true
                Layout.preferredHeight: root.bodyHeight
                Layout.maximumHeight: root.bodyHeight
                implicitHeight: root.bodyHeight
                contentWidth: width
                contentHeight: bodyColumn.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                flickableDirection: Flickable.VerticalFlick
                interactive: contentHeight > height
                visible: root.hasBody
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                ColumnLayout {
                    id: bodyColumn
                    width: bodyScroll.width
                    spacing: 12
                }
            }

            RowLayout {
                id: footerRow
                Layout.fillWidth: true
                spacing: 8

                Item { Layout.fillWidth: true }

                Md3Button {
                    id: cancelButton
                    visible: root.cancelText.length > 0
                    text: root.cancelText
                    variant: "text"
                    onClicked: root.cancel()
                }

                Md3Button {
                    id: confirmButton
                    visible: root.confirmText.length > 0
                    text: root.confirmText
                    enabled: root.confirmEnabled
                    destructive: root.destructive
                    variant: "filled"
                    onClicked: root.confirm()
                }
            }
        }

        Rectangle {
            visible: root.destructive
            anchors { right: parent.right; top: parent.top; margins: 0 }
            width: 72
            height: 72
            radius: 36
            color: Md3.error
            opacity: 0.0
        }
    }

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 160; easing.type: Easing.OutCubic }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 120; easing.type: Easing.InCubic }
    }
}
