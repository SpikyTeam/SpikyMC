import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*!
    Material 3 dropdown menu.

    Use as:
        Md3Menu {
            id: menu
            items: [
                { text: "Edit", icon: "edit" },
                { text: "Copy", icon: "content_copy" },
                { separator: true },
                { text: "Delete", icon: "delete", destructive: true }
            ]
            onTriggered: (index) => ...
        }
*/
Popup {
    id: root

    property var items: []
    property Item anchorItem: null
    property bool alignRight: true

    property real anchoredX: NaN
    property real anchoredY: NaN
    property int highlightedIndex: -1

    signal triggered(int index)

    function openAnchored(item) {
        anchorItem = item;
        anchoredX = NaN;
        anchoredY = NaN;
        open();
    }

    function openAt(px, py) {
        anchorItem = null;
        anchoredX = px;
        anchoredY = py;
        open();
    }

    function isSelectable(index) {
        if (index < 0 || index >= items.length)
            return false;
        const item = items[index];
        return item && item.separator !== true && item.enabled !== false;
    }

    function firstSelectable(start, step) {
        let index = start;
        while (index >= 0 && index < items.length) {
            if (isSelectable(index))
                return index;
            index += step;
        }
        return -1;
    }

    function resetHighlight() {
        highlightedIndex = firstSelectable(0, 1);
    }

    function moveHighlight(step) {
        const count = items ? items.length : 0;
        if (count === 0)
            return;
        let next = -1;
        if (highlightedIndex >= 0 && highlightedIndex < count)
            next = firstSelectable(highlightedIndex + step, step);
        if (next < 0)
            next = firstSelectable(step > 0 ? 0 : count - 1, step);
        if (next >= 0)
            highlightedIndex = next;
    }

    function activateHighlighted() {
        if (!isSelectable(highlightedIndex))
            return;
        const index = highlightedIndex;
        close();
        triggered(index);
    }

    parent: Overlay.overlay
    width: Math.min(Math.max(180, contentColumn.implicitWidth + 16),
                    Math.max(120, (parent ? parent.width : 320) - 16))
    padding: 8
    modal: false
    dim: false
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    x: {
        const overlay = Overlay.overlay;
        if (!overlay)
            return 0;
        let px = 0;
        if (!isNaN(anchoredX))
            px = anchoredX;
        else if (anchorItem) {
            const point = anchorItem.mapToItem(overlay, 0, 0);
            px = alignRight ? point.x + anchorItem.width - width : point.x;
        }
        return Math.max(8, Math.min(px, Math.max(8, overlay.width - width - 8)));
    }
    y: {
        const overlay = Overlay.overlay;
        if (!overlay)
            return 0;
        let py = 0;
        if (!isNaN(anchoredY))
            py = anchoredY;
        else if (anchorItem) {
            const point = anchorItem.mapToItem(overlay, 0, 0);
            py = point.y + anchorItem.height + 4;
            if (height > 0 && py + height > overlay.height - 8) {
                const above = point.y - height - 4;
                py = above >= 8 ? above : Math.max(8, overlay.height - height - 8);
            }
        }
        return Math.max(8, Math.min(py, Math.max(8, overlay.height - height - 8)));
    }

    onAboutToShow: resetHighlight()
    onOpened: contentColumn.forceActiveFocus()

    background: Rectangle {
        implicitWidth: root.width
        color: Md3.surfaceContainer
        radius: Md3.shapeExtraSmall
        border.width: 1
        border.color: Md3.outlineVariant
    }

    contentItem: ColumnLayout {
        id: contentColumn
        spacing: 0
        focus: true

        Keys.onUpPressed: (event) => {
            root.moveHighlight(-1);
            event.accepted = true;
        }
        Keys.onDownPressed: (event) => {
            root.moveHighlight(1);
            event.accepted = true;
        }
        Keys.onPressed: (event) => {
            if (event.key === Qt.Key_Home) {
                root.highlightedIndex = root.firstSelectable(0, 1);
                event.accepted = true;
            } else if (event.key === Qt.Key_End) {
                root.highlightedIndex = root.firstSelectable(root.items.length - 1, -1);
                event.accepted = true;
            }
        }
        Keys.onReturnPressed: (event) => {
            root.activateHighlighted();
            event.accepted = true;
        }
        Keys.onEnterPressed: (event) => {
            root.activateHighlighted();
            event.accepted = true;
        }
        Keys.onSpacePressed: (event) => {
            root.activateHighlighted();
            event.accepted = true;
        }
        Keys.onEscapePressed: (event) => {
            root.close();
            event.accepted = true;
        }

        Repeater {
            model: root.items

            delegate: Item {
                id: row
                required property var modelData
                required property int index

                Layout.fillWidth: true
                Layout.preferredHeight: modelData.separator ? 9 : 44
                enabled: row.modelData.separator !== true && row.modelData.enabled !== false

                Accessible.role: Accessible.MenuItem
                Accessible.name: row.modelData.separator === true ? "" : (row.modelData.text || "")
                Accessible.selected: row.index === root.highlightedIndex
                Accessible.focusable: row.modelData.separator !== true && row.modelData.enabled !== false
                Accessible.onPressAction: {
                    if (row.modelData.separator !== true && row.modelData.enabled !== false) {
                        root.close();
                        root.triggered(row.index);
                    }
                }

                Rectangle {
                    visible: row.modelData.separator === true
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width
                    height: 1
                    color: Md3.outlineVariant
                }

                Rectangle {
                    visible: row.modelData.separator !== true
                    anchors.fill: parent
                    radius: Md3.shapeExtraSmall
                    color: row.modelData.destructive ? Md3.error : Md3.primary
                    opacity: !menuItemMouse.enabled ? 0
                             : menuItemMouse.pressed ? 0.12
                             : ((row.index === root.highlightedIndex || menuItemMouse.containsMouse) ? 0.08 : 0)
                    Behavior on opacity { NumberAnimation { duration: 110 } }
                }

                RowLayout {
                    visible: row.modelData.separator !== true
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 12
                    opacity: row.modelData.enabled === false ? 0.38 : 1.0

                    Md3Icon {
                        visible: (row.modelData.icon || "").length > 0
                        name: row.modelData.icon || ""
                        size: 18
                        color: row.modelData.destructive ? Md3.error : Md3.onSurfaceVariant
                    }

                    Text {
                        Layout.fillWidth: true
                        text: row.modelData.text || ""
                        color: row.modelData.destructive ? Md3.error : Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodyMedium
                        elide: Text.ElideRight
                    }
                }

                MouseArea {
                    id: menuItemMouse
                    anchors.fill: parent
                    enabled: row.modelData.separator !== true && row.modelData.enabled !== false
                    hoverEnabled: enabled
                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onEntered: root.highlightedIndex = row.index
                    onClicked: {
                        root.close();
                        root.triggered(row.index);
                    }
                }
            }
        }
    }
}
