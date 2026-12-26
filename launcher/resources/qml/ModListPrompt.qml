import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"

Rectangle {
    id: root
    color: Md3.surface
    readonly property bool custom: format.currentIndex === 5
    readonly property string output: modListExport.render(format.currentIndex, authors.selected, url.selected,
                                                         version.selected, filename.selected, pattern.text)
    property bool preview: false
    onOutputChanged: copied.stop()

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14
        Text {
            text: qsTr("Export mod list (%1)").arg(modListExport.count)
            font.family: Md3.fontFamily
            font.pixelSize: Md3.headlineSmall
            color: Md3.onSurface
        }
        Md3ComboBox {
            id: format
            Layout.fillWidth: true
            label: qsTr("Format")
            model: [qsTr("HTML"), qsTr("Markdown"), qsTr("Plain text"), qsTr("JSON"), qsTr("CSV"), qsTr("Custom template")]
            currentIndex: 0
            onActivated: root.preview = false
        }
        Flow {
            Layout.fillWidth: true
            Layout.preferredHeight: implicitHeight
            visible: !root.custom
            spacing: 8
            Md3Chip {
                id: version
                text: qsTr("Version")
                selected: true
                onClicked: selected = !selected
            }
            Md3Chip {
                id: authors
                text: qsTr("Authors")
                onClicked: selected = !selected
            }
            Md3Chip {
                id: url
                text: qsTr("URL")
                onClicked: selected = !selected
            }
            Md3Chip {
                id: filename
                text: qsTr("Filename")
                onClicked: selected = !selected
            }
        }
        RowLayout {
            visible: root.custom
            Layout.fillWidth: true
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 84
                radius: Md3.shapeExtraSmall
                color: Md3.surface
                border.color: pattern.activeFocus ? Md3.primary : Md3.outline
                ScrollView {
                    anchors.fill: parent
                    anchors.margins: 8
                    contentWidth: availableWidth
                    clip: true
                    TextArea {
                        id: pattern
                        text: "{name} [{version}]"
                        textFormat: TextEdit.PlainText
                        placeholderText: qsTr("Template per mod")
                        Accessible.name: placeholderText
                        font.family: "monospace"
                        font.pixelSize: Md3.bodyMedium
                        color: Md3.onSurface
                        placeholderTextColor: Md3.onSurfaceVariant
                        wrapMode: TextEdit.Wrap
                        background: null
                    }
                }
            }
            Md3ComboBox {
                Layout.preferredWidth: 150
                model: ["{name}", "{mod_id}", "{version}", "{authors}", "{url}", "{filename}"]
                placeholderText: qsTr("Insert field")
                syncIndexOnActivate: false
                onActivated: index => {
                    pattern.remove(pattern.selectionStart, pattern.selectionEnd);
                    pattern.insert(pattern.cursorPosition, model[index]);
                    pattern.forceActiveFocus();
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Text {
                Layout.fillWidth: true
                text: root.preview ? qsTr("Preview") : qsTr("Output")
                font.family: Md3.fontFamily
                font.pixelSize: Md3.titleMedium
                color: Md3.onSurface
            }
            Md3Button {
                visible: format.currentIndex < 2
                variant: "text"
                text: root.preview ? qsTr("Show source") : qsTr("Preview")
                onClicked: root.preview = !root.preview
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Md3.shapeMedium
            color: Md3.surfaceContainer
            ScrollView {
                anchors.fill: parent
                anchors.margins: 12
                clip: true
                contentWidth: availableWidth
                TextArea {
                    text: root.output
                    textFormat: !root.preview ? TextEdit.PlainText
                              : format.currentIndex === 0 ? TextEdit.RichText : TextEdit.MarkdownText
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.Wrap
                    color: Md3.onSurface
                    selectionColor: Md3.primary
                    selectedTextColor: Md3.onPrimary
                    font.family: root.preview ? Md3.fontFamily : "monospace"
                    font.pixelSize: Md3.bodyMedium
                    background: null
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Md3Button {
                text: copied.running ? qsTr("Copied") : qsTr("Copy")
                variant: "tonal"
                enabled: root.output.length > 0
                onClicked: {
                    modListExport.copy(root.output);
                    copied.restart();
                }
                Timer { id: copied; interval: 1800 }
            }
            Item { Layout.fillWidth: true }
            Md3Button {
                text: qsTr("Cancel")
                variant: "text"
                onClicked: modListExport.reject()
            }
            Md3Button {
                text: qsTr("Save…")
                enabled: root.output.length > 0
                onClicked: modListExport.save(format.currentIndex, root.output)
            }
        }
    }
}
