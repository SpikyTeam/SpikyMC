import SpikyMC 1.0
import QtQuick
import QtQuick.Controls

/*!
    Small Material 3 tooltip.  The caller owns the show/hide timing.
*/
Popup {
    id: root

    property string text: ""
    property Item anchorItem: null

    readonly property real maxTextWidth: 280

    parent: Overlay.overlay
    width: Math.min(Math.max(0, contentItem ? contentItem.implicitWidth : 0) + leftPadding + rightPadding,
                    maxTextWidth + leftPadding + rightPadding)
    x: {
        const overlay = parent;
        if (!overlay || !anchorItem)
            return 0;
        const point = anchorItem.mapToItem(overlay, 0, 0);
        const tx = point.x + Math.round((anchorItem.width - width) / 2);
        return Math.max(8, Math.min(tx, Math.max(8, overlay.width - width - 8)));
    }
    y: {
        const overlay = parent;
        if (!overlay || !anchorItem)
            return 0;
        const point = anchorItem.mapToItem(overlay, 0, 0);
        let ty = point.y + anchorItem.height + 8;
        if (ty + height > overlay.height - 8) {
            const above = point.y - height - 8;
            ty = above >= 8 ? above : Math.max(8, Math.min(ty, overlay.height - height - 8));
        }
        return Math.max(8, ty);
    }
    padding: 8
    focus: false
    closePolicy: Popup.NoAutoClose
    modal: false
    dim: false

    background: Rectangle {
        color: Md3.inverseSurface
        radius: Md3.shapeExtraSmall
    }

    contentItem: Text {
        text: root.text
        color: Md3.inverseOnSurface
        font.family: Md3.fontFamily
        font.pixelSize: Md3.bodySmall
        wrapMode: Text.Wrap
        width: Math.min(implicitWidth, root.maxTextWidth)
    }
}
