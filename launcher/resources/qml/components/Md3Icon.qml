import QtQuick
import SpikyMC 1.0

/*!
    A monochrome Material Symbols icon, tinted with a Material 3 colour role.

    Icons are bundled as SVG resources and tinted by the `spikysvg` image
    provider rather than a shader effect, so they render identically on every
    Qt Quick backend (including software rendering).
*/
Item {
    id: root

    property string name: "help"
    property color color: Md3.onSurfaceVariant
    property real size: 24

    implicitWidth: size
    implicitHeight: size

    Image {
        id: image
        anchors.fill: parent
        visible: root.name.length > 0
        source: root.name.length > 0
                ? "image://spikysvg/" + root.name + "?c=" + encodeURIComponent(String(root.color))
                : ""
        sourceSize: Qt.size(Math.ceil(root.size * 2), Math.ceil(root.size * 2))
        fillMode: Image.PreserveAspectFit
        smooth: true
        mipmap: true
    }
}
