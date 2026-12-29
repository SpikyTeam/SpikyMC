import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Material 3 skin and cape manager.  The dialog edits the local skin library
    for one online account, previews the selected skin, and uploads the chosen
    skin/cape or resets the current skin on the account.
*/
Popup {
    id: root
    objectName: "skinManagerDialog"

    property var controller: null
    property bool compact: width < 820

    readonly property var capeList: controller ? controller.capes : []
    readonly property var selectedCape: {
        if (!controller)
            return null;
        const id = controller.selectedCapeId;
        const list = controller.capes;
        for (let i = 0; i < list.length; ++i) {
            if (String(list[i].id) === id)
                return list[i];
        }
        return null;
    }
    readonly property int selectedCapeIndex: {
        if (!controller)
            return -1;
        const id = controller.selectedCapeId;
        const list = controller.capes;
        for (let i = 0; i < list.length; ++i) {
            if (String(list[i].id) === id)
                return i;
        }
        return 0;
    }

    parent: Overlay.overlay
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    width: Math.min(parent ? parent.width - 48 : 1040, 1040)
    height: Math.min(parent ? parent.height - 48 : 740, 740)
    padding: 0
    modal: true
    dim: true
    focus: true
    closePolicy: Popup.NoAutoClose

    Overlay.modal: Rectangle {
        color: Qt.rgba(0, 0, 0, 0.45)
    }

    background: null

    function requestClose() {
        if (controller && controller.busy)
            return;
        root.close();
    }

    onClosed: {
        if (controller)
            controller.close();
    }

    Connections {
        target: root.controller
        ignoreUnknownSignals: true
        function onOpenRequested() {
            root.open();
        }
        function onApplied() {
            root.close();
        }
    }

    Shortcut {
        sequence: "Esc"
        enabled: root.opened && !skinMenu.opened && !renameDialog.opened && !deleteDialog.opened
                 && !resetDialog.opened && !addFromWebDialog.opened
        onActivated: root.requestClose()
    }

    contentItem: Rectangle {
        color: Md3.surfaceContainerHigh
        radius: Md3.shapeExtraLarge
        clip: true

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // ---- Header ----------------------------------------------------
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 68
                color: Md3.surfaceContainerHigh

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 20
                    anchors.rightMargin: 12
                    spacing: 12

                    Rectangle {
                        implicitWidth: 40
                        implicitHeight: 40
                        radius: 20
                        color: Md3.primaryContainer

                        Md3Icon {
                            anchors.centerIn: parent
                            name: "palette"
                            size: 22
                            color: Md3.onPrimaryContainer
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Skins and capes")
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.titleLarge
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }

                        Text {
                            Layout.fillWidth: true
                            text: controller ? controller.accountName : ""
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            elide: Text.ElideRight
                        }
                    }

                    Md3Button {
                        visible: !root.compact
                        text: qsTr("Open folder")
                        icon: "folder_open"
                        variant: "text"
                        enabled: controller && !controller.busy
                        onClicked: controller.openSkinFolder()
                    }

                    Md3IconButton {
                        icon: "folder_open"
                        visible: root.compact
                        tooltip: qsTr("Open skins folder")
                        enabled: controller && !controller.busy
                        onClicked: controller.openSkinFolder()
                    }

                    Md3IconButton {
                        icon: "close"
                        tooltip: qsTr("Close skin manager")
                        accessibleName: qsTr("Close skin manager")
                        enabled: controller && !controller.busy
                        onClicked: root.requestClose()
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: Md3.outlineVariant
            }

            // ---- Body ------------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                // Preview and account skin controls
                Rectangle {
                    Layout.preferredWidth: root.compact ? 248 : 304
                    Layout.fillHeight: true
                    color: Md3.surfaceContainerLow

                    ScrollView {
                        anchors.fill: parent
                        anchors.margins: 16
                        clip: true
                        contentWidth: availableWidth

                        ColumnLayout {
                            width: parent.width
                            spacing: 16

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 6

                                Rectangle {
                                    id: previewStage
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: root.compact ? 176 : 224
                                    radius: Md3.shapeLarge
                                    color: Md3.surfaceContainer
                                    border.width: 1
                                    border.color: Md3.outlineVariant
                                    clip: true

                                    // Soft circular stage behind the 3D model.
                                    Rectangle {
                                        anchors.centerIn: parent
                                        width: Math.min(parent.width, parent.height) * 0.78
                                        height: width
                                        radius: width / 2
                                        color: Md3.surfaceContainerHigh
                                        visible: controller && controller.selectedKey.length > 0
                                    }

                                    SkinPreview3D {
                                        id: skinPreview
                                        anchors.fill: parent
                                        anchors.margins: 4
                                        visible: controller && controller.selectedKey.length > 0
                                        skinKey: controller ? controller.selectedKey : ""
                                        skinModel: controller ? controller.selectedModel : "classic"
                                        capeId: controller ? controller.selectedCapeId : ""
                                        revision: controller ? controller.revision : 0
                                        Accessible.role: Accessible.Graphic
                                        Accessible.name: qsTr("3D skin preview")
                                        Accessible.description: qsTr("Drag to rotate, scroll to zoom, double-click to reset the view.")
                                    }

                                    Md3IconButton {
                                        anchors.top: parent.top
                                        anchors.right: parent.right
                                        anchors.margins: 4
                                        icon: "restart_alt"
                                        tooltip: qsTr("Reset view")
                                        accessibleName: qsTr("Reset skin preview view")
                                        visible: controller && controller.selectedKey.length > 0
                                        onClicked: skinPreview.resetView()
                                    }

                                    ColumnLayout {
                                        anchors.centerIn: parent
                                        visible: !controller || controller.selectedKey.length === 0
                                        spacing: 8

                                        Md3Icon {
                                            Layout.alignment: Qt.AlignHCenter
                                            name: "inventory_2"
                                            size: 40
                                            color: Md3.onSurfaceVariant
                                        }

                                        Text {
                                            Layout.alignment: Qt.AlignHCenter
                                            text: qsTr("No skin selected")
                                            color: Md3.onSurfaceVariant
                                            font.family: Md3.fontFamily
                                            font.pixelSize: Md3.bodyMedium
                                        }
                                    }
                                }

                                Text {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    visible: controller && controller.selectedKey.length > 0
                                    text: qsTr("Drag to rotate · Scroll to zoom")
                                    color: Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.labelSmall
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 6

                                Text {
                                    Layout.fillWidth: true
                                    text: controller && controller.selectedName.length > 0
                                          ? controller.selectedName
                                          : qsTr("Skin library")
                                    color: Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.titleSmall
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideRight
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8

                                    Text {
                                        text: controller && controller.selectedModel === "slim"
                                              ? qsTr("Slim model")
                                              : qsTr("Classic model")
                                        color: Md3.onSurfaceVariant
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.bodySmall
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8

                                    Md3Chip {
                                        text: qsTr("Classic")
                                        selected: !controller || controller.selectedModel !== "slim"
                                        enabled: controller && controller.selectedKey.length > 0 && !controller.busy
                                        onClicked: controller.setSkinModel("classic")
                                    }

                                    Md3Chip {
                                        text: qsTr("Slim")
                                        selected: !!controller && controller.selectedModel === "slim"
                                        enabled: controller && controller.selectedKey.length > 0 && !controller.busy
                                        onClicked: controller.setSkinModel("slim")
                                    }
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Cape")
                                    color: Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.titleSmall
                                    font.weight: Font.DemiBold
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 10

                                    Rectangle {
                                        implicitWidth: 44
                                        implicitHeight: 60
                                        radius: Md3.shapeSmall
                                        color: Md3.surfaceContainer
                                        border.width: 1
                                        border.color: Md3.outlineVariant

                                        Image {
                                            anchors.fill: parent
                                            anchors.margins: 4
                                            visible: root.selectedCape !== null && root.selectedCape.hasImage
                                            source: visible
                                                    ? "image://spikyskin/capepreview/"
                                                      + encodeURIComponent(root.selectedCape.id)
                                                      + "?v=" + controller.revision
                                                    : ""
                                            sourceSize: Qt.size(120, 160)
                                            fillMode: Image.PreserveAspectFit
                                            smooth: false
                                        }

                                        Md3Icon {
                                            anchors.centerIn: parent
                                            visible: !(root.selectedCape !== null && root.selectedCape.hasImage)
                                            name: "block"
                                            size: 20
                                            color: Md3.onSurfaceVariant
                                        }
                                    }

                                    Md3ComboBox {
                                        Layout.fillWidth: true
                                        model: root.capeList
                                        textRole: "alias"
                                        valueRole: "id"
                                        currentIndex: root.selectedCapeIndex
                                        syncIndexOnActivate: false
                                        enabled: controller && controller.selectedKey.length > 0 && !controller.busy
                                        placeholderText: qsTr("No cape")
                                        onActivated: (index) => {
                                            if (controller && controller.capes[index])
                                                controller.setSkinCape(controller.capes[index].id);
                                        }
                                    }
                                }
                            }

                            Item { Layout.fillHeight: true; Layout.minimumHeight: 4 }

                            Md3Button {
                                Layout.fillWidth: true
                                text: qsTr("Apply skin")
                                icon: "cloud"
                                enabled: controller && controller.selectedKey.length > 0 && !controller.busy
                                onClicked: controller.applySelectedSkin()
                            }

                            Md3Button {
                                Layout.fillWidth: true
                                text: qsTr("Reset current skin")
                                icon: "restart_alt"
                                variant: "outlined"
                                enabled: controller && !controller.busy
                                onClicked: resetDialog.open()
                            }

                            Text {
                                Layout.fillWidth: true
                                text: qsTr("The selected skin and cape are uploaded to this account.")
                                color: Md3.onSurfaceVariant
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.bodySmall
                                wrapMode: Text.Wrap
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: false
                    Layout.preferredWidth: 1
                    Layout.fillHeight: true
                    color: Md3.outlineVariant
                }

                // Library
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: Md3.surfaceContainerHigh

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: root.compact ? 12 : 16
                        spacing: 12

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Skin library")
                                    color: Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.titleMedium
                                    font.weight: Font.DemiBold
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: controller
                                          ? qsTr("%n skin(s)", "", controller.skins.count)
                                          : ""
                                    color: Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodySmall
                                }
                            }

                            Md3Button {
                                text: root.compact ? qsTr("Add") : qsTr("From file")
                                icon: "folder_open"
                                variant: "tonal"
                                enabled: controller && !controller.busy
                                onClicked: controller.browseAndInstallSkin()
                            }

                            Md3Button {
                                text: root.compact ? qsTr("Web") : qsTr("From web")
                                icon: "public"
                                variant: "outlined"
                                enabled: controller && !controller.busy
                                onClicked: addFromWebDialog.open()
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            radius: Md3.shapeLarge
                            color: Md3.surfaceContainerLow
                            border.width: 1
                            border.color: Md3.outlineVariant
                            clip: true

                            GridView {
                                id: skinGrid
                                anchors.fill: parent
                                anchors.margins: 6
                                clip: true
                                model: controller ? controller.skins : null
                                cellWidth: 132
                                cellHeight: 156
                                boundsBehavior: Flickable.StopAtBounds
                                activeFocusOnTab: true
                                currentIndex: -1
                                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                                onCountChanged: {
                                    if (count > 0 && (currentIndex < 0 || currentIndex >= count))
                                        currentIndex = 0;
                                    else if (count === 0)
                                        currentIndex = -1;
                                }
                                onActiveFocusChanged: if (activeFocus && currentIndex < 0 && count > 0) currentIndex = 0
                                onCurrentIndexChanged: {
                                    if (activeFocus && controller && currentIndex >= 0 && currentIndex < count) {
                                        const key = controller.skins.keyAt(currentIndex);
                                        if (key.length > 0)
                                            controller.selectSkin(key);
                                    }
                                }
                                Keys.onReturnPressed: {
                                    if (controller && controller.selectedKey.length > 0)
                                        controller.selectSkin(controller.selectedKey);
                                }
                                Keys.onEnterPressed: {
                                    if (controller && controller.selectedKey.length > 0)
                                        controller.selectSkin(controller.selectedKey);
                                }
                                Keys.onSpacePressed: {
                                    if (controller && controller.selectedKey.length > 0)
                                        controller.selectSkin(controller.selectedKey);
                                }

                                delegate: Item {
                                    id: skinCard
                                    required property int index
                                    required property string key
                                    required property string name
                                    required property bool isCurrent
                                    readonly property bool selected: controller && controller.selectedKey === skinCard.key
                                    readonly property bool focused: skinGrid.activeFocus && skinGrid.currentIndex === index

                                    width: skinGrid.cellWidth
                                    height: skinGrid.cellHeight

                                    Accessible.role: Accessible.RadioButton
                                    Accessible.name: skinCard.name
                                    Accessible.selected: selected
                                    Accessible.focusable: true
                                    Accessible.onPressAction: if (controller) controller.selectSkin(skinCard.key)

                                    Rectangle {
                                        anchors.fill: parent
                                        anchors.margins: 4
                                        radius: Md3.shapeMedium
                                        color: skinCard.selected
                                               ? Md3.secondaryContainer
                                               : (skinHover.hovered ? Md3.surfaceContainerHigh : "transparent")
                                        border.width: skinCard.selected || skinCard.focused ? 2 : 1
                                        border.color: skinCard.focused ? Md3.primary
                                                     : (skinCard.selected ? Md3.primary : Md3.outlineVariant)
                                        Behavior on color { ColorAnimation { duration: 120 } }

                                        ColumnLayout {
                                            anchors.fill: parent
                                            anchors.margins: 8
                                            spacing: 4

                                            Rectangle {
                                                Layout.alignment: Qt.AlignHCenter
                                                implicitWidth: 84
                                                implicitHeight: 84
                                                radius: Md3.shapeSmall
                                                color: Md3.surfaceContainer

                                                Image {
                                                    anchors.centerIn: parent
                                                    width: 76
                                                    height: 76
                                                    source: "image://spikyskin/preview/" + encodeURIComponent(skinCard.name)
                                                            + "?v=" + controller.skins.revision
                                                    sourceSize: Qt.size(152, 152)
                                                    fillMode: Image.PreserveAspectFit
                                                    smooth: false
                                                }
                                            }

                                            Text {
                                                Layout.fillWidth: true
                                                horizontalAlignment: Text.AlignHCenter
                                                text: skinCard.name
                                                color: skinCard.selected ? Md3.onSecondaryContainer : Md3.onSurface
                                                font.family: Md3.fontFamily
                                                font.pixelSize: Md3.bodySmall
                                                font.weight: Font.Medium
                                                elide: Text.ElideMiddle
                                            }

                                            RowLayout {
                                                Layout.fillWidth: true
                                                spacing: 4

                                                Rectangle {
                                                    visible: skinCard.isCurrent
                                                    implicitWidth: currentLabel.implicitWidth + 8
                                                    implicitHeight: 16
                                                    radius: 8
                                                    color: Md3.primary

                                                    Text {
                                                        id: currentLabel
                                                        anchors.centerIn: parent
                                                        text: qsTr("In use")
                                                        color: Md3.onPrimary
                                                        font.family: Md3.fontFamily
                                                        font.pixelSize: Md3.labelSmall
                                                    }
                                                }

                                                Item { Layout.fillWidth: true }
                                            }
                                        }

                                        HoverHandler { id: skinHover }
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        anchors.margins: 4
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            skinGrid.forceActiveFocus();
                                            skinGrid.currentIndex = skinCard.index;
                                            if (controller)
                                                controller.selectSkin(skinCard.key);
                                        }
                                    }

                                    Item {
                                        id: cardMenuButton
                                        width: 28
                                        height: 28
                                        anchors.right: parent.right
                                        anchors.rightMargin: 6
                                        anchors.top: parent.top
                                        anchors.topMargin: 4
                                        z: 2
                                        activeFocusOnTab: controller && !controller.busy
                                        Accessible.role: Accessible.Button
                                        Accessible.name: qsTr("Skin actions")
                                        Accessible.focusable: true
                                        Accessible.onPressAction: openMenu()
                                        Keys.onReturnPressed: openMenu()
                                        Keys.onEnterPressed: openMenu()
                                        Keys.onSpacePressed: openMenu()

                                        function openMenu() {
                                            if (!controller || controller.busy)
                                                return;
                                            skinMenu.skinKey = skinCard.key;
                                            skinMenu.skinName = skinCard.name;
                                            skinMenu.isCurrent = skinCard.isCurrent;
                                            const point = cardMenuButton.mapToItem(Overlay.overlay, 0, cardMenuButton.height);
                                            skinMenu.openAt(point.x, point.y + 4);
                                        }

                                        Rectangle {
                                            anchors.fill: parent
                                            anchors.margins: -2
                                            radius: 16
                                            color: "transparent"
                                            visible: cardMenuButton.activeFocus
                                            border.width: 2
                                            border.color: Md3.primary
                                        }

                                        Rectangle {
                                            anchors.fill: parent
                                            radius: 14
                                            color: Md3.surfaceContainerHigh
                                            opacity: cardMenuMouse.containsMouse ? 0.95 : 0.0
                                            Behavior on opacity { NumberAnimation { duration: 120 } }
                                        }

                                        Md3Icon {
                                            anchors.centerIn: parent
                                            name: "more_vert"
                                            size: 18
                                            color: Md3.onSurfaceVariant
                                            opacity: cardMenuMouse.containsMouse || skinCard.selected ? 0.9 : 0.0
                                        }

                                        MouseArea {
                                            id: cardMenuMouse
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            enabled: controller && !controller.busy
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: {
                                                cardMenuButton.forceActiveFocus();
                                                cardMenuButton.openMenu();
                                            }
                                        }
                                    }
                                }
                            }

                            EmptyState {
                                anchors.centerIn: parent
                                width: Math.min(parent.width - 32, 380)
                                visible: controller && controller.skins.count === 0
                                icon: "inventory_2"
                                title: qsTr("No skins saved yet")
                                description: qsTr("Add a 64×64 PNG skin from a file, a link or a Minecraft username to get started.")
                                actionText: qsTr("Choose file")
                                actionIcon: "folder_open"
                                compact: root.compact
                                onActionClicked: if (controller) controller.browseAndInstallSkin()
                            }
                        }
                    }

                    // Busy state layer
                    Rectangle {
                        anchors.fill: parent
                        visible: controller && controller.busy
                        color: Qt.rgba(Md3.surfaceContainerHigh.r, Md3.surfaceContainerHigh.g,
                                       Md3.surfaceContainerHigh.b, 0.78)
                        z: 5

                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            acceptedButtons: Qt.AllButtons
                        }

                        Rectangle {
                            anchors.centerIn: parent
                            width: Math.min(parent.width - 48, 320)
                            implicitHeight: busyColumn.implicitHeight + 40
                            radius: Md3.shapeLarge
                            color: Md3.surfaceContainer
                            border.width: 1
                            border.color: Md3.outlineVariant

                            ColumnLayout {
                                id: busyColumn
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 20
                                spacing: 14

                                Text {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    text: controller ? (controller.busyText.length > 0 ? controller.busyText
                                                                                      : qsTr("Working…")) : ""
                                    color: Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodyMedium
                                    elide: Text.ElideRight
                                }

                                Md3Progress {
                                    Layout.fillWidth: true
                                    value: -1
                                    thickness: 4
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // ---- Per-skin context menu --------------------------------------------
    Md3Menu {
        id: skinMenu
        property string skinKey: ""
        property string skinName: ""
        property bool isCurrent: false

        items: [
            { text: qsTr("Rename"), icon: "edit" },
            {
                text: qsTr("Delete"),
                icon: "delete",
                destructive: true,
                enabled: !skinMenu.isCurrent
            }
        ]
        onTriggered: (index) => {
            if (index === 0) {
                renameDialog.skinKey = skinMenu.skinKey;
                renameDialog.initialName = skinMenu.skinName;
                renameDialog.open();
            } else if (index === 1) {
                deleteDialog.skinKey = skinMenu.skinKey;
                deleteDialog.skinName = skinMenu.skinName;
                deleteDialog.open();
            }
        }
    }

    // ---- Rename dialog -----------------------------------------------------
    Md3Dialog {
        id: renameDialog
        objectName: "renameSkinDialog"

        property string skinKey: ""
        property string initialName: ""

        title: qsTr("Rename skin")
        confirmText: qsTr("Rename")
        confirmEnabled: renameField.text.trim().length > 0
        onOpened: {
            renameField.text = initialName;
            renameField.forceInputFocus();
        }
        onConfirmed: {
            if (controller)
                controller.renameSkin(skinKey, renameField.text);
        }

        Md3TextField {
            id: renameField
            Layout.fillWidth: true
            label: qsTr("Skin name")
            containerColor: Md3.surfaceContainerHigh
            placeholderText: qsTr("My skin")
            maximumLength: 64
            onAccepted: if (renameDialog.confirmEnabled) renameDialog.confirm()
        }
    }

    // ---- Delete confirmation ----------------------------------------------
    Md3Dialog {
        id: deleteDialog
        objectName: "deleteSkinDialog"

        property string skinKey: ""
        property string skinName: ""

        title: qsTr("Delete skin?")
        description: qsTr("Remove \"%1\" from the skin library?").arg(skinName)
        confirmText: qsTr("Delete")
        destructive: true
        onConfirmed: if (controller) controller.deleteSkin(skinKey)
    }

    // ---- Reset current skin confirmation ----------------------------------
    Md3Dialog {
        id: resetDialog
        objectName: "resetSkinDialog"

        title: qsTr("Reset current skin?")
        description: qsTr("Remove the active skin from this account. The local copy stays in your skin library.")
        confirmText: qsTr("Reset skin")
        destructive: true
        onConfirmed: if (controller) controller.resetCurrentSkin()
    }

    // ---- Add skin from URL or username ------------------------------------
    Md3Dialog {
        id: addFromWebDialog
        objectName: "skinFromWebDialog"

        title: qsTr("Add skin from the web")
        description: qsTr("Download a PNG skin from a direct link, or look up the current skin of a Minecraft account.")
        confirmText: ""
        cancelText: qsTr("Close")
        onOpened: urlField.forceInputFocus()

        function submitUrl() {
            if (!controller || urlField.text.trim().length === 0)
                return;
            const url = urlField.text.trim();
            close();
            controller.downloadSkinFromUrl(url);
        }

        function submitUsername() {
            if (!controller || usernameField.text.trim().length === 0)
                return;
            const username = usernameField.text.trim();
            close();
            controller.downloadSkinByUsername(username);
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 12

            Md3TextField {
                id: urlField
                Layout.fillWidth: true
                label: qsTr("Image URL")
                placeholderText: "https://example.com/skin.png"
                leadingIcon: "link"
                showClearButton: true
                containerColor: Md3.surfaceContainerHigh
                onAccepted: addFromWebDialog.submitUrl()
            }

            Md3Button {
                id: downloadUrlButton
                Layout.alignment: Qt.AlignRight
                text: qsTr("Download from URL")
                icon: "download"
                variant: "tonal"
                enabled: !!controller && urlField.text.trim().length > 0 && !controller.busy
                onClicked: addFromWebDialog.submitUrl()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: Md3.outlineVariant
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 12

            Md3TextField {
                id: usernameField
                Layout.fillWidth: true
                label: qsTr("Minecraft username")
                placeholderText: "Notch"
                leadingIcon: "search"
                showClearButton: true
                maximumLength: 16
                containerColor: Md3.surfaceContainerHigh
                onAccepted: addFromWebDialog.submitUsername()
            }

            Md3Button {
                id: lookupButton
                Layout.alignment: Qt.AlignRight
                text: qsTr("Look up skin")
                icon: "search"
                variant: "tonal"
                enabled: !!controller && usernameField.text.trim().length > 0 && !controller.busy
                onClicked: addFromWebDialog.submitUsername()
            }
        }
    }
}
