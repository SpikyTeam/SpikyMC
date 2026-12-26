import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import "pages"

/*!
    Hosts the Material 3 sign-in dialog inside a standalone quick widget so
    blocking launch-time reauthentication can reuse the regular flow.
*/
Rectangle {
    id: root

    color: Md3.surfaceContainerHigh

    SignInDialog {
        id: dialog
        parent: root
    }
}
