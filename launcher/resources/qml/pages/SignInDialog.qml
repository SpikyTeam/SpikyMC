import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

/*!
    Material 3 sign-in dialog for Microsoft and Ely.by accounts.  Ely.by uses
    the Yggdrasil login/password form (with optional two-factor code); the
    Microsoft flow still runs browser OAuth and device-code authorization in
    parallel and closes automatically when either one succeeds.
*/
Md3Dialog {
    id: root
    objectName: "signInDialog"

    confirmText: ""
    cancelText: ""
    title: accountController.signInError.length > 0
           ? qsTr("Sign-in failed")
           : (accountController.signInType === "ely"
              ? qsTr("Add Ely.by account")
              : qsTr("Add Microsoft account"))

    property bool showPassword: false

    readonly property string providerLabel: accountController.signInType === "ely" ? "Ely.by" : "Microsoft"
    readonly property bool hasError: accountController.signInError.length > 0
    readonly property bool signingIn: accountController.signingIn
    readonly property bool elyForm: accountController.signInFormActive && accountController.signInType === "ely"
    readonly property bool canSubmitEly: !root.signingIn
                                          && usernameField.text.trim().length > 0
                                          && passwordField.text.length > 0
                                          && (!accountController.signInNeedsTotp || totpField.text.trim().length === 6)

    function syncOpenState() {
        if (accountController.signingIn || accountController.signInFormActive || accountController.signInError.length > 0) {
            if (!root.opened) {
                root.open();
                if (root.elyForm) {
                    Qt.callLater(function() {
                        if (root.elyForm && !root.signingIn)
                            usernameField.forceInputFocus();
                    });
                }
            }
        } else if (root.opened) {
            root.close();
        }
    }

    function submitEly() {
        if (!root.elyForm || !root.canSubmitEly)
            return;
        accountController.signInEly(usernameField.text,
                                    passwordField.text,
                                    accountController.signInNeedsTotp ? totpField.text : "");
    }

    Connections {
        target: accountController
        function onSignInChanged() {
            root.syncOpenState();
            if (root.elyForm && accountController.signInNeedsTotp && !accountController.signingIn
                    && totpField.text.length === 0) {
                Qt.callLater(function() { totpField.forceInputFocus(); });
            }
        }
    }

    onClosed: {
        usernameField.text = "";
        passwordField.text = "";
        totpField.text = "";
        root.showPassword = false;
        if (accountController.signingIn || accountController.signInFormActive)
            accountController.cancelSignIn();
        else
            accountController.dismissSignInError();
    }

    Item {
        Layout.fillWidth: true
        Layout.preferredHeight: bodyColumn.implicitHeight

        ColumnLayout {
            id: bodyColumn
            width: parent.width
            spacing: 16

            // ---- Ely.by credential form -------------------------------------
            ColumnLayout {
                Layout.fillWidth: true
                visible: root.elyForm
                spacing: 14

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Sign in with your Ely.by username or email and password.")
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyMedium
                    lineHeight: 1.35
                    wrapMode: Text.Wrap
                }

                Md3TextField {
                    id: usernameField
                    Layout.fillWidth: true
                    label: qsTr("Username or email")
                    placeholderText: qsTr("Steve")
                    leadingIcon: "account_circle"
                    trailingIcon: usernameField.text.length > 0 ? "close" : ""
                    trailingTooltip: qsTr("Clear")
                    trailingAccessibleName: qsTr("Clear username")
                    containerColor: Md3.surfaceContainerHigh
                    enabled: !root.signingIn
                    onTrailingClicked: {
                        usernameField.text = "";
                        usernameField.forceInputFocus();
                    }
                    onAccepted: passwordField.forceInputFocus()
                }

                Md3TextField {
                    id: passwordField
                    Layout.fillWidth: true
                    label: qsTr("Password")
                    leadingIcon: "lock"
                    echoMode: root.showPassword ? TextInput.Normal : TextInput.Password
                    trailingIcon: root.showPassword ? "visibility_off" : "visibility"
                    trailingTooltip: root.showPassword ? qsTr("Hide password") : qsTr("Show password")
                    trailingAccessibleName: root.showPassword ? qsTr("Hide password") : qsTr("Show password")
                    containerColor: Md3.surfaceContainerHigh
                    enabled: !root.signingIn
                    onTrailingClicked: root.showPassword = !root.showPassword
                    onAccepted: {
                        if (accountController.signInNeedsTotp)
                            totpField.forceInputFocus();
                        else
                            root.submitEly();
                    }
                }

                Md3TextField {
                    id: totpField
                    Layout.fillWidth: true
                    visible: accountController.signInNeedsTotp
                    label: qsTr("Authenticator code")
                    placeholderText: "123456"
                    leadingIcon: "verified"
                    maximumLength: 6
                    inputMethodHints: Qt.ImhDigitsOnly
                    helperText: qsTr("Enter the 6-digit code from your authenticator app.")
                    containerColor: Md3.surfaceContainerHigh
                    enabled: !root.signingIn
                    onAccepted: root.submitEly()
                }

                Rectangle {
                    Layout.fillWidth: true
                    visible: accountController.signInFormError.length > 0
                    implicitHeight: formErrorRow.implicitHeight + 24
                    radius: Md3.shapeMedium
                    color: Md3.errorContainer

                    RowLayout {
                        id: formErrorRow
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 10

                        Md3Icon {
                            Layout.alignment: Qt.AlignTop
                            name: "error"
                            size: 20
                            color: Md3.onErrorContainer
                        }

                        Text {
                            Layout.fillWidth: true
                            text: accountController.signInFormError
                            color: Md3.onErrorContainer
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodyMedium
                            lineHeight: 1.3
                            wrapMode: Text.Wrap
                        }
                    }
                }

                Md3Progress {
                    Layout.fillWidth: true
                    visible: root.signingIn
                    value: -1
                    thickness: 4
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Item { Layout.fillWidth: true }

                    Md3Button {
                        text: qsTr("Cancel")
                        variant: "text"
                        onClicked: accountController.cancelSignIn()
                    }

                    Md3Button {
                        text: root.signingIn ? qsTr("Signing in...") : qsTr("Sign in")
                        icon: "check"
                        enabled: root.canSubmitEly
                        onClicked: root.submitEly()
                    }
                }
            }

            // ---- Error state ------------------------------------------------
            ColumnLayout {
                Layout.fillWidth: true
                visible: root.hasError && !root.elyForm
                spacing: 12

                Rectangle {
                    implicitWidth: 56
                    implicitHeight: 56
                    radius: 28
                    color: Md3.errorContainer

                    Md3Icon {
                        anchors.centerIn: parent
                        name: "error"
                        size: 28
                        color: Md3.onErrorContainer
                    }
                }

                Text {
                    Layout.fillWidth: true
                    text: accountController.signInError
                    color: Md3.onSurfaceVariant
                    font.family: Md3.fontFamily
                    font.pixelSize: Md3.bodyMedium
                    lineHeight: 1.35
                    wrapMode: Text.Wrap
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Item { Layout.fillWidth: true }

                    Md3Button {
                        text: qsTr("Close")
                        variant: "text"
                        onClicked: accountController.dismissSignInError()
                    }

                    Md3Button {
                        visible: accountController.signInType.length > 0
                        text: qsTr("Try again")
                        icon: "refresh"
                        onClicked: accountController.signIn(accountController.signInType)
                    }
                }
            }

            // ---- Signing-in state -------------------------------------------
            ColumnLayout {
                Layout.fillWidth: true
                visible: !root.hasError && !root.elyForm && root.signingIn
                spacing: 16

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Md3Icon {
                        name: root.providerLabel === "Ely.by" ? "public" : "account_circle"
                        size: 24
                        color: Md3.primary
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Signing in to %1").arg(root.providerLabel)
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.titleSmall
                            font.weight: Font.DemiBold
                        }

                        Text {
                            Layout.fillWidth: true
                            text: accountController.signInStatus.length > 0
                                  ? accountController.signInStatus
                                  : qsTr("Waiting for the sign-in to complete...")
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            elide: Text.ElideRight
                        }
                    }
                }

                Md3Progress {
                    Layout.fillWidth: true
                    value: -1
                    thickness: 4
                }

                // Browser OAuth flow
                Rectangle {
                    Layout.fillWidth: true
                    visible: accountController.browserUrl.length > 0
                    implicitHeight: browserColumn.implicitHeight + 32
                    radius: Md3.shapeMedium
                    color: Md3.surfaceContainerLow
                    border.width: 1
                    border.color: Md3.outlineVariant

                    ColumnLayout {
                        id: browserColumn
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 10

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Sign in through your browser")
                            color: Md3.onSurface
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.titleSmall
                            font.weight: Font.DemiBold
                        }

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Continue in your browser and return here. This window will update automatically.")
                            color: Md3.onSurfaceVariant
                            font.family: Md3.fontFamily
                            font.pixelSize: Md3.bodySmall
                            wrapMode: Text.Wrap
                        }

                        Md3Button {
                            text: qsTr("Open %1 sign-in page").arg(root.providerLabel)
                            icon: "open_in_new"
                            onClicked: accountController.openBrowserUrl()
                        }
                    }
                }

                // Device code flow
                Rectangle {
                    Layout.fillWidth: true
                    visible: accountController.deviceCode.length > 0
                    implicitHeight: deviceLayout.implicitHeight + 32
                    radius: Md3.shapeMedium
                    color: Md3.surfaceContainerLow
                    border.width: 1
                    border.color: Md3.outlineVariant

                    RowLayout {
                        id: deviceLayout
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 18

                        Rectangle {
                            Layout.preferredWidth: 148
                            Layout.preferredHeight: 148
                            radius: Md3.shapeSmall
                            color: "white"

                            Image {
                                anchors.fill: parent
                                anchors.margins: 6
                                source: accountController.deviceCodeLink.length > 0
                                        ? "image://spikyqr/" + encodeURIComponent(accountController.deviceCodeLink)
                                        : ""
                                sourceSize: Qt.size(296, 296)
                                fillMode: Image.PreserveAspectFit
                                smooth: false
                                visible: accountController.deviceCodeLink.length > 0
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Text {
                                Layout.fillWidth: true
                                text: qsTr("Or sign in with a code")
                                color: Md3.onSurface
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.titleSmall
                                font.weight: Font.DemiBold
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                Text {
                                    text: accountController.deviceCode
                                    color: Md3.onSurface
                                    font.family: "monospace"
                                    font.pixelSize: 24
                                    font.weight: Font.Bold
                                    font.letterSpacing: 2
                                    wrapMode: Text.Wrap
                                }

                                Md3IconButton {
                                    icon: "content_copy"
                                    tooltip: qsTr("Copy code")
                                    accessibleName: qsTr("Copy code")
                                    onClicked: accountController.copyDeviceCode()
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: qsTr("Open %1 and enter this code. You can also scan the QR code with your phone.")
                                      .arg(accountController.deviceCodeUrl)
                                color: Md3.onSurfaceVariant
                                font.family: Md3.fontFamily
                                font.pixelSize: Md3.bodySmall
                                lineHeight: 1.3
                                wrapMode: Text.Wrap
                            }

                            Md3Button {
                                text: qsTr("Open verification page")
                                icon: "open_in_new"
                                variant: "tonal"
                                enabled: accountController.deviceCodeLink.length > 0
                                onClicked: accountController.openDeviceCodeUrl()
                            }
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Item { Layout.fillWidth: true }

                    Md3Button {
                        text: qsTr("Cancel")
                        variant: "text"
                        onClicked: accountController.cancelSignIn()
                    }
                }
            }
        }
    }
}
