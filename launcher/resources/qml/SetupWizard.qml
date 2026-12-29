import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"
import "pages"

/*!
    Material 3 first-run setup wizard: language, Java, log sharing, appearance
    and account sign-in pages are shown only when the launcher needs them.
*/
Rectangle {
    id: root

    color: Md3.surface

    readonly property bool compact: width < 760
    readonly property var currentInfo: setupWizard.pages[setupWizard.currentIndex] || ({})

    Item {
        anchors.fill: parent
        anchors.margins: root.compact ? 12 : 24

        Rectangle {
            anchors.centerIn: parent
            width: Math.min(parent.width, 960)
            height: Math.min(parent.height, 800)
            radius: Md3.shapeExtraLarge
            color: Md3.surfaceContainerHigh
            border.width: 1
            border.color: Md3.outlineVariant
            clip: true

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // ---- Header -------------------------------------------------
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    Layout.topMargin: 18
                    Layout.bottomMargin: 12
                    spacing: 14

                    Rectangle {
                        implicitWidth: 46
                        implicitHeight: 46
                        radius: 23
                        color: Md3.primaryContainer

                        Md3Icon {
                            anchors.centerIn: parent
                            name: "rocket_launch"
                            size: 24
                            color: Md3.onPrimaryContainer
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("SpikyMC Quick Setup")
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.headlineSmall
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }

                        Text {
                            Layout.fillWidth: true
                            text: root.currentInfo.title || ""
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodyMedium
                            elide: Text.ElideRight
                        }
                    }
                }

                // ---- Steps --------------------------------------------------
                Flow {
                    Layout.fillWidth: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    Layout.preferredHeight: implicitHeight
                    spacing: 8

                    Repeater {
                        model: setupWizard.pages

                        Md3Chip {
                            required property var modelData
                            required property int index
                            text: modelData.title
                            icon: modelData.icon
                            selected: setupWizard.currentIndex === index
                            interactive: false
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.topMargin: 14
                    Layout.preferredHeight: 1
                    color: Md3.outlineVariant
                }

                // ---- Page content ------------------------------------------
                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    Loader {
                        id: pageLoader
                        anchors.fill: parent
                        sourceComponent: {
                            switch (setupWizard.currentPage) {
                            case "language": return languagePage
                            case "java": return javaPage
                            case "autojava": return autoJavaPage
                            case "paste": return pastePage
                            case "theme": return themePage
                            case "login": return loginPage
                            default: return null
                            }
                        }
                    }
                }

                // ---- Error --------------------------------------------------
                Rectangle {
                    Layout.fillWidth: true
                    visible: setupWizard.error.length > 0
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    Layout.bottomMargin: 10
                    implicitHeight: errorText.implicitHeight + 20
                    radius: Md3.shapeMedium
                    color: Md3.errorContainer

                    Text {
                        id: errorText
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.margins: 10
                        text: setupWizard.error
                        color: Md3.onErrorContainer
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodySmall
                        wrapMode: Text.Wrap
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: Md3.outlineVariant
                }

                // ---- Footer -------------------------------------------------
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 20
                    Layout.rightMargin: 16
                    Layout.topMargin: 12
                    Layout.bottomMargin: 14
                    spacing: 8

                    Text {
                        text: qsTr("Step %1 of %2").arg(setupWizard.currentIndex + 1).arg(setupWizard.pages.length)
                        color: Md3.onSurfaceVariant
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodySmall
                    }

                    Md3Button {
                        visible: setupWizard.currentPage === "language" || setupWizard.currentPage === "java"
                        text: qsTr("Refresh")
                        icon: "refresh"
                        variant: "text"
                        onClicked: setupWizard.refresh()
                    }

                    Item { Layout.fillWidth: true }

                    Md3Button {
                        text: qsTr("Back")
                        icon: "arrow_back"
                        variant: "text"
                        enabled: !setupWizard.isFirst
                        onClicked: setupWizard.back()
                    }

                    Md3Button {
                        text: setupWizard.isLast ? qsTr("Finish") : qsTr("Next")
                        icon: setupWizard.isLast ? "check" : "arrow_forward"
                        onClicked: setupWizard.next()
                    }
                }
            }
        }
    }

    // ---- Reused settings pages ----------------------------------------------
    Component {
        id: languagePage
        Loader {
            source: "qrc:/qml/pages/settings/GlobalSettingsLanguagePage.qml"
        }
    }

    Component {
        id: javaPage
        Loader {
            source: "qrc:/qml/pages/settings/GlobalSettingsJavaPage.qml"
        }
    }

    Component {
        id: themePage
        Loader {
            source: "qrc:/qml/pages/settings/GlobalSettingsAppearancePage.qml"
        }
    }

    // ---- Automatic Java downloads --------------------------------------------
    Component {
        id: autoJavaPage

        Item {
            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: 28
                anchors.rightMargin: 28
                anchors.topMargin: 22
                anchors.bottomMargin: 16
                spacing: 14

                Text {
                    Layout.fillWidth: true
                    text: qsTr("New feature: automatic Java downloads")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.titleLarge
                    font.weight: Font.DemiBold
                    wrapMode: Text.Wrap
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("SpikyMC can download the correct Java version for each Minecraft version automatically. This can be changed later in the Java settings.")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyMedium
                    lineHeight: 1.35
                    wrapMode: Text.Wrap
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: enableColumn.implicitHeight + 32
                    radius: Md3.shapeLarge
                    color: setupWizard.autoJavaEnabled ? Md3.primaryContainer : Md3.surfaceContainerLow
                    border.width: setupWizard.autoJavaEnabled ? 2 : 1
                    border.color: setupWizard.autoJavaEnabled ? Md3.primary : Md3.outlineVariant
                    activeFocusOnTab: true
                    Accessible.role: Accessible.RadioButton
                    Accessible.name: qsTr("Enable Auto-Download")
                    Accessible.description: qsTr("Automatically select and download the Java runtime required by the instance.")
                    Accessible.checked: setupWizard.autoJavaEnabled
                    Accessible.focusable: true
                    Accessible.onPressAction: setupWizard.autoJavaEnabled = true
                    Keys.onReturnPressed: setupWizard.autoJavaEnabled = true
                    Keys.onEnterPressed: setupWizard.autoJavaEnabled = true
                    Keys.onSpacePressed: setupWizard.autoJavaEnabled = true

                    ColumnLayout {
                        id: enableColumn
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10

                            Md3Icon {
                                name: "download"
                                size: 24
                                color: setupWizard.autoJavaEnabled ? Md3.onPrimaryContainer : Md3.primary
                            }

                            Text {
                                Layout.fillWidth: true
                                text: qsTr("Enable Auto-Download")
                                color: setupWizard.autoJavaEnabled ? Md3.onPrimaryContainer : Md3.onSurface
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.titleMedium
                                font.weight: Font.DemiBold
                            }

                            Md3Icon {
                                visible: setupWizard.autoJavaEnabled
                                name: "check_circle"
                                size: 22
                                color: Md3.onPrimaryContainer
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Automatically select and download the Java runtime required by the instance.")
                            color: setupWizard.autoJavaEnabled ? Md3.onPrimaryContainer : Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            wrapMode: Text.Wrap
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            parent.forceActiveFocus();
                            setupWizard.autoJavaEnabled = true;
                        }
                    }

                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: -4
                        radius: Md3.shapeLarge + 4
                        color: "transparent"
                        visible: parent.activeFocus
                        border.width: 2
                        border.color: Md3.primary
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: disableColumn.implicitHeight + 32
                    radius: Md3.shapeLarge
                    color: !setupWizard.autoJavaEnabled ? Md3.primaryContainer : Md3.surfaceContainerLow
                    border.width: !setupWizard.autoJavaEnabled ? 2 : 1
                    border.color: !setupWizard.autoJavaEnabled ? Md3.primary : Md3.outlineVariant
                    activeFocusOnTab: true
                    Accessible.role: Accessible.RadioButton
                    Accessible.name: qsTr("Disable Auto-Download")
                    Accessible.description: qsTr("Manage Java installations manually from the Java settings.")
                    Accessible.checked: !setupWizard.autoJavaEnabled
                    Accessible.focusable: true
                    Accessible.onPressAction: setupWizard.autoJavaEnabled = false
                    Keys.onReturnPressed: setupWizard.autoJavaEnabled = false
                    Keys.onEnterPressed: setupWizard.autoJavaEnabled = false
                    Keys.onSpacePressed: setupWizard.autoJavaEnabled = false

                    ColumnLayout {
                        id: disableColumn
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10

                            Md3Icon {
                                name: "settings"
                                size: 24
                                color: !setupWizard.autoJavaEnabled ? Md3.onPrimaryContainer : Md3.primary
                            }

                            Text {
                                Layout.fillWidth: true
                                text: qsTr("Disable Auto-Download")
                                color: !setupWizard.autoJavaEnabled ? Md3.onPrimaryContainer : Md3.onSurface
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.titleMedium
                                font.weight: Font.DemiBold
                            }

                            Md3Icon {
                                visible: !setupWizard.autoJavaEnabled
                                name: "check_circle"
                                size: 22
                                color: Md3.onPrimaryContainer
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Manage Java installations manually from the Java settings.")
                            color: !setupWizard.autoJavaEnabled ? Md3.onPrimaryContainer : Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            wrapMode: Text.Wrap
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            parent.forceActiveFocus();
                            setupWizard.autoJavaEnabled = false;
                        }
                    }

                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: -4
                        radius: Md3.shapeLarge + 4
                        color: "transparent"
                        visible: parent.activeFocus
                        border.width: 2
                        border.color: Md3.primary
                    }
                }

                Item { Layout.fillHeight: true }
            }
        }
    }

    // ---- Log sharing ---------------------------------------------------------
    Component {
        id: pastePage

        Item {
            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: 28
                anchors.rightMargin: 28
                anchors.topMargin: 22
                anchors.bottomMargin: 16
                spacing: 14

                Text {
                    Layout.fillWidth: true
                    text: qsTr("The default paste service has changed to mclo.gs")
                    color: Md3.onSurface
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.titleLarge
                    font.weight: Font.DemiBold
                    wrapMode: Text.Wrap
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Choose what to do with your previous log-sharing settings.")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyMedium
                    wrapMode: Text.Wrap
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: newPasteColumn.implicitHeight + 32
                    radius: Md3.shapeLarge
                    color: !setupWizard.pasteKeepPrevious ? Md3.primaryContainer : Md3.surfaceContainerLow
                    border.width: !setupWizard.pasteKeepPrevious ? 2 : 1
                    border.color: !setupWizard.pasteKeepPrevious ? Md3.primary : Md3.outlineVariant
                    activeFocusOnTab: true
                    Accessible.role: Accessible.RadioButton
                    Accessible.name: qsTr("Use new default service")
                    Accessible.description: qsTr("Upload logs to mclo.gs by default.")
                    Accessible.checked: !setupWizard.pasteKeepPrevious
                    Accessible.focusable: true
                    Accessible.onPressAction: setupWizard.pasteKeepPrevious = false
                    Keys.onReturnPressed: setupWizard.pasteKeepPrevious = false
                    Keys.onEnterPressed: setupWizard.pasteKeepPrevious = false
                    Keys.onSpacePressed: setupWizard.pasteKeepPrevious = false

                    ColumnLayout {
                        id: newPasteColumn
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10

                            Md3Icon {
                                name: "link"
                                size: 24
                                color: !setupWizard.pasteKeepPrevious ? Md3.onPrimaryContainer : Md3.primary
                            }

                            Text {
                                Layout.fillWidth: true
                                text: qsTr("Use new default service")
                                color: !setupWizard.pasteKeepPrevious ? Md3.onPrimaryContainer : Md3.onSurface
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.titleMedium
                                font.weight: Font.DemiBold
                            }

                            Md3Icon {
                                visible: !setupWizard.pasteKeepPrevious
                                name: "check_circle"
                                size: 22
                                color: Md3.onPrimaryContainer
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Upload logs to mclo.gs by default.")
                            color: !setupWizard.pasteKeepPrevious ? Md3.onPrimaryContainer : Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            wrapMode: Text.Wrap
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            parent.forceActiveFocus();
                            setupWizard.pasteKeepPrevious = false;
                        }
                    }

                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: -4
                        radius: Md3.shapeLarge + 4
                        color: "transparent"
                        visible: parent.activeFocus
                        border.width: 2
                        border.color: Md3.primary
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: keepPasteColumn.implicitHeight + 32
                    radius: Md3.shapeLarge
                    color: setupWizard.pasteKeepPrevious ? Md3.primaryContainer : Md3.surfaceContainerLow
                    border.width: setupWizard.pasteKeepPrevious ? 2 : 1
                    border.color: setupWizard.pasteKeepPrevious ? Md3.primary : Md3.outlineVariant
                    activeFocusOnTab: true
                    Accessible.role: Accessible.RadioButton
                    Accessible.name: qsTr("Keep previous settings")
                    Accessible.description: qsTr("Disable log uploading and keep your previous custom paste endpoint.")
                    Accessible.checked: setupWizard.pasteKeepPrevious
                    Accessible.focusable: true
                    Accessible.onPressAction: setupWizard.pasteKeepPrevious = true
                    Keys.onReturnPressed: setupWizard.pasteKeepPrevious = true
                    Keys.onEnterPressed: setupWizard.pasteKeepPrevious = true
                    Keys.onSpacePressed: setupWizard.pasteKeepPrevious = true

                    ColumnLayout {
                        id: keepPasteColumn
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10

                            Md3Icon {
                                name: "content_copy"
                                size: 24
                                color: setupWizard.pasteKeepPrevious ? Md3.onPrimaryContainer : Md3.primary
                            }

                            Text {
                                Layout.fillWidth: true
                                text: qsTr("Keep previous settings")
                                color: setupWizard.pasteKeepPrevious ? Md3.onPrimaryContainer : Md3.onSurface
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.titleMedium
                                font.weight: Font.DemiBold
                            }

                            Md3Icon {
                                visible: setupWizard.pasteKeepPrevious
                                name: "check_circle"
                                size: 22
                                color: Md3.onPrimaryContainer
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Disable log uploading and keep your previous custom paste endpoint.")
                            color: setupWizard.pasteKeepPrevious ? Md3.onPrimaryContainer : Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            wrapMode: Text.Wrap
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            parent.forceActiveFocus();
                            setupWizard.pasteKeepPrevious = true;
                        }
                    }

                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: -4
                        radius: Md3.shapeLarge + 4
                        color: "transparent"
                        visible: parent.activeFocus
                        border.width: 2
                        border.color: Md3.primary
                    }
                }

                Item { Layout.fillHeight: true }
            }
        }
    }

    // ---- Account sign-in ------------------------------------------------------
    Component {
        id: loginPage

        Item {
            Flickable {
                anchors.fill: parent
                contentWidth: width
                contentHeight: loginContent.implicitHeight + 40
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                ColumnLayout {
                    id: loginContent
                    x: Math.max(20, (parent.width - 680) / 2)
                    y: 20
                    width: Math.min(680, parent.width - 40)
                    spacing: 12

                    Rectangle {
                        Layout.fillWidth: true
                        visible: setupWizard.signedInAccount.length > 0
                        implicitHeight: signedRow.implicitHeight + 28
                        radius: Md3.shapeLarge
                        color: Md3.primaryContainer

                        RowLayout {
                            id: signedRow
                            anchors.fill: parent
                            anchors.margins: 14
                            spacing: 12

                            Md3Icon {
                                name: "check_circle"
                                size: 24
                                color: Md3.onPrimaryContainer
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Signed in as %1").arg(setupWizard.signedInAccount)
                                    color: Md3.onPrimaryContainer
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.titleMedium
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideRight
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("You can add more accounts later in the Accounts section.")
                                    color: Md3.onPrimaryContainer
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodySmall
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Sign in")
                        color: Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.titleMedium
                        font.weight: Font.DemiBold
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        visible: accountController.canSignInEly
                        implicitHeight: elyRow.implicitHeight + 28
                        radius: Md3.shapeLarge
                        color: elyHover.hovered ? Md3.surfaceContainerHigh : Md3.surfaceContainerLow
                        border.width: 1
                        border.color: Md3.outlineVariant
                        Behavior on color { ColorAnimation { duration: 120 } }
                        activeFocusOnTab: true
                        Accessible.role: Accessible.Button
                        Accessible.name: qsTr("Ely.by account")
                        Accessible.description: qsTr("Free, works on most servers without a Mojang account and supports custom skins.")
                        Accessible.focusable: true
                        Accessible.onPressAction: accountController.signIn("ely")
                        Keys.onReturnPressed: accountController.signIn("ely")
                        Keys.onEnterPressed: accountController.signIn("ely")
                        Keys.onSpacePressed: accountController.signIn("ely")

                        RowLayout {
                            id: elyRow
                            anchors.fill: parent
                            anchors.margins: 14
                            spacing: 14

                            Md3Icon {
                                name: "public"
                                size: 26
                                color: Md3.primary
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Ely.by account")
                                    color: Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodyLarge
                                    font.weight: Font.DemiBold
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Free, works on most servers without a Mojang account and supports custom skins.")
                                    color: Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodySmall
                                    wrapMode: Text.Wrap
                                }
                            }

                            Md3Icon {
                                name: "arrow_forward"
                                size: 22
                                color: Md3.onSurfaceVariant
                            }
                        }

                        HoverHandler { id: elyHover }

                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                parent.forceActiveFocus();
                                accountController.signIn("ely");
                            }
                        }

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: -4
                            radius: Md3.shapeLarge + 4
                            color: "transparent"
                            visible: parent.activeFocus
                            border.width: 2
                            border.color: Md3.primary
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        visible: accountController.canSignInMicrosoft
                        implicitHeight: msaRow.implicitHeight + 28
                        radius: Md3.shapeLarge
                        color: msaHover.hovered ? Md3.surfaceContainerHigh : Md3.surfaceContainerLow
                        border.width: 1
                        border.color: Md3.outlineVariant
                        Behavior on color { ColorAnimation { duration: 120 } }
                        activeFocusOnTab: true
                        Accessible.role: Accessible.Button
                        Accessible.name: qsTr("Microsoft account")
                        Accessible.description: qsTr("For players who own Minecraft. Works on all online servers.")
                        Accessible.focusable: true
                        Accessible.onPressAction: accountController.signIn("msa")
                        Keys.onReturnPressed: accountController.signIn("msa")
                        Keys.onEnterPressed: accountController.signIn("msa")
                        Keys.onSpacePressed: accountController.signIn("msa")

                        RowLayout {
                            id: msaRow
                            anchors.fill: parent
                            anchors.margins: 14
                            spacing: 14

                            Md3Icon {
                                name: "account_circle"
                                size: 26
                                color: Md3.primary
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Microsoft account")
                                    color: Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodyLarge
                                    font.weight: Font.DemiBold
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("For players who own Minecraft. Works on all online servers.")
                                    color: Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodySmall
                                    wrapMode: Text.Wrap
                                }
                            }

                            Md3Icon {
                                name: "arrow_forward"
                                size: 22
                                color: Md3.onSurfaceVariant
                            }
                        }

                        HoverHandler { id: msaHover }

                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                parent.forceActiveFocus();
                                accountController.signIn("msa");
                            }
                        }

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: -4
                            radius: Md3.shapeLarge + 4
                            color: "transparent"
                            visible: parent.activeFocus
                            border.width: 2
                            border.color: Md3.primary
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: offlineRow.implicitHeight + 28
                        radius: Md3.shapeLarge
                        color: offlineHover.hovered ? Md3.surfaceContainerHigh : Md3.surfaceContainerLow
                        border.width: 1
                        border.color: Md3.outlineVariant
                        Behavior on color { ColorAnimation { duration: 120 } }
                        activeFocusOnTab: true
                        Accessible.role: Accessible.Button
                        Accessible.name: qsTr("Offline account")
                        Accessible.description: qsTr("Just a nickname, no password. For singleplayer and offline-mode servers.")
                        Accessible.focusable: true
                        Accessible.onPressAction: offlineDialog.open()
                        Keys.onReturnPressed: offlineDialog.open()
                        Keys.onEnterPressed: offlineDialog.open()
                        Keys.onSpacePressed: offlineDialog.open()

                        RowLayout {
                            id: offlineRow
                            anchors.fill: parent
                            anchors.margins: 14
                            spacing: 14

                            Md3Icon {
                                name: "person_add"
                                size: 26
                                color: Md3.primary
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Offline account")
                                    color: Md3.onSurface
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodyLarge
                                    font.weight: Font.DemiBold
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Just a nickname, no password. For singleplayer and offline-mode servers.")
                                    color: Md3.onSurfaceVariant
                                    font.family: Md3.fontFamily
                                    font.pixelSize: Md3.bodySmall
                                    wrapMode: Text.Wrap
                                }
                            }

                            Md3Icon {
                                name: "arrow_forward"
                                size: 22
                                color: Md3.onSurfaceVariant
                            }
                        }

                        HoverHandler { id: offlineHover }

                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                parent.forceActiveFocus();
                                offlineDialog.open();
                            }
                        }

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: -4
                            radius: Md3.shapeLarge + 4
                            color: "transparent"
                            visible: parent.activeFocus
                            border.width: 2
                            border.color: Md3.primary
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: differenceText.implicitHeight + 24
                        radius: Md3.shapeMedium
                        color: Md3.surfaceContainerLow

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 10

                            Md3Icon {
                                Layout.alignment: Qt.AlignTop
                                name: "info"
                                size: 20
                                color: Md3.onSurfaceVariant
                            }

                            Text {
                                id: differenceText
                                Layout.fillWidth: true
                                text: qsTr("Ely.by is recommended if you do not own Minecraft. Microsoft accounts are required for official servers. Offline accounts only work in singleplayer and on offline-mode servers.")
                                color: Md3.onSurfaceVariant
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.bodySmall
                                lineHeight: 1.35
                                wrapMode: Text.Wrap
                            }
                        }
                    }

                    Item { Layout.preferredHeight: 4 }
                }
            }
        }
    }

    // ---- Sign-in and account dialogs ------------------------------------------
    SignInDialog {
        id: signInDialog
    }

    Md3Dialog {
        id: offlineDialog
        objectName: "wizardOfflineDialog"

        title: qsTr("Add offline account")
        description: qsTr("Enter the username to use in singleplayer and on offline-mode servers.")
        confirmText: qsTr("Add account")
        confirmEnabled: offlineName.text.trim().length >= 3
        onConfirmed: {
            accountController.addOfflineAccount(offlineName.text);
            offlineName.text = "";
        }
        onOpened: offlineName.forceInputFocus()

        Md3TextField {
            id: offlineName
            Layout.fillWidth: true
            label: qsTr("Username")
            placeholderText: qsTr("Steve")
            containerColor: Md3.surfaceContainerHigh
            helperText: qsTr("3–16 characters: letters, numbers and underscores.")
            maximumLength: 16
            onAccepted: if (offlineDialog.confirmEnabled) offlineDialog.confirm()
        }
    }

    Md3Dialog {
        id: errorDialog
        property string errorTitle: qsTr("Something went wrong")
        property string errorMessage: ""

        title: errorTitle
        description: errorMessage
        confirmText: qsTr("Close")
        cancelText: ""
        onConfirmed: { }
    }

    Md3Snackbar {
        id: toast
    }

    Connections {
        target: accountController
        function onToastRequested(message) {
            toast.showMessage(message);
        }
        function onErrorOccurred(title, message) {
            errorDialog.errorTitle = title;
            errorDialog.errorMessage = message;
            errorDialog.open();
        }
    }
}
