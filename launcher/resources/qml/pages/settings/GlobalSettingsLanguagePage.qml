import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../components"

Flickable {
    id: page

    readonly property var s: globalSettings.settings
    property string filterText: ""
    readonly property string selectedCode: {
        const configured = String(page.s.Language || "");
        return configured.length > 0 ? configured : globalSettings.systemLanguage;
    }

    readonly property var filteredLanguages: {
        const list = globalSettings.languages;
        const query = page.filterText.trim().toLowerCase();
        if (query.length === 0)
            return list;
        const out = [];
        for (let i = 0; i < list.length; ++i) {
            const item = list[i];
            if (String(item.name).toLowerCase().indexOf(query) !== -1 ||
                String(item.code).toLowerCase().indexOf(query) !== -1)
                out.push(item);
        }
        return out;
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
            icon: "language"
            title: qsTr("Language")
            description: qsTr("Choose the language used by the launcher interface")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Use system regional standards")
                description: qsTr("Format numbers, dates and measurements according to your operating system")

                Md3Switch {
                    checked: page.s.UseSystemLocale
                    accessibleName: qsTr("Use system regional standards")
                    onToggled: globalSettings.setValue("UseSystemLocale", checked)
                }
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("Some interface text may update after restarting the launcher.")
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
                wrapMode: Text.Wrap
            }

            SearchField {
                Layout.fillWidth: true
                placeholder: qsTr("Search languages")
                onTextChanged: page.filterText = text
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(420, Math.max(96, page.filteredLanguages.length * 50 + 8))
                radius: Md3.shapeMedium
                color: Md3.surfaceContainerLow
                border.width: 1
                border.color: Md3.outlineVariant
                clip: true

                ListView {
                    id: languageList
                    anchors.fill: parent
                    anchors.margins: 4
                    clip: true
                    model: page.filteredLanguages
                    spacing: 2
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                    delegate: Item {
                        id: languageDelegate
                        required property var modelData
                        required property int index

                        readonly property bool selected: page.selectedCode === modelData.code
                        readonly property bool isSystemLanguage: modelData.code === globalSettings.systemLanguage

                        width: languageList.width
                        height: 48

                        activeFocusOnTab: true
                        Accessible.role: Accessible.RadioButton
                        Accessible.name: modelData.name
                        Accessible.description: isSystemLanguage ? qsTr("System language") : ""
                        Accessible.focusable: true
                        Accessible.checked: selected
                        Accessible.onPressAction: globalSettings.setValue("Language", languageDelegate.modelData.code)
                        Keys.onReturnPressed: globalSettings.setValue("Language", languageDelegate.modelData.code)
                        Keys.onEnterPressed: globalSettings.setValue("Language", languageDelegate.modelData.code)
                        Keys.onSpacePressed: globalSettings.setValue("Language", languageDelegate.modelData.code)
                        onActiveFocusChanged: {
                            if (activeFocus)
                                languageList.positionViewAtIndex(index, ListView.Contain);
                        }

                        Rectangle {
                            anchors.fill: parent
                            radius: Md3.shapeSmall
                            color: languageDelegate.selected
                                   ? Md3.secondaryContainer
                                   : (languageHover.hovered
                                      ? Qt.rgba(Md3.onSurface.r, Md3.onSurface.g, Md3.onSurface.b, 0.08)
                                      : "transparent")

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 16
                                anchors.rightMargin: 16
                                spacing: 12

                                Text {
                                    Layout.fillWidth: true
                                    text: languageDelegate.modelData.name
                                    color: languageDelegate.selected ? Md3.onSecondaryContainer : Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodyLarge
                                    font.weight: languageDelegate.selected ? Font.DemiBold : Font.Normal
                                    elide: Text.ElideRight
                                }

                                Text {
                                    visible: languageDelegate.isSystemLanguage
                                    text: qsTr("System")
                                    color: languageDelegate.selected ? Md3.onSecondaryContainer : Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.labelSmall
                                    font.weight: Font.Medium
                                }

                                Text {
                                    text: languageDelegate.modelData.code
                                    color: languageDelegate.selected ? Md3.onSecondaryContainer : Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.labelSmall
                                }

                                Md3Icon {
                                    visible: languageDelegate.selected
                                    name: "check"
                                    size: 20
                                    color: Md3.onSecondaryContainer
                                }
                            }
                        }

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: -2
                            radius: Md3.shapeSmall + 2
                            color: "transparent"
                            visible: languageDelegate.activeFocus
                            border.width: 2
                            border.color: Md3.primary
                        }

                        HoverHandler { id: languageHover }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                languageDelegate.forceActiveFocus();
                                globalSettings.setValue("Language", languageDelegate.modelData.code);
                            }
                        }
                    }
                }

                Text {
                    anchors.centerIn: parent
                    visible: page.filteredLanguages.length === 0
                    text: qsTr("No languages match your search")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyMedium
                }
            }
        }

        Item {
            Layout.fillWidth: true
            implicitHeight: 8
        }
    }
}
