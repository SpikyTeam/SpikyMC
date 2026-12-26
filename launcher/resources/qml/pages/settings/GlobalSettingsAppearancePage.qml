import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../components"

Flickable {
    id: page

    readonly property var s: globalSettings.settings
    readonly property var accents: [
        { value: "#52a535", label: qsTr("Spiky green") },
        { value: "#009688", label: qsTr("Teal") },
        { value: "#1687e0", label: qsTr("Blue") },
        { value: "#5865f2", label: qsTr("Indigo") },
        { value: "#9959dc", label: qsTr("Violet") },
        { value: "#df548b", label: qsTr("Rose") },
        { value: "#dc5041", label: qsTr("Coral") },
        { value: "#e58620", label: qsTr("Amber") },
        { value: "#888888", label: qsTr("Graphite") }
    ]
    readonly property var corners: [0, 50, 100, 150]
    readonly property bool adaptive: s.ThemeAccent === "system"
    readonly property string accentHex: adaptive ? String(Md3.systemAccent) : (s.ThemeAccent || "#52a535")

    function change(key, value) {
        globalSettings.setValue(key, value);
        const draft = globalSettings.settings;
        Md3.configure(draft.ThemeMode, draft.ThemeAccent, draft.ThemeRounding, draft.ThemeNeutral, draft.ThemeFont);
    }

    function resetStyle() {
        globalSettings.setValue("ThemeMode", "system");
        globalSettings.setValue("ThemeAccent", "#52a535");
        globalSettings.setValue("ThemeNeutral", false);
        globalSettings.setValue("ThemeFont", "");
        change("ThemeRounding", 100);
    }

    readonly property var themeModes: [
        { value: "system", label: qsTr("System"), icon: "brightness_auto",
          description: qsTr("Match the system colour scheme") },
        { value: "light", label: qsTr("Light"), icon: "light_mode",
          description: qsTr("Always use the light theme") },
        { value: "dark", label: qsTr("Dark"), icon: "dark_mode",
          description: qsTr("Always use the dark theme") }
    ]

    function indexOfId(list, id) {
        for (let i = 0; i < list.length; ++i) {
            if (list[i].id === id)
                return i;
        }
        return 0;
    }

    contentWidth: width
    contentHeight: content.implicitHeight + 32
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

    ColumnLayout {
        id: content
        x: Math.max(16, (page.width - 860) / 2)
        y: 16
        width: Math.min(860, page.width - 32)
        spacing: 16

        SettingsCard {
            Layout.fillWidth: true
            icon: "dark_mode"
            title: qsTr("Theme mode")
            description: qsTr("Choose how the interface follows light and dark mode")

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Repeater {
                    model: page.themeModes

                    delegate: Rectangle {
                        id: modeCard
                        required property var modelData

                        readonly property bool selected: page.s.ThemeMode === modelData.value

                        Layout.fillWidth: true
                        Layout.minimumHeight: 136
                        radius: Md3.shapeMedium
                        color: modeCard.selected ? Md3.primaryContainer
                                                 : (modeHover.hovered
                                                    ? Md3.surfaceContainerHigh
                                                    : Md3.surfaceContainerLow)
                        border.width: modeCard.selected ? 2 : 1
                        border.color: modeCard.selected ? Md3.primary : Md3.outlineVariant
                        activeFocusOnTab: true
                        Accessible.role: Accessible.RadioButton
                        Accessible.name: modelData.label
                        Accessible.description: modelData.description
                        Accessible.checked: modeCard.selected
                        Accessible.onPressAction: page.change("ThemeMode", modeCard.modelData.value)
                        Keys.onReturnPressed: page.change("ThemeMode", modeCard.modelData.value)
                        Keys.onEnterPressed: page.change("ThemeMode", modeCard.modelData.value)
                        Keys.onSpacePressed: page.change("ThemeMode", modeCard.modelData.value)

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 16
                            spacing: 6

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                Md3Icon {
                                    name: modeCard.modelData.icon
                                    size: 24
                                    color: modeCard.selected ? Md3.onPrimaryContainer : Md3.onSurface
                                }

                                Item { Layout.fillWidth: true }

                                Md3Icon {
                                    visible: modeCard.selected
                                    name: "check_circle"
                                    size: 20
                                    color: Md3.primary
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: modeCard.modelData.label
                                color: modeCard.selected ? Md3.onPrimaryContainer : Md3.onSurface
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.titleMedium
                                font.weight: Font.DemiBold
                            }

                            Text {
                                Layout.fillWidth: true
                                text: modeCard.modelData.description
                                color: modeCard.selected ? Md3.onPrimaryContainer : Md3.onSurfaceVariant
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.bodySmall
                                wrapMode: Text.Wrap
                            }
                        }

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: -4
                            radius: Md3.shapeMedium + 4
                            color: "transparent"
                            visible: modeCard.activeFocus
                            border.width: 2
                            border.color: Md3.primary
                        }

                        HoverHandler { id: modeHover }

                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                modeCard.forceActiveFocus();
                                page.change("ThemeMode", modeCard.modelData.value);
                            }
                        }
                    }
                }
            }
        }

        SettingsCard {
            Layout.fillWidth: true
            icon: "palette"
            title: qsTr("Launcher colour")
            description: qsTr("Preview a colour now. Save to apply it to all windows.")

            Flow {
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                spacing: 10
                Repeater {
                    model: page.accents
                    delegate: AbstractButton {
                        id: swatch
                        required property var modelData
                        readonly property bool selected: page.s.ThemeAccent === modelData.value
                        width: 46
                        height: 46
                        padding: 5
                        hoverEnabled: true
                        activeFocusOnTab: true
                        Accessible.name: modelData.label
                        Accessible.role: Accessible.RadioButton
                        Accessible.focusable: true
                        Accessible.checked: selected
                        Accessible.onPressAction: {
                            swatch.forceActiveFocus();
                            page.change("ThemeAccent", swatch.modelData.value);
                        }
                        ToolTip.visible: hovered || visualFocus
                        ToolTip.text: modelData.label
                        onClicked: {
                            swatch.forceActiveFocus();
                            page.change("ThemeAccent", modelData.value);
                        }
                        background: Rectangle {
                            radius: width / 2
                            color: "transparent"
                            border.width: swatch.selected || swatch.visualFocus ? 2 : swatch.hovered ? 1 : 0
                            border.color: Md3.primary
                        }
                        contentItem: Rectangle {
                            radius: width / 2
                            color: swatch.modelData.value
                            Md3Icon {
                                anchors.centerIn: parent
                                visible: swatch.selected
                                name: "check"
                                color: parent.color.hslLightness > 0.55 || parent.color.g > 0.58 ? "#101410" : "white"
                                size: 22
                            }
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Rectangle {
                    implicitWidth: 36
                    implicitHeight: 36
                    radius: 18
                    color: page.accentHex
                    border.color: Md3.outline
                }
                Md3TextField {
                    id: hex
                    Layout.fillWidth: true
                    Layout.maximumWidth: 200
                    label: qsTr("Custom colour")
                    containerColor: Md3.surfaceContainerLow
                    maximumLength: 7
                    text: page.accentHex
                    error: !/^#?[0-9a-f]{6}$/i.test(text)
                    helperText: error ? qsTr("Use #RRGGBB") : ""
                    onEdited: {
                        if (/^#?[0-9a-f]{6}$/i.test(text))
                            page.change("ThemeAccent", "#" + text.replace("#", "").toLowerCase());
                    }
                    onEditingFinished: {
                        text = page.accentHex;
                    }
                }
                Connections {
                    target: page
                    function onAccentHexChanged() {
                        if (!hex.inputActiveFocus)
                            hex.text = page.accentHex;
                    }
                }
                Item { Layout.fillWidth: true }
                Md3Chip {
                    text: qsTr("Adaptive")
                    icon: "palette"
                    selected: page.adaptive
                    onClicked: page.change("ThemeAccent", page.adaptive ? page.accentHex : "system")
                }
            }

            Text {
                Layout.fillWidth: true
                text: page.adaptive
                      ? qsTr("Following the desktop accent colour: %1").arg(String(Md3.systemAccent))
                      : qsTr("Adaptive uses the accent colour provided by your desktop, when available. Linux desktops report it through the system portal.")
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
                color: Md3.onSurfaceVariant
                wrapMode: Text.Wrap
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Neutral backgrounds")
                description: qsTr("Keep the accent on controls without tinting the background")
                Md3Switch {
                    accessibleName: qsTr("Neutral backgrounds")
                    checked: page.s.ThemeNeutral
                    onToggled: value => page.change("ThemeNeutral", value)
                }
            }
        }

        SettingsCard {
            Layout.fillWidth: true
            icon: "settings"
            title: qsTr("Interface style")
            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Corner style")
                description: qsTr("Shape of cards, fields and dialogs")
                Md3ComboBox {
                    width: 220
                    label: qsTr("Corners")
                    model: [qsTr("Square"), qsTr("Slightly rounded"), qsTr("Default"), qsTr("Extra rounded")]
                    syncIndexOnActivate: false
                    currentIndex: page.corners.indexOf(page.s.ThemeRounding)
                    onActivated: index => page.change("ThemeRounding", page.corners[index])
                }
            }
            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Launcher font")
                description: qsTr("Font used for menus and interface text")
                Md3ComboBox {
                    width: 220
                    label: qsTr("Font family")
                    model: [qsTr("Default")].concat(Array.from(globalSettings.fontFamilies))
                    syncIndexOnActivate: false
                    searchable: true
                    searchPlaceholder: qsTr("Search fonts")
                    emptyText: qsTr("No matching fonts")
                    currentIndex: Math.max(0, model.indexOf(page.s.ThemeFont))
                    onActivated: index => page.change("ThemeFont", index === 0 ? "" : model[index])
                }
            }
            Md3Button {
                variant: "tonal"
                text: qsTr("Reset launcher style")
                onClicked: page.resetStyle()
            }
        }

        SettingsCard {
            Layout.fillWidth: true
            icon: "palette"
            title: qsTr("Themes")
            description: qsTr("Select the icon pack and launcher theme files")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Application theme")
                description: qsTr("Widget style used by desktop controls")

                Md3ComboBox {
                    width: 260
                    label: qsTr("Application theme")
                    model: globalSettings.applicationThemes
                    textRole: "name"
                    valueRole: "id"
                    syncIndexOnActivate: false
                    currentIndex: page.indexOfId(globalSettings.applicationThemes, page.s.ApplicationTheme)
                    onActivated: (index) => globalSettings.setValue("ApplicationTheme", globalSettings.applicationThemes[index].id)
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Icon theme")
                description: qsTr("Icon set used for toolbar and launcher actions")

                Md3ComboBox {
                    width: 260
                    label: qsTr("Icon theme")
                    model: globalSettings.iconThemes
                    textRole: "name"
                    valueRole: "id"
                    syncIndexOnActivate: false
                    currentIndex: page.indexOfId(globalSettings.iconThemes, page.s.IconTheme)
                    onActivated: (index) => globalSettings.setValue("IconTheme", globalSettings.iconThemes[index].id)
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Md3Button {
                    text: qsTr("Refresh theme list")
                    icon: "refresh"
                    variant: "tonal"
                    onClicked: globalSettings.refreshOptions()
                }

                Item { Layout.fillWidth: true }
            }
        }

        SettingsCard {
            Layout.fillWidth: true
            icon: "terminal"
            title: qsTr("Console appearance")
            description: qsTr("Font used inside the launcher and game consoles")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Console font")
                description: qsTr("Monospace fonts give the cleanest log output")

                Md3ComboBox {
                    width: 260
                    label: qsTr("Font family")
                    model: globalSettings.fontFamilies
                    syncIndexOnActivate: false
                    searchable: true
                    searchPlaceholder: qsTr("Search fonts")
                    emptyText: qsTr("No matching fonts")
                    currentIndex: Math.max(0, globalSettings.fontFamilies.indexOf(page.s.ConsoleFont))
                    onActivated: (index) => globalSettings.setValue("ConsoleFont", globalSettings.fontFamilies[index])
                }
            }

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Console font size")
                description: qsTr("Text size in the log view")

                Md3NumberField {
                    width: 150
                    value: page.s.ConsoleFontSize
                    from: 6
                    to: 32
                    label: qsTr("Points")
                    onValueEdited: (value) => globalSettings.setValue("ConsoleFontSize", value)
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 72
                radius: Md3.shapeMedium
                color: Md3.surfaceContainerLowest
                border.width: 1
                border.color: Md3.outlineVariant

                Text {
                    anchors.fill: parent
                    anchors.margins: 16
                    text: qsTr("[INFO] Console preview — The quick brown fox jumps over the lazy dog.")
                    color: Md3.onSurface
                    font.family: page.s.ConsoleFont
                    font.pixelSize: Math.min(28, page.s.ConsoleFontSize + 3)
                    elide: Text.ElideRight
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        Item {
            Layout.fillWidth: true
            implicitHeight: 8
        }
    }
}
