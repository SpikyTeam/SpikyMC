import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"

Rectangle {
    id: root
    color: Md3.surface
    property string selection: ""

    function selectDefault() {
        if (selection.length > 0 && !loaderVersions.containsVersion(selection))
            selection = loaderVersions.recommendedVersion() || loaderVersions.firstVersion() || "";
        else if (selection.length === 0)
            selection = loaderVersions.recommendedVersion() || loaderVersions.firstVersion() || "";
        for (let i = 0; i < loaderVersions.count; ++i) {
            if (loaderVersions.versionAt(i) === selection) {
                list.currentIndex = i;
                list.positionViewAtIndex(i, ListView.Contain);
                break;
            }
        }
    }

    Component.onCompleted: selectDefault()

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14
        Text {
            Layout.fillWidth: true
            text: loaderVersions.parentVersion ? qsTr("Loader for Minecraft %1").arg(loaderVersions.parentVersion)
                                               : qsTr("Choose loader version")
            wrapMode: Text.Wrap
            color: Md3.onSurface
            font.family: Md3.fontFamily
            font.pixelSize: Md3.headlineSmall
        }
        SearchField {
            Layout.fillWidth: true
            placeholder: qsTr("Search versions")
            onTextChanged: {
                loaderVersions.search = text;
                root.selectDefault();
            }
            onAccepted: if (root.selection) loaderVersions.selected(root.selection)
        }
        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            model: loaderVersions
            activeFocusOnTab: true
            currentIndex: -1
            ScrollBar.vertical: ScrollBar {}
            Keys.onReturnPressed: (event) => {
                if (root.selection.length > 0)
                    loaderVersions.selected(root.selection);
                event.accepted = true;
            }
            Keys.onEnterPressed: (event) => {
                if (root.selection.length > 0)
                    loaderVersions.selected(root.selection);
                event.accepted = true;
            }
            Text {
                anchors.centerIn: parent
                visible: loaderVersions.empty
                text: qsTr("No matching versions")
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
            }
            delegate: Md3Button {
                required property string version
                required property bool recommended
                required property int index
                width: list.width - 12
                text: recommended ? qsTr("%1 · Recommended").arg(version) : version
                icon: root.selection === version ? "check" : recommended ? "star" : ""
                variant: root.selection === version ? "tonal" : "outlined"
                onClicked: {
                    list.currentIndex = index;
                    root.selection = version;
                }
            }
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            Md3Button {
                variant: "text"
                text: qsTr("Cancel")
                onClicked: loaderVersions.cancelled()
            }
            Md3Button {
                text: qsTr("Select")
                enabled: root.selection.length > 0
                onClicked: loaderVersions.selected(root.selection)
            }
        }
    }
}
