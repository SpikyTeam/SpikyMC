import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"

/*!
    Material 3 replacement for blocking launch-time prompts: account picker,
    offline player name entry, confirmations, information and task progress.
*/
Rectangle {
    id: root

    color: Md3.surface

    readonly property bool isAccount: prompt.kind === "account"
    readonly property bool isText: prompt.kind === "text"
    readonly property bool isProfileSetup: prompt.kind === "profileSetup"
    readonly property bool hasTextInput: root.isText || root.isProfileSetup
    readonly property bool isProgress: prompt.kind === "progress"
    readonly property bool isOptionalMods: prompt.kind === "optionalMods"
    readonly property bool isUntrusted: prompt.kind === "untrusted"
    readonly property bool isAcknowledgement: prompt.kind === "acknowledge"
    readonly property bool hasOptions: root.isOptionalMods || root.isUntrusted
    readonly property bool profileError: prompt.profileState === "exists" || prompt.profileState === "error"

    property bool ackAvailable: false

    Timer {
        interval: 3000
        running: root.isUntrusted
        onTriggered: root.ackAvailable = true
    }

    Shortcut {
        sequence: "Esc"
        onActivated: {
            if (root.isProgress)
                prompt.abortTask();
            else
                prompt.cancelPrompt();
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14

        Text {
            Layout.fillWidth: true
            visible: prompt.title.length > 0
            text: prompt.title
            color: Md3.onSurface
            font.family: Md3.fontFamily
            font.pixelSize: Md3.headlineSmall
            font.weight: Font.DemiBold
            wrapMode: Text.Wrap
        }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: prompt.kind === "information" || prompt.kind === "confirm"
            Layout.preferredHeight: messageBody.implicitHeight
            Layout.minimumHeight: 0
            visible: prompt.message.length > 0
            clip: true
            contentWidth: width
            contentHeight: messageBody.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}
            TextEdit {
                id: messageBody
                width: parent.width - 12
                text: prompt.message
                textFormat: TextEdit.PlainText
                readOnly: true
                selectByMouse: true
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodyMedium
                wrapMode: TextEdit.Wrap
            }
        }

        // ---- Account picker --------------------------------------------
        ListView {
            id: accountList
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.isAccount
            clip: true
            spacing: 8
            boundsBehavior: Flickable.StopAtBounds
            model: prompt.accounts
            activeFocusOnTab: true
            currentIndex: -1
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            function syncSelection() {
                const items = prompt.accounts || [];
                for (let i = 0; i < items.length; ++i) {
                    if ((items[i].internalId || "") === prompt.selectedAccountId) {
                        if (currentIndex !== i)
                            currentIndex = i;
                        return;
                    }
                }
                if (items.length > 0 && (currentIndex < 0 || currentIndex >= items.length))
                    currentIndex = 0;
            }

            onCountChanged: syncSelection()
            onActiveFocusChanged: if (activeFocus) syncSelection()
            onCurrentIndexChanged: {
                if (!activeFocus || currentIndex < 0)
                    return;
                const items = prompt.accounts || [];
                if (currentIndex < items.length) {
                    const id = items[currentIndex].internalId || "";
                    if (id !== prompt.selectedAccountId)
                        prompt.chooseAccount(id);
                }
            }
            Keys.onReturnPressed: (event) => { syncSelection(); event.accepted = true; }
            Keys.onEnterPressed: (event) => { syncSelection(); event.accepted = true; }
            Keys.onSpacePressed: (event) => { syncSelection(); event.accepted = true; }

            delegate: Rectangle {
                id: accountRow
                required property var modelData
                required property int index

                readonly property bool selected: prompt.selectedAccountId === modelData.internalId
                readonly property bool focused: accountList.activeFocus && accountList.currentIndex === index

                width: accountList.width
                height: 64
                radius: Md3.shapeMedium
                color: selected ? Md3.secondaryContainer
                                : (rowMouse.containsMouse ? Md3.surfaceContainerHighest : "transparent")
                border.width: focused ? 2 : (selected ? 0 : 1)
                border.color: focused ? Md3.primary : Md3.outlineVariant

                Behavior on color { ColorAnimation { duration: 120 } }

                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.name || ""
                Accessible.description: (modelData.typeLabel || "")
                                        + (modelData.isDefault ? " · " + qsTr("Default") : "")
                Accessible.checked: selected
                Accessible.focusable: true
                Accessible.onPressAction: {
                    accountList.forceActiveFocus();
                    accountList.currentIndex = accountRow.index;
                    prompt.chooseAccount(accountRow.modelData.internalId || "");
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 12

                    Md3Avatar {
                        accountId: accountRow.modelData.internalId || ""
                        name: accountRow.modelData.name || ""
                        hasFace: accountRow.modelData.hasFace === true
                        size: 40
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1

                        Text {
                            Layout.fillWidth: true
                            text: accountRow.modelData.name || ""
                            color: accountRow.selected ? Md3.onSecondaryContainer : Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.titleSmall
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }

                        Text {
                            Layout.fillWidth: true
                            text: (accountRow.modelData.typeLabel || "")
                                  + (accountRow.modelData.isDefault ? " · " + qsTr("Default") : "")
                            color: accountRow.selected ? Md3.onSecondaryContainer : Md3.onSurfaceVariant
                            opacity: 0.85
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            elide: Text.ElideRight
                        }
                    }

                    Md3Icon {
                        visible: accountRow.selected
                        name: "check_circle"
                        size: 22
                        color: Md3.onSecondaryContainer
                    }
                }

                MouseArea {
                    id: rowMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        accountList.forceActiveFocus();
                        accountList.currentIndex = accountRow.index;
                        prompt.chooseAccount(accountRow.modelData.internalId || "");
                    }
                }
            }
        }

        // ---- Text input -------------------------------------------------
        Md3TextField {
            id: textInput
            Layout.fillWidth: true
            visible: root.hasTextInput
            enabled: prompt.profileState !== "working"
            label: prompt.label
            placeholderText: prompt.placeholder
            text: prompt.text
            containerColor: Md3.surface
            onEdited: prompt.text = text
            onAccepted: {
                if (prompt.confirmEnabled)
                    prompt.confirmPrompt();
            }
        }

        // ---- Profile setup status --------------------------------------
        Md3Progress {
            Layout.fillWidth: true
            visible: root.isProfileSetup
                     && (prompt.profileState === "pending" || prompt.profileState === "working")
            value: -1
            thickness: 3
        }

        Text {
            Layout.fillWidth: true
            visible: root.isProfileSetup && prompt.profileMessage.length > 0
            text: prompt.profileMessage
            color: root.profileError ? Md3.error : Md3.onSurfaceVariant
            font.family: Md3.fontFamily
            font.pixelSize: Md3.bodySmall
            lineHeight: 1.3
            wrapMode: Text.Wrap
        }

        // ---- Optional / untrusted mod lists -----------------------------
        ListView {
            id: optionList
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 180
            visible: root.hasOptions
            clip: true
            spacing: 6
            boundsBehavior: Flickable.StopAtBounds
            model: prompt.options
            activeFocusOnTab: root.isOptionalMods
            currentIndex: -1
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            function toggleCurrent() {
                if (!root.isOptionalMods || currentIndex < 0 || currentIndex >= count)
                    return;
                const option = prompt.options[currentIndex];
                if (option)
                    prompt.setOptionChecked(currentIndex, !(option.checked === true));
            }

            onCountChanged: {
                if (count > 0 && (currentIndex < 0 || currentIndex >= count))
                    currentIndex = 0;
                else if (count === 0)
                    currentIndex = -1;
            }
            onActiveFocusChanged: if (activeFocus && currentIndex < 0 && count > 0) currentIndex = 0
            Keys.onUpPressed: (event) => {
                if (currentIndex > 0) currentIndex -= 1;
                event.accepted = true;
            }
            Keys.onDownPressed: (event) => {
                if (currentIndex < count - 1) currentIndex += 1;
                event.accepted = true;
            }
            Keys.onReturnPressed: (event) => { toggleCurrent(); event.accepted = true; }
            Keys.onEnterPressed: (event) => { toggleCurrent(); event.accepted = true; }
            Keys.onSpacePressed: (event) => { toggleCurrent(); event.accepted = true; }

            delegate: Rectangle {
                id: optionRow
                required property var modelData
                required property int index

                readonly property bool checked: modelData.checked === true
                readonly property bool focused: root.isOptionalMods && optionList.activeFocus
                                                && optionList.currentIndex === index

                width: optionList.width
                height: root.isUntrusted ? 42 : 54
                radius: Md3.shapeSmall
                color: (root.isOptionalMods && (optionMouse.containsMouse || focused))
                       ? Md3.surfaceContainerHighest : "transparent"
                border.width: focused ? 2 : (root.isUntrusted ? 1 : 0)
                border.color: focused ? Md3.primary : Md3.outlineVariant

                Accessible.role: root.isOptionalMods ? Accessible.CheckBox : Accessible.ListItem
                Accessible.name: modelData.text || ""
                Accessible.checked: checked
                Accessible.focusable: root.isOptionalMods
                Accessible.onPressAction: if (root.isOptionalMods)
                    prompt.setOptionChecked(optionRow.index, !optionRow.checked)

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 12
                    spacing: 12

                    Rectangle {
                        visible: root.isOptionalMods
                        width: 22
                        height: 22
                        radius: 4
                        color: optionRow.checked ? Md3.primary : "transparent"
                        border.width: optionRow.checked ? 0 : 2
                        border.color: Md3.onSurfaceVariant

                        Md3Icon {
                            anchors.centerIn: parent
                            visible: optionRow.checked
                            name: "check"
                            size: 16
                            color: Md3.onPrimary
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: optionRow.modelData.text || ""
                        color: Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodyMedium
                        elide: root.isUntrusted ? Text.ElideNone : Text.ElideMiddle
                        wrapMode: root.isUntrusted ? Text.Wrap : Text.NoWrap
                        maximumLineCount: root.isUntrusted ? 2 : 1
                    }
                }

                MouseArea {
                    id: optionMouse
                    anchors.fill: parent
                    enabled: root.isOptionalMods
                    hoverEnabled: root.isOptionalMods
                    cursorShape: root.isOptionalMods ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: {
                        optionList.forceActiveFocus();
                        optionList.currentIndex = optionRow.index;
                        prompt.setOptionChecked(optionRow.index, !optionRow.checked);
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: root.isOptionalMods
            spacing: 8

            Md3Button {
                text: qsTr("Select All")
                variant: "tonal"
                onClicked: prompt.setAllOptionsChecked(true)
            }

            Md3Button {
                text: qsTr("Deselect All")
                variant: "text"
                onClicked: prompt.setAllOptionsChecked(false)
            }

            Item { Layout.fillWidth: true }
        }

        Text {
            Layout.fillWidth: true
            visible: root.isUntrusted
            text: qsTr("Malicious mods are often distributed through links sent on platforms such as Discord.\nWe strongly recommend only importing modpacks from trusted sources.")
            color: Md3.error
            font.family: Md3.fontFamily
            font.pixelSize: Md3.bodySmall
            lineHeight: 1.3
            wrapMode: Text.Wrap
        }

        RowLayout {
            Layout.fillWidth: true
            visible: root.isUntrusted || root.isAcknowledgement || (prompt.kind === "confirm" && prompt.acknowledgeText.length > 0)
            enabled: root.isUntrusted ? root.ackAvailable : true
            opacity: enabled ? 1.0 : 0.38
            spacing: 12

            Md3Switch {
                checked: prompt.acknowledged
                accessibleName: prompt.acknowledgeText
                onToggled: (checked) => prompt.acknowledged = checked
            }

            Text {
                Layout.fillWidth: true
                text: prompt.acknowledgeText
                color: Md3.onSurface
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodyMedium
                wrapMode: Text.Wrap
            }
        }

        // ---- Task progress ----------------------------------------------
        ColumnLayout {
            Layout.fillWidth: true
            visible: root.isProgress
            spacing: 12

            Md3Progress {
                Layout.fillWidth: true
                value: prompt.progressValue
                thickness: 4
            }

            Text {
                Layout.fillWidth: true
                text: prompt.progressText.length > 0 ? prompt.progressText : qsTr("Please wait…")
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodySmall
                wrapMode: Text.Wrap
                maximumLineCount: 3
                elide: Text.ElideRight
            }
        }

        // ---- Default account switch -------------------------------------
        RowLayout {
            Layout.fillWidth: true
            visible: root.isAccount
            spacing: 12

            Md3Switch {
                checked: prompt.useAsDefault
                accessibleName: qsTr("Use as the default account")
                onToggled: (checked) => prompt.useAsDefault = checked
            }

            Text {
                text: qsTr("Use as the default account")
                color: Md3.onSurface
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodyMedium
            }

            Item { Layout.fillWidth: true }
        }

        Item { Layout.fillHeight: root.hasTextInput || root.isProgress; implicitHeight: 4 }

        // ---- Actions ----------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Item { Layout.fillWidth: true }

            Md3Button {
                visible: prompt.cancelText.length > 0
                text: prompt.cancelText
                variant: "text"
                enabled: prompt.cancelEnabled
                onClicked: prompt.cancelPrompt()
            }

            Md3Button {
                visible: prompt.alternativeText.length > 0
                text: prompt.alternativeText
                variant: "tonal"
                onClicked: prompt.chooseAlternative()
            }

            Md3Button {
                visible: root.isProgress && prompt.canAbort
                text: prompt.abortText
                variant: "text"
                onClicked: prompt.abortTask()
            }

            Md3Button {
                visible: !root.isProgress
                text: prompt.acceptText
                variant: "filled"
                destructive: prompt.destructive
                enabled: prompt.confirmEnabled
                onClicked: prompt.confirmPrompt()
            }
        }
    }

    Timer {
        interval: 0
        running: root.hasTextInput
        onTriggered: textInput.forceInputFocus()
    }
}
