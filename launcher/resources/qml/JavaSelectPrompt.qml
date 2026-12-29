import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"

/*!
    Material 3 dialog listing the Java installations detected on the system
    so the user can pick the executable used for launching.
*/
Rectangle {
    id: root

    color: Md3.surface

    property string searchText: ""
    readonly property bool canSelect: !javaSelect.detecting && javaSelect.confirmEnabled
                                      && filtered.some(item => item.index === javaSelect.selectedIndex)

    readonly property var filtered: {
        const items = javaSelect.installations;
        const needle = root.searchText.trim().toLowerCase();
        if (needle.length === 0)
            return items;
        const out = [];
        for (let i = 0; i < items.length; ++i) {
            const item = items[i];
            const hay = ((item.label || "") + " " + (item.version || "") + " "
                         + (item.arch || "") + " " + (item.path || "")).toLowerCase();
            if (hay.indexOf(needle) !== -1)
                out.push(item);
        }
        return out;
    }

    Shortcut {
        sequences: ["Esc"]
        onActivated: javaSelect.cancel()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14

        // ---- Header -----------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Rectangle {
                width: 44
                height: 44
                radius: 22
                color: Md3.secondaryContainer

                Md3Icon {
                    anchors.centerIn: parent
                    name: "memory"
                    size: 22
                    color: Md3.onSecondaryContainer
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    Layout.fillWidth: true
                    text: javaSelect.title
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.headlineSmall
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }

                Text {
                    Layout.fillWidth: true
                    text: javaSelect.statusText.length > 0 ? javaSelect.statusText
                          : javaSelect.installations.length === 1
                            ? qsTr("1 Java installation detected")
                            : qsTr("%1 Java installations detected").arg(javaSelect.installations.length)
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    elide: Text.ElideRight
                }
            }

            Md3Button {
                text: qsTr("Refresh")
                icon: "refresh"
                variant: "outlined"
                enabled: !javaSelect.detecting
                onClicked: javaSelect.refresh()
            }
        }

        Md3Progress {
            Layout.fillWidth: true
            visible: javaSelect.detecting
            value: -1
            thickness: 3
        }

        SearchField {
            Layout.fillWidth: true
            visible: !javaSelect.detecting && javaSelect.installations.length > 0
            placeholder: qsTr("Search Java installations")
            onTextChanged: root.searchText = text
        }

        // ---- Error banner -----------------------------------------------
        Rectangle {
            Layout.fillWidth: true
            visible: javaSelect.errorText.length > 0
            implicitHeight: errorRow.implicitHeight + 20
            radius: Md3.shapeSmall
            color: Md3.errorContainer

            RowLayout {
                id: errorRow
                anchors.fill: parent
                anchors.margins: 10
                spacing: 10

                Md3Icon {
                    name: "error"
                    size: 20
                    color: Md3.onErrorContainer
                }

                Text {
                    Layout.fillWidth: true
                    text: javaSelect.errorText
                    color: Md3.onErrorContainer
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    wrapMode: Text.Wrap
                }

                Md3Button {
                    text: qsTr("Retry")
                    variant: "text"
                    enabled: !javaSelect.detecting
                    onClicked: javaSelect.refresh()
                }
            }
        }

        // ---- Installation list ------------------------------------------
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 200
            clip: true

            ListView {
                id: listView
                anchors.fill: parent
                visible: root.filtered.length > 0
                clip: true
                spacing: 8
                boundsBehavior: Flickable.StopAtBounds
                model: root.filtered
                enabled: !javaSelect.detecting
                activeFocusOnTab: true
                currentIndex: -1
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                function syncSelection() {
                    const items = root.filtered || [];
                    for (let i = 0; i < items.length; ++i) {
                        if (items[i].index === javaSelect.selectedIndex) {
                            if (currentIndex !== i)
                                currentIndex = i;
                            return;
                        }
                    }
                    if (items.length > 0 && (currentIndex < 0 || currentIndex >= items.length))
                        currentIndex = 0;
                    else if (items.length === 0)
                        currentIndex = -1;
                }

                onCountChanged: syncSelection()
                onModelChanged: syncSelection()
                onActiveFocusChanged: if (activeFocus) syncSelection()
                onCurrentIndexChanged: {
                    if (!activeFocus)
                        return;
                    const items = root.filtered || [];
                    if (currentIndex >= 0 && currentIndex < items.length)
                        javaSelect.select(items[currentIndex].index);
                }
                Keys.onUpPressed: (event) => {
                    if (currentIndex > 0) currentIndex -= 1;
                    event.accepted = true;
                }
                Keys.onDownPressed: (event) => {
                    if (currentIndex < count - 1) currentIndex += 1;
                    event.accepted = true;
                }
                Keys.onReturnPressed: (event) => {
                    if (currentIndex >= 0 && currentIndex < root.filtered.length) {
                        javaSelect.select(root.filtered[currentIndex].index);
                        javaSelect.confirm();
                    }
                    event.accepted = true;
                }
                Keys.onEnterPressed: (event) => {
                    if (currentIndex >= 0 && currentIndex < root.filtered.length) {
                        javaSelect.select(root.filtered[currentIndex].index);
                        javaSelect.confirm();
                    }
                    event.accepted = true;
                }

                delegate: Rectangle {
                    id: javaRow
                    required property var modelData
                    required property int index

                    readonly property bool selected: javaSelect.selectedIndex === modelData.index
                    readonly property bool focused: listView.activeFocus && listView.currentIndex === index

                    width: listView.width
                    height: 66
                    radius: Md3.shapeMedium
                    color: selected ? Md3.secondaryContainer
                                   : (rowMouse.containsMouse ? Md3.surfaceContainerHighest : Md3.surfaceContainerLow)
                    border.width: focused ? 2 : (selected ? 0 : 1)
                    border.color: focused ? Md3.primary : Md3.outlineVariant

                    Behavior on color { ColorAnimation { duration: 120 } }

                    Accessible.role: Accessible.RadioButton
                    Accessible.name: modelData.label || ""
                    Accessible.description: modelData.path || ""
                    Accessible.checked: selected
                    Accessible.focusable: true
                    Accessible.onPressAction: {
                        listView.forceActiveFocus();
                        listView.currentIndex = javaRow.index;
                        javaSelect.select(javaRow.modelData.index);
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 14
                        anchors.rightMargin: 14
                        spacing: 12

                        Md3Icon {
                            name: javaRow.selected ? "check_circle" : "memory"
                            size: 22
                            color: javaRow.selected ? Md3.onSecondaryContainer : Md3.onSurfaceVariant
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                Text {
                                    Layout.fillWidth: true
                                    text: javaRow.modelData.label || ""
                                    color: javaRow.selected ? Md3.onSecondaryContainer : Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodyLarge
                                    font.weight: Font.Medium
                                    elide: Text.ElideRight
                                }

                                Rectangle {
                                    visible: javaRow.modelData.is64bit !== true
                                    implicitWidth: badgeText.implicitWidth + 14
                                    implicitHeight: 22
                                    radius: Md3.shapeExtraSmall
                                    color: javaRow.selected ? Md3.errorContainer : Md3.surfaceContainerHighest

                                    Text {
                                        id: badgeText
                                        anchors.centerIn: parent
                                        text: qsTr("32-bit")
                                        color: javaRow.selected ? Md3.onErrorContainer : Md3.onSurfaceVariant
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.labelSmall
                                        font.weight: Font.Medium
                                    }
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: javaRow.modelData.path || ""
                                color: javaRow.selected ? Md3.onSecondaryContainer : Md3.onSurfaceVariant
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.bodySmall
                                elide: Text.ElideMiddle
                            }
                        }
                    }

                    MouseArea {
                        id: rowMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            listView.forceActiveFocus();
                            listView.currentIndex = javaRow.index;
                            javaSelect.select(javaRow.modelData.index);
                        }
                        onDoubleClicked: {
                            javaSelect.select(javaRow.modelData.index);
                            javaSelect.confirm();
                        }
                    }
                }
            }

            ColumnLayout {
                anchors.centerIn: parent
                visible: !javaSelect.detecting && javaSelect.errorText.length === 0
                         && root.filtered.length === 0
                spacing: 10

                Md3Icon {
                    Layout.alignment: Qt.AlignHCenter
                    name: "search_off"
                    size: 40
                    color: Md3.onSurfaceVariant
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: root.searchText.trim().length > 0
                          ? qsTr("No Java installations match your search.")
                          : qsTr("No Java installations were found.\nInstall a runtime or press Refresh to scan again.")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyMedium
                    wrapMode: Text.Wrap
                }
            }
        }

        // ---- Actions ----------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                Layout.fillWidth: true
                visible: root.filtered.length > 0 && root.filtered.length !== javaSelect.installations.length
                text: qsTr("%1 of %2 shown").arg(root.filtered.length).arg(javaSelect.installations.length)
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.labelMedium
                elide: Text.ElideRight
            }

            Item {
                Layout.fillWidth: true
            }

            Md3Button {
                text: qsTr("Cancel")
                variant: "text"
                onClicked: javaSelect.cancel()
            }

            Md3Button {
                text: qsTr("Select")
                icon: "check"
                enabled: root.canSelect
                onClicked: javaSelect.confirm()
            }
        }
    }
}
