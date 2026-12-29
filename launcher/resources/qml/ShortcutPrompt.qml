import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"
import "pages"

Rectangle {
    id: root
    color: Md3.surface
    property string iconKey: shortcutPrompt.iconKey
    property string mode: "instance"
    readonly property string suggestedName: {
        const name = shortcutPrompt.instanceName;
        if (mode === "world" && world.currentIndex >= 0)
            return qsTr("%1 - %2").arg(name).arg(shortcutPrompt.worlds[world.currentIndex].name);
        if (mode === "server" && address.text.trim())
            return qsTr("%1 - Server %2").arg(name).arg(address.text.trim());
        return name;
    }
    readonly property string resolvedName: shortcutName.text.trim() || root.suggestedName
    readonly property bool canCreate: root.resolvedName.trim().length > 0
                                      && (root.mode !== "world" || world.currentIndex >= 0)
                                      && (root.mode !== "server" || address.text.trim().length > 0)

    function submit() {
        if (!root.canCreate)
            return;
        shortcutPrompt.createShortcut(root.resolvedName,
                                      root.iconKey, destination.currentIndex, account.currentIndex,
                                      root.mode === "world" ? world.currentIndex : -1,
                                      root.mode === "server" ? address.text.trim() : "");
    }

    Component.onCompleted: shortcutName.forceInputFocus()

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        Text {
            text: qsTr("Create shortcut")
            font.family: Md3.fontFamily
            font.pixelSize: Md3.headlineSmall
            font.weight: Font.DemiBold
            color: Md3.onSurface
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            AbstractButton {
                id: iconButton
                implicitWidth: 64
                implicitHeight: 64
                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Change shortcut icon")
                Accessible.focusable: true
                Accessible.onPressAction: picker.openFor("", root.iconKey)
                onClicked: picker.openFor("", root.iconKey)
                background: Rectangle {
                    radius: Md3.shapeMedium
                    color: Md3.secondaryContainer
                    border.color: iconButton.visualFocus || iconButton.hovered ? Md3.primary : "transparent"
                }
                contentItem: Image {
                    source: "image://spikyicon/key/" + encodeURIComponent(root.iconKey) + "?r=" + picker.iconRevision
                    fillMode: Image.PreserveAspectFit
                    sourceSize: Qt.size(48, 48)
                }
                padding: 8
                Md3Icon {
                    anchors.bottom: parent.bottom
                    anchors.right: parent.right
                    name: "edit"
                    size: 16
                    color: Md3.onSecondaryContainer
                }
            }
            Md3TextField {
                id: shortcutName
                containerColor: Md3.surface
                Layout.fillWidth: true
                label: qsTr("Shortcut name")
                placeholderText: root.suggestedName
                maximumLength: 128
                showClearButton: true
                error: shortcutPrompt.errorText.length > 0
                helperText: shortcutPrompt.errorText
                onEdited: shortcutPrompt.clearError()
                onAccepted: root.submit()
            }
        }
        Md3ComboBox {
            id: destination
            Layout.fillWidth: true
            label: qsTr("Save to")
            model: shortcutPrompt.destinations
            textRole: "label"
            currentIndex: 0
        }
        Md3ComboBox {
            id: account
            Layout.fillWidth: true
            visible: shortcutPrompt.accounts.length > 1
            label: qsTr("Account")
            model: shortcutPrompt.accounts
            textRole: "label"
            currentIndex: 0
        }
        RowLayout {
            spacing: 8
            Md3Chip {
                text: qsTr("Instance")
                icon: "inventory_2"
                selected: root.mode === "instance"
                onClicked: root.mode = "instance"
            }
            Md3Chip {
                visible: shortcutPrompt.worlds.length > 0
                text: qsTr("World")
                icon: "map"
                selected: root.mode === "world"
                onClicked: root.mode = "world"
            }
            Md3Chip {
                text: qsTr("Server")
                icon: "lan"
                selected: root.mode === "server"
                onClicked: root.mode = "server"
            }
        }
        Md3ComboBox {
            id: world
            Layout.fillWidth: true
            visible: root.mode === "world"
            label: qsTr("World to open")
            model: shortcutPrompt.worlds
            textRole: "label"
            currentIndex: model.length ? 0 : -1
        }
        Md3TextField {
            id: address
            containerColor: Md3.surface
            Layout.fillWidth: true
            visible: root.mode === "server"
            label: qsTr("Server address")
            placeholderText: qsTr("play.example.org:25565")
            onEdited: shortcutPrompt.clearError()
            onAccepted: root.submit()
        }
        Text {
            Layout.fillWidth: true
            visible: shortcutPrompt.errorText.length === 0
            text: qsTr("Name: %1").arg(root.resolvedName)
            textFormat: Text.PlainText
            font.family: Md3.fontFamily
            font.pixelSize: Md3.bodySmall
            color: Md3.onSurfaceVariant
            elide: Text.ElideMiddle
        }
        Item { Layout.fillHeight: true }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            Md3Button {
                text: qsTr("Cancel")
                variant: "text"
                onClicked: shortcutPrompt.reject()
            }
            Md3Button {
                text: qsTr("Create shortcut")
                icon: "open_in_new"
                enabled: root.canCreate
                onClicked: root.submit()
            }
        }
    }
    IconPickerDialog {
        id: picker
        iconModel: shortcutPrompt.icons
        iconRevision: launcher.iconRevision
        onIconAccepted: key => {
            picker.iconRevision += 1;
            root.iconKey = key;
        }
    }
}
