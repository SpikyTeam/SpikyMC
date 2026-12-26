import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"

/*!
    Material 3 dialog for browsing available Java runtimes from the meta
    providers, picking a build and downloading it into the managed Java folder.
*/
Rectangle {
    id: root

    color: Md3.surface

    property string searchText: ""
    readonly property bool selectionVisible: filteredVersions.some(item => item.index === javaInstall.versionIndex)

    onFilteredVersionsChanged: {
        if (filteredVersions.length && !filteredVersions.some(item => item.index === javaInstall.versionIndex))
            javaInstall.selectVersion(filteredVersions[0].index);
    }

    readonly property var filteredVersions: {
        const items = javaInstall.versions;
        const needle = root.searchText.trim().toLowerCase();
        if (needle.length === 0)
            return items;
        const out = [];
        for (let i = 0; i < items.length; ++i) {
            const item = items[i];
            const hay = ((item.name || "") + " " + (item.version || "") + " "
                         + (item.packageType || "") + " " + (item.runtimeOS || "")).toLowerCase();
            if (hay.indexOf(needle) !== -1)
                out.push(item);
        }
        return out;
    }

    Shortcut {
        sequences: ["Esc"]
        onActivated: javaInstall.cancel()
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
                    name: "download"
                    size: 22
                    color: Md3.onSecondaryContainer
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Install Java")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.headlineSmall
                    font.weight: Font.DemiBold
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Choose a provider and a build to download into the launcher")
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
                enabled: !javaInstall.busy && !javaInstall.loadingList
                onClicked: javaInstall.refresh()
            }
        }

        // ---- Providers --------------------------------------------------
        Flow {
            Layout.fillWidth: true
            Layout.preferredHeight: implicitHeight
            spacing: 8

            Repeater {
                model: javaInstall.providers

                delegate: Md3Chip {
                    id: providerChip
                    required property int index
                    required property var modelData

                    text: providerChip.modelData.label || ""
                    icon: providerChip.modelData.icon || ""
                    selected: javaInstall.providerIndex === providerChip.index
                    enabled: !javaInstall.busy

                    onClicked: javaInstall.selectProvider(providerChip.index)
                }
            }
        }

        // ---- Search and filter ------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            SearchField {
                Layout.fillWidth: true
                placeholder: qsTr("Search Java builds")
                enabled: !javaInstall.busy && !javaInstall.loadingList
                onTextChanged: root.searchText = text
            }

            Md3Chip {
                text: qsTr("Recommended only")
                icon: "star"
                selected: javaInstall.recommendedOnly
                enabled: !javaInstall.busy
                onClicked: javaInstall.setRecommendedOnly(!javaInstall.recommendedOnly)
            }
        }

        Md3Progress {
            Layout.fillWidth: true
            visible: !javaInstall.busy
                     && (javaInstall.loadingList || javaInstall.loadingVersions)
            value: -1
            thickness: 3
        }

        // ---- Error banner -----------------------------------------------
        Rectangle {
            Layout.fillWidth: true
            visible: javaInstall.errorText.length > 0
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
                    text: javaInstall.errorText
                    color: Md3.onErrorContainer
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    wrapMode: Text.Wrap
                }
            }
        }

        // ---- Major / build selectors ------------------------------------
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16

            // Left: Java major versions
            Rectangle {
                Layout.preferredWidth: 220
                Layout.fillHeight: true
                radius: Md3.shapeLarge
                color: Md3.surfaceContainerLow
                border.width: 1
                border.color: Md3.outlineVariant

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 10

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Java version")
                        color: Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.titleSmall
                        font.weight: Font.DemiBold
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        ListView {
                            id: majorList
                            anchors.fill: parent
                            visible: javaInstall.majorVersions.length > 0
                            clip: true
                            spacing: 6
                            boundsBehavior: Flickable.StopAtBounds
                            model: javaInstall.majorVersions
                            enabled: !javaInstall.busy && !javaInstall.loadingList
                            activeFocusOnTab: true
                            currentIndex: -1
                            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                            function syncSelection() {
                                const items = javaInstall.majorVersions || [];
                                for (let i = 0; i < items.length; ++i) {
                                    if (items[i].index === javaInstall.majorIndex) {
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
                                const items = javaInstall.majorVersions || [];
                                if (currentIndex >= 0 && currentIndex < items.length)
                                    javaInstall.selectMajor(items[currentIndex].index);
                            }
                            Keys.onUpPressed: (event) => {
                                if (currentIndex > 0) currentIndex -= 1;
                                event.accepted = true;
                            }
                            Keys.onDownPressed: (event) => {
                                if (currentIndex < count - 1) currentIndex += 1;
                                event.accepted = true;
                            }

                            delegate: Rectangle {
                                id: majorRow
                                required property var modelData
                                required property int index

                                readonly property bool selected: javaInstall.majorIndex === modelData.index
                                readonly property bool focused: majorList.activeFocus
                                                                 && majorList.currentIndex === index

                                width: majorList.width
                                height: 44
                                radius: Md3.shapeSmall
                                color: selected ? Md3.secondaryContainer
                                               : (majorMouse.containsMouse ? Md3.surfaceContainerHighest : "transparent")
                                border.width: focused ? 2 : (selected ? 0 : 1)
                                border.color: focused ? Md3.primary : Md3.outlineVariant

                                Behavior on color { ColorAnimation { duration: 120 } }

                                Accessible.role: Accessible.RadioButton
                                Accessible.name: modelData.label || ""
                                Accessible.description: modelData.recommended === true ? qsTr("Recommended") : ""
                                Accessible.checked: selected
                                Accessible.focusable: true
                                Accessible.onPressAction: {
                                    majorList.forceActiveFocus();
                                    majorList.currentIndex = majorRow.index;
                                    javaInstall.selectMajor(majorRow.modelData.index);
                                }

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    spacing: 8

                                    Md3Icon {
                                        name: majorRow.selected ? "check_circle" : "memory"
                                        size: 18
                                        color: majorRow.selected ? Md3.onSecondaryContainer : Md3.onSurfaceVariant
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: majorRow.modelData.label || ""
                                        color: majorRow.selected ? Md3.onSecondaryContainer : Md3.onSurface
                                        font.family: Md3.fontFamily
                                        font.pixelSize: Md3.bodyMedium
                                        font.weight: majorRow.selected ? Font.DemiBold : Font.Normal
                                        elide: Text.ElideRight
                                    }

                                    Md3Icon {
                                        visible: majorRow.modelData.recommended === true
                                        name: "star"
                                        size: 16
                                        color: majorRow.selected ? Md3.onSecondaryContainer : Md3.primary
                                    }
                                }

                                MouseArea {
                                    id: majorMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        majorList.forceActiveFocus();
                                        majorList.currentIndex = majorRow.index;
                                        javaInstall.selectMajor(majorRow.modelData.index);
                                    }
                                }
                            }
                        }

                        Text {
                            anchors.centerIn: parent
                            width: parent.width
                            visible: !javaInstall.loadingList && javaInstall.majorVersions.length === 0
                            horizontalAlignment: Text.AlignHCenter
                            text: javaInstall.recommendedOnly ? qsTr("No recommended Java versions are available for this provider.") : qsTr("No Java versions are available for this provider.")
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            wrapMode: Text.Wrap
                        }
                    }
                }
            }

            // Right: builds for the selected major
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: Md3.shapeLarge
                color: Md3.surfaceContainerLow
                border.width: 1
                border.color: Md3.outlineVariant

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Build")
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.titleSmall
                            font.weight: Font.DemiBold
                        }

                        Text {
                            visible: javaInstall.versions.length > 0
                            text: root.searchText.trim().length > 0
                                  ? qsTr("%1 of %2").arg(root.filteredVersions.length).arg(javaInstall.versions.length)
                                  : qsTr("%1 available").arg(javaInstall.versions.length)
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.labelSmall
                        }
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        ListView {
                            id: versionList
                            anchors.fill: parent
                            visible: root.filteredVersions.length > 0
                            clip: true
                            spacing: 6
                            boundsBehavior: Flickable.StopAtBounds
                            model: root.filteredVersions
                            enabled: !javaInstall.busy && !javaInstall.loadingVersions
                            activeFocusOnTab: true
                            currentIndex: -1
                            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                            function syncSelection() {
                                const items = root.filteredVersions || [];
                                for (let i = 0; i < items.length; ++i) {
                                    if (items[i].index === javaInstall.versionIndex) {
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
                                const items = root.filteredVersions || [];
                                if (currentIndex >= 0 && currentIndex < items.length)
                                    javaInstall.selectVersion(items[currentIndex].index);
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
                                if (currentIndex >= 0 && currentIndex < count)
                                    javaInstall.selectVersion(root.filteredVersions[currentIndex].index);
                                if (javaInstall.canDownload)
                                    javaInstall.startDownload();
                                event.accepted = true;
                            }
                            Keys.onEnterPressed: (event) => {
                                if (currentIndex >= 0 && currentIndex < count)
                                    javaInstall.selectVersion(root.filteredVersions[currentIndex].index);
                                if (javaInstall.canDownload)
                                    javaInstall.startDownload();
                                event.accepted = true;
                            }

                            delegate: Rectangle {
                                id: versionRow
                                required property var modelData
                                required property int index

                                readonly property bool selected: javaInstall.versionIndex === modelData.index
                                readonly property bool focused: versionList.activeFocus
                                                                 && versionList.currentIndex === index

                                width: versionList.width
                                height: 64
                                radius: Md3.shapeMedium
                                color: selected ? Md3.secondaryContainer
                                               : (versionMouse.containsMouse ? Md3.surfaceContainerHighest : Md3.surfaceContainerHigh)
                                border.width: focused ? 2 : (selected ? 0 : 1)
                                border.color: focused ? Md3.primary : Md3.outlineVariant

                                Behavior on color { ColorAnimation { duration: 120 } }

                                Accessible.role: Accessible.RadioButton
                                Accessible.name: (modelData.name || "") +
                                                 ((modelData.version || "").length > 0 ? " " + modelData.version : "")
                                Accessible.description: modelData.packageType || ""
                                Accessible.checked: selected
                                Accessible.focusable: true
                                Accessible.onPressAction: {
                                    versionList.forceActiveFocus();
                                    versionList.currentIndex = versionRow.index;
                                    javaInstall.selectVersion(versionRow.modelData.index);
                                }

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 12
                                    anchors.rightMargin: 12
                                    spacing: 10

                                    Md3Icon {
                                        name: versionRow.selected ? "check_circle" : "deployed_code"
                                        size: 20
                                        color: versionRow.selected ? Md3.onSecondaryContainer : Md3.onSurfaceVariant
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 3

                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 8

                                            Text {
                                                Layout.fillWidth: true
                                                text: versionRow.modelData.name || ""
                                                color: versionRow.selected ? Md3.onSecondaryContainer : Md3.onSurface
                                                font.family: Md3.fontFamily
                                                font.pixelSize: Md3.bodyMedium
                                                font.weight: Font.Medium
                                                elide: Text.ElideRight
                                            }

                                            Text {
                                                visible: (versionRow.modelData.version || "").length > 0
                                                text: versionRow.modelData.version || ""
                                                color: Md3.primary
                                                font.family: Md3.fontFamily
                                                font.pixelSize: Md3.labelMedium
                                                font.weight: Font.DemiBold
                                            }
                                        }

                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 8

                                            Rectangle {
                                                visible: (versionRow.modelData.packageType || "").length > 0
                                                implicitWidth: typeText.implicitWidth + 12
                                                implicitHeight: 20
                                                radius: Md3.shapeExtraSmall
                                                color: versionRow.selected ? Md3.surfaceContainerLow
                                                                          : Md3.surfaceContainerHighest

                                                Text {
                                                    id: typeText
                                                    anchors.centerIn: parent
                                                    text: versionRow.modelData.packageType || ""
                                                    color: Md3.onSurfaceVariant
                                                    font.family: Md3.fontFamily
                                                    font.pixelSize: Md3.labelSmall
                                                    font.weight: Font.Medium
                                                }
                                            }

                                            Text {
                                                Layout.fillWidth: true
                                                visible: (versionRow.modelData.releaseDate || "").length > 0
                                                text: qsTr("Released %1").arg(versionRow.modelData.releaseDate || "")
                                                color: Md3.onSurfaceVariant
                                                font.family: Md3.fontFamily
                                                font.pixelSize: Md3.labelSmall
                                                elide: Text.ElideRight
                                            }
                                        }
                                    }
                                }

                                MouseArea {
                                    id: versionMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        versionList.forceActiveFocus();
                                        versionList.currentIndex = versionRow.index;
                                        javaInstall.selectVersion(versionRow.modelData.index);
                                    }
                                    onDoubleClicked: {
                                        javaInstall.selectVersion(versionRow.modelData.index);
                                        if (javaInstall.canDownload)
                                            javaInstall.startDownload();
                                    }
                                }
                            }
                        }

                        ColumnLayout {
                            anchors.centerIn: parent
                            width: parent.width - 24
                            visible: root.filteredVersions.length === 0
                                     && !javaInstall.loadingList && !javaInstall.loadingVersions
                                     && javaInstall.errorText.length === 0
                            spacing: 8

                            Md3Icon {
                                Layout.alignment: Qt.AlignHCenter
                                name: "deployed_code"
                                size: 36
                                color: Md3.onSurfaceVariant
                            }

                            Text {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: root.searchText.trim().length > 0
                                      ? qsTr("No builds match your search.")
                                      : javaInstall.versions.length === 0 && javaInstall.majorIndex >= 0
                                        ? qsTr("No Java builds are available for your operating system.")
                                        : qsTr("Select a Java version on the left.")
                                color: Md3.onSurfaceVariant
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.bodySmall
                                wrapMode: Text.Wrap
                            }
                        }
                    }
                }
            }
        }

        // ---- Download progress ------------------------------------------
        Rectangle {
            Layout.fillWidth: true
            visible: javaInstall.busy
            implicitHeight: busyColumn.implicitHeight + 24
            radius: Md3.shapeMedium
            color: Md3.surfaceContainerHigh
            border.width: 1
            border.color: Md3.outlineVariant

            ColumnLayout {
                id: busyColumn
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Md3Icon {
                        name: "download"
                        size: 20
                        color: Md3.primary
                    }

                    Text {
                        Layout.fillWidth: true
                        text: javaInstall.statusText.length > 0 ? javaInstall.statusText : qsTr("Downloading Java…")
                        color: Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodyMedium
                        elide: Text.ElideRight
                    }

                    Text {
                        visible: javaInstall.progressValue >= 0
                        text: qsTr("%1%").arg(Math.round(javaInstall.progressValue * 100))
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.labelMedium
                    }

                    Md3Button {
                        text: qsTr("Abort")
                        icon: "stop"
                        variant: "outlined"
                        destructive: true
                        enabled: javaInstall.canAbort
                        onClicked: javaInstall.abortDownload()
                    }
                }

                Md3Progress {
                    Layout.fillWidth: true
                    value: javaInstall.progressValue
                    thickness: 4
                }
            }
        }

        // ---- Footer -----------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Text {
                Layout.fillWidth: true
                text: root.selectionVisible && javaInstall.targetPath.length > 0 && !javaInstall.busy
                      ? qsTr("Installs to %1").arg(javaInstall.targetPath)
                      : javaInstall.busy
                        ? (javaInstall.statusText.length > 0 ? javaInstall.statusText : qsTr("Downloading Java…"))
                        : javaInstall.statusText
                visible: text.length > 0
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
                elide: Text.ElideMiddle
            }

            Md3Button {
                text: qsTr("Cancel")
                variant: "text"
                enabled: !javaInstall.busy
                onClicked: javaInstall.cancel()
            }

            Md3Button {
                text: qsTr("Download")
                icon: "download"
                enabled: root.selectionVisible && javaInstall.canDownload
                onClicked: javaInstall.startDownload()
            }
        }
    }
}
