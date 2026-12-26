import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*!
    Material 3 navigation rail for the wide layout.

    items: [{ label, icon, badge }]
*/
Item {
    id: root

    property var items: []
    property int currentIndex: 0
    property bool extended: false
    property string accountName: ""
    property string accountId: ""
    property bool accountHasFace: true
    property int accountRevision: 0
    property bool showAccount: true

    signal activated(int index)
    signal accountClicked()

    implicitWidth: extended ? 220 : 100
    Behavior on implicitWidth { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }

    Rectangle {
        anchors.fill: parent
        color: Md3.surfaceContainerLow
        border.width: 0
    }

    Md3Button {
        id: brand
        anchors.top: parent.top
        anchors.topMargin: 16
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.extended ? parent.width - 12 : 56
        height: 56
        variant: "text"
        text: ""
        icon: ""
        accessibleName: root.items.length > 0 && root.items[0] ? root.items[0].label : qsTr("Home")
        onClicked: root.activated(0)

        Md3Icon {
            anchors.centerIn: parent
            name: "sports_esports"
            size: 30
            color: Md3.primary
        }
    }

    Flickable {
        id: destinationsFlick
        anchors.top: brand.bottom
        anchors.topMargin: 8
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: root.showAccount ? accountFooter.top : parent.bottom
        contentWidth: width
        contentHeight: destinations.height + 16
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        Column {
            id: destinations
            x: (destinationsFlick.width - width) / 2
            y: 8
            spacing: 4

            Repeater {
                model: root.items

            delegate: Item {
                id: entry
                required property var modelData
                required property int index

                width: root.extended ? root.width - 24 : 88
                height: root.extended ? 48 : 56
                activeFocusOnTab: true

                Accessible.role: Accessible.PageTab
                Accessible.name: entry.modelData.label
                Accessible.selected: root.currentIndex === entry.index
                Accessible.focusable: true
                Accessible.onPressAction: root.activated(entry.index)

                Keys.onReturnPressed: root.activated(entry.index)
                Keys.onEnterPressed: root.activated(entry.index)
                Keys.onSpacePressed: root.activated(entry.index)

                Rectangle {
                    anchors.fill: parent
                    anchors.leftMargin: root.extended ? 4 : 16
                    anchors.rightMargin: root.extended ? 4 : 16
                    anchors.topMargin: 0
                    anchors.bottomMargin: 0
                    radius: Md3.shapeFull
                    color: root.currentIndex === entry.index
                           ? Md3.secondaryContainer
                           : (entryMouse.containsMouse ? Md3.surfaceContainerHighest : "transparent")
                    border.width: entry.activeFocus ? 2 : 0
                    border.color: Md3.primary
                    Behavior on color { ColorAnimation { duration: 140 } }
                }

                Column {
                    visible: !root.extended
                    anchors.centerIn: parent
                    spacing: 4

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 32
                        height: 32
                        radius: 16
                        color: root.currentIndex === entry.index ? Md3.onSecondaryContainer : "transparent"
                        visible: false
                    }

                    Md3Icon {
                        anchors.horizontalCenter: parent.horizontalCenter
                        name: entry.modelData.icon
                        size: 24
                        color: root.currentIndex === entry.index ? Md3.onSecondaryContainer : Md3.onSurfaceVariant
                    }

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: Math.min(implicitWidth, 92)
                        text: entry.modelData.label
                        color: root.currentIndex === entry.index ? Md3.onSurface : Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.labelMedium
                        font.weight: root.currentIndex === entry.index ? Font.DemiBold : Font.Medium
                        horizontalAlignment: Text.AlignHCenter
                        elide: Text.ElideRight
                    }
                }

                RowLayout {
                    visible: root.extended
                    anchors.fill: parent
                    anchors.leftMargin: 20
                    anchors.rightMargin: 16
                    spacing: 12

                    Md3Icon {
                        name: entry.modelData.icon
                        size: 24
                        color: root.currentIndex === entry.index ? Md3.onSecondaryContainer : Md3.onSurfaceVariant
                    }

                    Text {
                        Layout.fillWidth: true
                        text: entry.modelData.label
                        color: root.currentIndex === entry.index ? Md3.onSecondaryContainer : Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.labelLarge
                        font.weight: root.currentIndex === entry.index ? Font.DemiBold : Font.Medium
                        elide: Text.ElideRight
                    }

                    Rectangle {
                        visible: (entry.modelData.badge || 0) > 0
                        implicitWidth: Math.max(20, badgeText.implicitWidth + 10)
                        implicitHeight: 20
                        radius: 10
                        color: Md3.error

                        Text {
                            id: badgeText
                            anchors.centerIn: parent
                            text: entry.modelData.badge || 0
                            color: Md3.onError
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.labelSmall
                            font.weight: Font.DemiBold
                        }
                    }
                }

                MouseArea {
                    id: entryMouse
                    anchors.fill: parent
                    hoverEnabled: true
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

    Rectangle {
        id: accountFooter
        visible: root.showAccount
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 12
        height: root.extended ? 56 : 64
        radius: Md3.shapeFull
        color: accountMouse.containsMouse ? Md3.surfaceContainerHighest : "transparent"
        border.width: activeFocus ? 2 : 0
        border.color: Md3.primary
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: root.accountName.length > 0 ? root.accountName : qsTr("Add account")
        Accessible.description: qsTr("Active account")
        Accessible.focusable: true
        Accessible.onPressAction: root.accountClicked()
        Keys.onReturnPressed: root.accountClicked()
        Keys.onEnterPressed: root.accountClicked()
        Keys.onSpacePressed: root.accountClicked()
        Behavior on color { ColorAnimation { duration: 140 } }

        RowLayout {
            visible: root.extended
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 12
            spacing: 10

            Md3Avatar {
                accountId: root.accountId
                name: root.accountName
                hasFace: root.accountHasFace
                revision: root.accountRevision
                size: 36
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                Text {
                    Layout.fillWidth: true
                    text: root.accountName.length > 0 ? root.accountName : qsTr("Add account")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.labelLarge
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }

                Text {
                    text: qsTr("Active account")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.labelSmall
                }
            }
        }

        Md3Avatar {
            visible: !root.extended
            anchors.centerIn: parent
            accountId: root.accountId
            name: root.accountName
            hasFace: root.accountHasFace
            revision: root.accountRevision
            size: 36
        }

        MouseArea {
            id: accountMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                accountFooter.forceActiveFocus();
                root.accountClicked();
            }
        }
    }
}
