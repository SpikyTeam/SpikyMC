import SpikyMC 1.0
import QtQuick

/*!
    Accounts category shown inside the settings page.
    The account page hides its own page heading in this embedded mode so the
    settings title bar is the only heading.
*/
Item {
    id: root

    property bool compact: width < 900

    AccountsPage {
        anchors.fill: parent
        embedded: true
    }
}
