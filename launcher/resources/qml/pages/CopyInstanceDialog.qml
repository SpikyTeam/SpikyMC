import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Material 3 dialog for copying an instance: name, group, icon, which folders
    to include and how files should be linked/copied.
*/
Popup {
    id: root
    objectName: "copyInstanceDialog"

    property string instanceId: ""
    property string originalName: ""
    property string iconKey: "default"
    property string group: ""
    property bool canClone: false
    property bool canLink: false
    property string filesystem: ""

    property bool copySaves: true
    property bool keepPlaytime: true
    property bool copyGameOptions: true
    property bool copyResourcePacks: true
    property bool copyShaderPacks: true
    property bool copyServers: true
    property bool copyMods: true
    property bool copyScreenshots: true

    property bool useClone: false
    property bool useSymLinks: false
    property bool useHardLinks: false
    property bool linkRecursively: false
    property bool dontLinkSaves: false

    readonly property bool allContentSelected: copySaves && keepPlaytime && copyGameOptions &&
                                               copyResourcePacks && copyShaderPacks && copyServers &&
                                               copyMods && copyScreenshots
    readonly property bool linksInUse: useSymLinks || useHardLinks

    parent: Overlay.overlay
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    width: Math.min(parent ? parent.width - 48 : 660, 660)
    height: Math.min(parent ? parent.height - 48 : 760, 760)
    padding: 0
    modal: true
    dim: true
    focus: true
    closePolicy: Popup.NoAutoClose

    Overlay.modal: Rectangle {
        color: Qt.rgba(0, 0, 0, 0.45)
    }

    background: null

    function openFor(id) {
        const info = launcher.instanceCopyInfo(id);
        instanceId = id;
        originalName = info.name || "";
        iconKey = info.iconKey || "default";
        group = info.group || "";
        canClone = info.canClone === true;
        canLink = info.canLink === true;
        filesystem = info.filesystem || "";

        copySaves = true;
        keepPlaytime = true;
        copyGameOptions = true;
        copyResourcePacks = true;
        copyShaderPacks = true;
        copyServers = true;
        copyMods = true;
        copyScreenshots = true;
        useClone = false;
        useSymLinks = false;
        useHardLinks = false;
        linkRecursively = false;
        dontLinkSaves = false;

        nameField.text = originalName;
        groupField.text = group;
        open();
    }

    function setGroup(value) {
        root.group = value;
        if (groupField.text !== value)
            groupField.text = value;
    }

    function setAllContent(value) {
        copySaves = value;
        keepPlaytime = value;
        copyGameOptions = value;
        copyResourcePacks = value;
        copyShaderPacks = value;
        copyServers = value;
        copyMods = value;
        copyScreenshots = value;
    }

    function submit() {
        if (nameField.text.trim().length === 0)
            return;
        const options = {
            copySaves: root.copySaves,
            keepPlaytime: root.keepPlaytime,
            copyGameOptions: root.copyGameOptions,
            copyResourcePacks: root.copyResourcePacks,
            copyShaderPacks: root.copyShaderPacks,
            copyServers: root.copyServers,
            copyMods: root.copyMods,
            copyScreenshots: root.copyScreenshots,
            useClone: root.useClone,
            useSymLinks: root.useSymLinks,
            useHardLinks: root.useHardLinks,
            linkRecursively: root.linkRecursively,
            dontLinkSaves: root.dontLinkSaves
        };
        if (launcher.copyInstanceWithOptions(root.instanceId, nameField.text, root.group, root.iconKey, options))
            root.close();
    }

    onOpened: nameField.forceInputFocus()

    Shortcut {
        sequence: "Esc"
        enabled: root.opened && !copyIconPicker.opened && !groupMenu.opened
        onActivated: root.close()
    }

    contentItem: Rectangle {
        color: Md3.surfaceContainerHigh
        radius: Md3.shapeExtraLarge
        clip: true

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // ---- Header ----------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.rightMargin: 12
                Layout.topMargin: 14
                Layout.bottomMargin: 10
                spacing: 12

                Rectangle {
                    implicitWidth: 42
                    implicitHeight: 42
                    radius: 21
                    color: Md3.primaryContainer

                    Md3Icon {
                        anchors.centerIn: parent
                        name: "content_copy"
                        size: 22
                        color: Md3.onPrimaryContainer
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Copy instance")
                        color: Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.titleLarge
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.originalName.length > 0
                              ? qsTr("Create a copy of \"%1\"").arg(root.originalName)
                              : qsTr("Create a copy of this instance")
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodySmall
                        elide: Text.ElideRight
                    }
                }

                Md3IconButton {
                    icon: "close"
                    tooltip: qsTr("Close")
                    accessibleName: tooltip
                    onClicked: root.close()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: Md3.outlineVariant
            }

            // ---- Body ------------------------------------------------------
            ScrollView {
                id: scroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentWidth: availableWidth
                ScrollBar.vertical.policy: ScrollBar.AsNeeded

                ColumnLayout {
                    width: scroll.availableWidth
                    spacing: 16

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.leftMargin: 24
                        Layout.rightMargin: 24
                        Layout.topMargin: 16
                        spacing: 14

                        // Identity
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 16

                            Rectangle {
                                implicitWidth: 68
                                implicitHeight: 68
                                radius: Md3.shapeLarge
                                color: Md3.surfaceContainerHighest
                                clip: true

                                Image {
                                    anchors.fill: parent
                                    anchors.margins: 5
                                    source: "image://spikyicon/key/" + encodeURIComponent(root.iconKey)
                                            + "?r=" + launcher.iconRevision
                                    sourceSize: Qt.size(136, 136)
                                    fillMode: Image.PreserveAspectFit
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Instance icon")
                                    color: Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.titleSmall
                                    font.weight: Font.DemiBold
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: root.iconKey
                                    color: Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodySmall
                                    elide: Text.ElideRight
                                }

                                Md3Button {
                                    text: qsTr("Change icon")
                                    icon: "palette"
                                    variant: "tonal"
                                    onClicked: copyIconPicker.openFor("", root.iconKey)
                                }
                            }
                        }

                        Md3TextField {
                            id: nameField
                            Layout.fillWidth: true
                            label: qsTr("Instance name")
                            leadingIcon: "edit"
                            containerColor: Md3.surfaceContainer
                            maximumLength: 64
                            onAccepted: root.submit()
                        }

                        Md3TextField {
                            id: groupField
                            Layout.fillWidth: true
                            label: qsTr("Group")
                            leadingIcon: "folder"
                            trailingIcon: "expand_more"
                            containerColor: Md3.surfaceContainer
                            placeholderText: qsTr("No group")
                            onEdited: root.group = text
                            onTrailingClicked: groupMenu.openAnchored(groupField)
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.leftMargin: 24
                        Layout.rightMargin: 24
                        Layout.preferredHeight: 1
                        color: Md3.outlineVariant
                    }

                    // Content selection
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.leftMargin: 24
                        Layout.rightMargin: 24
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Copy contents")
                                    color: Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.titleMedium
                                    font.weight: Font.DemiBold
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Choose which game data should be included in the copy.")
                                    color: Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodySmall
                                    wrapMode: Text.Wrap
                                }
                            }

                            Md3Switch {
                                checked: root.allContentSelected
                                accessibleName: qsTr("Select all content")
                                onToggled: (checked) => root.setAllContent(checked)
                            }
                        }

                        SettingRow {
                            Layout.fillWidth: true
                            title: qsTr("Saves")
                            Md3Switch {
                                checked: root.copySaves
                                accessibleName: qsTr("Copy saves")
                                onToggled: (checked) => root.copySaves = checked
                            }
                        }

                        SettingRow {
                            Layout.fillWidth: true
                            title: qsTr("Playtime")
                            Md3Switch {
                                checked: root.keepPlaytime
                                accessibleName: qsTr("Keep playtime")
                                onToggled: (checked) => root.keepPlaytime = checked
                            }
                        }

                        SettingRow {
                            Layout.fillWidth: true
                            title: qsTr("Game options")
                            Md3Switch {
                                checked: root.copyGameOptions
                                accessibleName: qsTr("Copy game options")
                                onToggled: (checked) => root.copyGameOptions = checked
                            }
                        }

                        SettingRow {
                            Layout.fillWidth: true
                            title: qsTr("Resource packs")
                            Md3Switch {
                                checked: root.copyResourcePacks
                                accessibleName: qsTr("Copy resource packs")
                                onToggled: (checked) => root.copyResourcePacks = checked
                            }
                        }

                        SettingRow {
                            Layout.fillWidth: true
                            title: qsTr("Shader packs")
                            Md3Switch {
                                checked: root.copyShaderPacks
                                accessibleName: qsTr("Copy shader packs")
                                onToggled: (checked) => root.copyShaderPacks = checked
                            }
                        }

                        SettingRow {
                            Layout.fillWidth: true
                            title: qsTr("Servers")
                            Md3Switch {
                                checked: root.copyServers
                                accessibleName: qsTr("Copy servers")
                                onToggled: (checked) => root.copyServers = checked
                            }
                        }

                        SettingRow {
                            Layout.fillWidth: true
                            title: qsTr("Mods and config")
                            Md3Switch {
                                checked: root.copyMods
                                accessibleName: qsTr("Copy mods and config")
                                onToggled: (checked) => root.copyMods = checked
                            }
                        }

                        SettingRow {
                            Layout.fillWidth: true
                            title: qsTr("Screenshots")
                            Md3Switch {
                                checked: root.copyScreenshots
                                accessibleName: qsTr("Copy screenshots")
                                onToggled: (checked) => root.copyScreenshots = checked
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.leftMargin: 24
                        Layout.rightMargin: 24
                        Layout.preferredHeight: 1
                        color: Md3.outlineVariant
                    }

                    // Storage options
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.leftMargin: 24
                        Layout.rightMargin: 24
                        Layout.bottomMargin: 16
                        spacing: 4

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Storage mode")
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.titleMedium
                            font.weight: Font.DemiBold
                        }

                        Text {
                            Layout.fillWidth: true
                            text: root.filesystem.length > 0
                                  ? qsTr("Filesystem: %1").arg(root.filesystem)
                                  : qsTr("Copy files normally or link them to save disk space.")
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            wrapMode: Text.Wrap
                        }

                        SettingRow {
                            Layout.fillWidth: true
                            title: qsTr("Use reflinks")
                            description: root.canClone
                                         ? (root.filesystem.length > 0
                                            ? qsTr("Reflinks are supported on %1.").arg(root.filesystem)
                                            : qsTr("Reflinks are supported on this filesystem."))
                                         : (root.filesystem.length > 0
                                            ? qsTr("Reflinks are not supported on %1.").arg(root.filesystem)
                                            : qsTr("Reflinks are not supported on this filesystem."))
                            Md3Switch {
                                checked: root.useClone
                                enabled: root.canClone
                                accessibleName: qsTr("Use reflinks")
                                onToggled: (checked) => {
                                    root.useClone = checked;
                                    if (checked) {
                                        root.useSymLinks = false;
                                        root.useHardLinks = false;
                                    }
                                }
                            }
                        }

                        SettingRow {
                            Layout.fillWidth: true
                            title: qsTr("Symbolic links")
                            description: qsTr("Link files instead of copying them.")
                            Md3Switch {
                                checked: root.useSymLinks
                                enabled: root.canLink && !root.useClone
                                accessibleName: qsTr("Use symbolic links")
                                onToggled: (checked) => {
                                    root.useSymLinks = checked;
                                    if (checked)
                                        root.useHardLinks = false;
                                }
                            }
                        }

                        SettingRow {
                            Layout.fillWidth: true
                            title: qsTr("Hard links")
                            description: qsTr("Share file data on the same filesystem.")
                            Md3Switch {
                                checked: root.useHardLinks
                                enabled: root.canLink && !root.useClone && !root.useSymLinks
                                accessibleName: qsTr("Use hard links")
                                onToggled: (checked) => {
                                    root.useHardLinks = checked;
                                    if (checked)
                                        root.useSymLinks = false;
                                }
                            }
                        }

                        SettingRow {
                            Layout.fillWidth: true
                            title: qsTr("Link recursively")
                            Md3Switch {
                                checked: root.linkRecursively
                                enabled: root.canLink && root.useSymLinks && !root.useHardLinks
                                accessibleName: qsTr("Link recursively")
                                onToggled: (checked) => root.linkRecursively = checked
                            }
                        }

                        SettingRow {
                            Layout.fillWidth: true
                            title: qsTr("Don't link saves")
                            Md3Switch {
                                checked: root.dontLinkSaves
                                enabled: root.canLink && root.linksInUse
                                accessibleName: qsTr("Don't link saves")
                                onToggled: (checked) => root.dontLinkSaves = checked
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: Md3.outlineVariant
            }

            // ---- Footer ----------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.rightMargin: 16
                Layout.topMargin: 12
                Layout.bottomMargin: 14
                spacing: 8

                Item { Layout.fillWidth: true }

                Md3Button {
                    text: qsTr("Cancel")
                    variant: "text"
                    onClicked: root.close()
                }

                Md3Button {
                    text: qsTr("Copy")
                    icon: "content_copy"
                    enabled: nameField.text.trim().length > 0
                    onClicked: root.submit()
                }
            }
        }
    }

    // ---- Nested icon picker ------------------------------------------------
    IconPickerDialog {
        id: copyIconPicker
        objectName: "copyIconPickerDialog"
        onIconAccepted: (key) => root.iconKey = key
    }

    Md3Menu {
        id: groupMenu
        items: [{ text: qsTr("No group"), icon: "block" }].concat(
                   launcher.groups.map(function (g) {
                       return { text: g, icon: "folder" };
                   }))
        onTriggered: function (index) {
            root.setGroup(index === 0 ? "" : launcher.groups[index - 1]);
        }
    }
}
