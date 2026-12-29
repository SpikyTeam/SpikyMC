import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Flickable {
    id: page

    readonly property var s: instanceSettings.settings
    readonly property int maxMemory: Math.max(1024, instanceSettings.totalMemoryMiB)
    readonly property string memoryWarning: {
        if (page.s.MaxMemAlloc >= instanceSettings.totalMemoryMiB)
            return qsTr("Maximum memory exceeds your system memory capacity.");
        if (page.s.MaxMemAlloc * 10 > instanceSettings.totalMemoryMiB * 9)
            return qsTr("Maximum memory is close to your system memory capacity.");
        if (page.s.MaxMemAlloc < page.s.MinMemAlloc)
            return qsTr("Maximum memory is below the minimum memory allocation.");
        return "";
    }
    readonly property bool memoryWarningCritical: page.s.MaxMemAlloc >= instanceSettings.totalMemoryMiB

    contentWidth: width
    contentHeight: content.implicitHeight + 32
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

    function commitNumber(field, key, fallback, minimum) {
        const value = parseInt(field.text, 10);
        if (isNaN(value)) {
            field.text = String(instanceSettings.settings[key]);
            return;
        }
        const clamped = Math.max(minimum, value);
        field.text = String(clamped);
        instanceSettings.setValue(key, clamped);
    }

    ColumnLayout {
        id: content
        x: Math.max(16, (page.width - 880) / 2)
        y: 16
        width: Math.min(880, page.width - 32)
        spacing: 16

        // ---- Java installation ---------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "code"
            title: qsTr("Java installation")
            description: qsTr("Select the runtime used to launch this instance")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Override global settings")
                description: qsTr("Use a specific Java runtime for this instance")

                Md3Switch {
                    checked: page.s.OverrideJavaLocation
                    accessibleName: qsTr("Override global Java settings")
                    onToggled: instanceSettings.setValue("OverrideJavaLocation", checked)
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
                enabled: page.s.OverrideJavaLocation
                opacity: enabled ? 1.0 : 0.5

                Md3TextField {
                    Layout.fillWidth: true
                    label: qsTr("Java executable")
                    containerColor: Md3.surfaceContainerLow
                    placeholderText: qsTr("Detected automatically")
                    text: page.s.JavaPath
                    showClearButton: true
                    onEdited: instanceSettings.setValue("JavaPath", text)
                }

                Flow {
                    Layout.fillWidth: true
                    Layout.preferredHeight: implicitHeight
                    spacing: 8

                    Md3Button {
                        text: qsTr("Browse…")
                        icon: "folder_open"
                        variant: "outlined"
                        onClicked: instanceSettings.browseJava()
                    }

                    Md3Button {
                        text: qsTr("Detect…")
                        icon: "search"
                        variant: "outlined"
                        onClicked: instanceSettings.detectJava()
                    }

                    Md3Button {
                        text: instanceSettings.testingJava ? qsTr("Testing…") : qsTr("Test")
                        icon: "verified"
                        variant: "outlined"
                        enabled: !instanceSettings.testingJava
                        onClicked: instanceSettings.testJava()
                    }

                    Md3Button {
                        visible: instanceSettings.javaDownloaderEnabled
                        text: qsTr("Install Java…")
                        icon: "download"
                        variant: "outlined"
                        onClicked: instanceSettings.installJava()
                    }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Skip Java compatibility check")
                    description: qsTr("Allow launching with a Java version Minecraft does not expect")

                    Md3Switch {
                        checked: page.s.IgnoreJavaCompatibility
                        accessibleName: qsTr("Skip Java compatibility check")
                        onToggled: instanceSettings.setValue("IgnoreJavaCompatibility", checked)
                    }
                }
            }
        }

        // ---- Memory --------------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "memory"
            title: qsTr("Memory")
            description: qsTr("System memory: %1 MiB").arg(instanceSettings.totalMemoryMiB)

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Override global settings")
                description: qsTr("Use custom memory allocation for this instance")

                Md3Switch {
                    checked: page.s.OverrideMemory
                    accessibleName: qsTr("Override global memory settings")
                    onToggled: instanceSettings.setValue("OverrideMemory", checked)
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
                enabled: page.s.OverrideMemory
                opacity: enabled ? 1.0 : 0.5

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Maximum memory")
                    description: qsTr("Upper limit for the Java heap")

                    Text {
                        text: qsTr("%1 MiB").arg(page.s.MaxMemAlloc)
                        color: Md3.primary
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodyMedium
                        font.weight: Font.DemiBold
                    }
                }

                Md3Slider {
                    id: maxMemorySlider
                    Layout.fillWidth: true
                    from: 512
                    to: page.maxMemory
                    stepSize: 256
                    Accessible.name: qsTr("Maximum memory")
                    onMoved: {
                        const nextValue = Math.round(value / 256) * 256;
                        instanceSettings.setValue("MaxMemAlloc", nextValue);
                        if (page.s.MinMemAlloc > nextValue)
                            instanceSettings.setValue("MinMemAlloc", nextValue);
                    }
                    Binding { target: maxMemorySlider; property: "value"; value: page.s.MaxMemAlloc }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Minimum memory")
                    description: qsTr("Memory reserved when the game starts")

                    Text {
                        text: qsTr("%1 MiB").arg(page.s.MinMemAlloc)
                        color: Md3.primary
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodyMedium
                        font.weight: Font.DemiBold
                    }
                }

                Md3Slider {
                    id: minMemorySlider
                    Layout.fillWidth: true
                    from: 256
                    to: Math.max(512, page.s.MaxMemAlloc)
                    stepSize: 256
                    Accessible.name: qsTr("Minimum memory")
                    onMoved: {
                        const nextValue = Math.round(value / 256) * 256;
                        instanceSettings.setValue("MinMemAlloc", nextValue);
                        if (nextValue > page.s.MaxMemAlloc)
                            instanceSettings.setValue("MaxMemAlloc", nextValue);
                    }
                    Binding { target: minMemorySlider; property: "value"; value: page.s.MinMemAlloc }
                }

                Rectangle {
                    Layout.fillWidth: true
                    visible: page.memoryWarning.length > 0
                    implicitHeight: warningRow.implicitHeight + 16
                    radius: Md3.shapeSmall
                    color: page.memoryWarningCritical ? Md3.errorContainer : Md3.surfaceContainerHigh

                    RowLayout {
                        id: warningRow
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 8

                        Md3Icon {
                            name: "warning"
                            size: 18
                            color: page.memoryWarningCritical ? Md3.onErrorContainer : Md3.onSurfaceVariant
                        }

                        Text {
                            Layout.fillWidth: true
                            text: page.memoryWarning
                            color: page.memoryWarningCritical ? Md3.onErrorContainer : Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            wrapMode: Text.Wrap
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Md3TextField {
                        id: permGenField
                        Layout.preferredWidth: 180
                        label: qsTr("PermGen")
                        containerColor: Md3.surfaceContainerLow
                        helperText: qsTr("Only for old Java versions")
                        text: page.s.PermGen
                        inputMethodHints: Qt.ImhDigitsOnly
                        onEditingFinished: page.commitNumber(permGenField, "PermGen", 64, 0)
                    }

                    Item { Layout.fillWidth: true }
                }

                SettingRow {
                    Layout.fillWidth: true
                    title: qsTr("Low memory warning")
                    description: qsTr("Warn if the allocated memory looks too low")

                    Md3Switch {
                        checked: page.s.LowMemWarning
                        accessibleName: qsTr("Low memory warning")
                        onToggled: instanceSettings.setValue("LowMemWarning", checked)
                    }
                }
            }
        }

        // ---- JVM arguments -------------------------------------------------
        SettingsCard {
            Layout.fillWidth: true
            icon: "terminal"
            title: qsTr("JVM arguments")
            description: qsTr("Extra options passed to the Java runtime")

            SettingRow {
                Layout.fillWidth: true
                title: qsTr("Override global settings")
                description: qsTr("Use custom JVM arguments for this instance")

                Md3Switch {
                    checked: page.s.OverrideJavaArgs
                    accessibleName: qsTr("Override global JVM arguments")
                    onToggled: instanceSettings.setValue("OverrideJavaArgs", checked)
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Md3.outlineVariant
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8
                enabled: page.s.OverrideJavaArgs
                opacity: enabled ? 1.0 : 0.5

                Md3TextArea {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 132
                    label: qsTr("Arguments")
                    placeholderText: "-XX:+UseG1GC"
                    containerColor: Md3.surfaceContainerLow
                    monospace: true
                    text: page.s.JvmArgs
                    onEdited: instanceSettings.setValue("JvmArgs", text)
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Do not add -Xmx or -Xms here; use the memory sliders above.")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodySmall
                    wrapMode: Text.Wrap
                }
            }
        }

        Item { Layout.preferredHeight: 8 }
    }
}
