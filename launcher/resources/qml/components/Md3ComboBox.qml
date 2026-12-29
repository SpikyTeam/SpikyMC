import SpikyMC 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "." as Components

/*!
    Material 3 outlined dropdown selector.

    The model is a JavaScript array of strings or objects.  When objects are
    used, `textRole` selects the label and `valueRole` the value.
*/
Item {
    id: root

    property var model: []
    property string textRole: ""
    property string valueRole: ""
    property int currentIndex: -1
    /*!
        When true the combo updates currentIndex itself after selection.  Set
        to false when currentIndex is bound to a model value updated from the
        activated() handler so the binding stays alive.
    */
    property bool syncIndexOnActivate: true
    property string label: ""
    property string placeholderText: qsTr("Select")
    property bool error: false
    property bool searchable: false
    property string searchPlaceholder: qsTr("Search")
    property string emptyText: qsTr("No matches")
    property string searchText: ""
    property int highlightedIndex: -1
    property color containerColor: Md3.surface

    signal activated(int index)

    implicitWidth: 240
    implicitHeight: 56
    opacity: enabled ? 1.0 : 0.38
    activeFocusOnTab: enabled

    readonly property int modelCount: model ? model.length : 0

    readonly property var entries: {
        const out = [];
        const list = root.model;
        for (let i = 0; i < root.modelCount; ++i) {
            const entry = list[i];
            let label = "";
            if (entry === undefined || entry === null) {
                label = "";
            } else if (typeof entry === "string") {
                label = entry;
            } else if (root.textRole.length > 0 && entry[root.textRole] !== undefined) {
                label = String(entry[root.textRole]);
            } else {
                label = String(entry);
            }
            out.push({ index: i, label: label, value: entry });
        }
        return out;
    }

    readonly property var filteredEntries: {
        const all = root.entries;
        const query = root.searchable ? root.searchText.trim().toLowerCase() : "";
        if (query.length === 0)
            return all;
        const out = [];
        for (let i = 0; i < all.length; ++i) {
            if (all[i].label.toLowerCase().indexOf(query) !== -1)
                out.push(all[i]);
        }
        return out;
    }

    readonly property string currentText: {
        if (currentIndex < 0 || currentIndex >= modelCount)
            return "";
        const entry = model[currentIndex];
        if (entry === undefined || entry === null)
            return "";
        if (typeof entry === "string")
            return entry;
        if (textRole.length > 0 && entry[textRole] !== undefined)
            return String(entry[textRole]);
        return String(entry);
    }

    readonly property bool opened: popup.opened

    Accessible.role: Accessible.ComboBox
    Accessible.name: root.label.length > 0 ? root.label : root.placeholderText
    Accessible.description: currentText
    Accessible.focusable: enabled
    Accessible.onPressAction: root.openPopup()

    function openPopup() {
        if (!root.enabled || popup.opened)
            return;
        popup.open();
    }

    function selectIndex(index) {
        if (!root.enabled || index < 0 || index >= modelCount)
            return;
        if (root.syncIndexOnActivate)
            root.currentIndex = index;
        root.activated(index);
    }

    function displayPosition(sourceIndex) {
        const list = root.filteredEntries;
        for (let i = 0; i < list.length; ++i) {
            if (list[i].index === sourceIndex)
                return i;
        }
        return -1;
    }

    function setHighlighted(index) {
        if (index < 0 || index >= modelCount)
            return;
        root.highlightedIndex = index;
        const position = root.displayPosition(index);
        if (popup.opened && position >= 0)
            popupList.positionViewAtIndex(position, ListView.Contain);
    }

    function moveHighlight(step) {
        const list = root.filteredEntries;
        if (list.length <= 0)
            return;
        let position = root.displayPosition(root.highlightedIndex);
        let next = 0;
        if (position < 0)
            next = step > 0 ? 0 : list.length - 1;
        else
            next = (position + step + list.length) % list.length;
        const index = list[next].index;
        root.highlightedIndex = index;
        if (popup.opened)
            popupList.positionViewAtIndex(next, ListView.Contain);
    }

    function activateHighlighted() {
        const index = root.highlightedIndex;
        if (index < 0 || index >= modelCount || root.displayPosition(index) < 0)
            return;
        popup.close();
        root.selectIndex(index);
        root.forceActiveFocus();
    }

    onSearchTextChanged: {
        if (!popup.opened)
            return;
        if (root.displayPosition(root.highlightedIndex) < 0) {
            const list = root.filteredEntries;
            root.highlightedIndex = list.length > 0 ? list[0].index : -1;
        }
        const position = root.displayPosition(root.highlightedIndex);
        if (position >= 0)
            popupList.positionViewAtIndex(position, ListView.Contain);
        popup.updatePosition();
    }

    Rectangle {
        anchors.fill: parent
        radius: Md3.shapeExtraSmall
        color: "transparent"
        border.width: root.activeFocus || popup.opened ? 2 : 1
        border.color: root.error ? Md3.error
                                 : (root.activeFocus || popup.opened ? Md3.primary : Md3.outline)
        Behavior on border.color { ColorAnimation { duration: 120 } }
    }

    Rectangle {
        visible: root.label.length > 0
        x: 12
        y: -8
        width: labelText.implicitWidth + 8
        height: labelText.implicitHeight
        color: root.containerColor

        Text {
            id: labelText
            anchors.centerIn: parent
            text: root.label
            color: root.error ? Md3.error
                              : (root.activeFocus || popup.opened ? Md3.primary : Md3.onSurfaceVariant)
            font.family: Md3.fontFamily
            font.pixelSize: Md3.bodySmall
            font.weight: Font.Medium
        }
    }

    Text {
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.right: expandIcon.left
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        text: root.currentText.length > 0 ? root.currentText : root.placeholderText
        color: root.currentText.length > 0 ? Md3.onSurface : Md3.onSurfaceVariant
        font.family: Md3.fontFamily
        font.pixelSize: Md3.bodyLarge
        elide: Text.ElideRight
    }

    Md3Icon {
        id: expandIcon
        anchors.right: parent.right
        anchors.rightMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        name: "expand_more"
        size: 24
        color: Md3.onSurfaceVariant
        rotation: popup.opened ? 180 : 0
        Behavior on rotation { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        enabled: root.enabled
        hoverEnabled: true
        cursorShape: root.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: {
            root.forceActiveFocus();
            root.openPopup();
        }
    }

    Keys.enabled: root.enabled
    Keys.onSpacePressed: root.openPopup()
    Keys.onReturnPressed: root.openPopup()
    Keys.onEnterPressed: root.openPopup()
    Keys.onDownPressed: {
        if (popup.opened)
            root.moveHighlight(1);
        else
            root.openPopup();
    }
    Keys.onUpPressed: {
        if (popup.opened)
            root.moveHighlight(-1);
        else
            root.openPopup();
    }

    onXChanged: if (popup.opened) popup.updatePosition()
    onYChanged: if (popup.opened) popup.updatePosition()
    onWidthChanged: if (popup.opened) popup.updatePosition()
    onHeightChanged: if (popup.opened) popup.updatePosition()

    Popup {
        id: popup
        parent: Overlay.overlay
        width: Math.min(Math.max(root.width, 180),
                        Math.max(120, (parent ? parent.width : 320) - 16))
        padding: 6
        x: 0
        y: 0
        modal: false
        dim: false
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        function updatePosition() {
            const overlay = popup.parent;
            if (!overlay || !root.visible)
                return;
            const point = root.mapToItem(overlay, 0, 0);
            const overlayWidth = overlay.width || 0;
            const overlayHeight = overlay.height || 0;
            const popupWidth = popup.width;
            const popupHeight = popup.height;
            let px = point.x;
            if (overlayWidth > 0)
                px = Math.max(8, Math.min(px, Math.max(8, overlayWidth - popupWidth - 8)));
            let py = point.y + root.height + 4;
            if (overlayHeight > 0 && popupHeight > 0 && py + popupHeight > overlayHeight - 8) {
                const above = point.y - popupHeight - 4;
                if (above >= 8)
                    py = above;
                else
                    py = Math.max(8, Math.min(py, Math.max(8, overlayHeight - popupHeight - 8)));
            }
            popup.x = px;
            popup.y = py;
        }

        onAboutToShow: {
            if (root.searchable) {
                searchField.text = "";
                root.searchText = "";
            }
            const visible = root.filteredEntries;
            root.highlightedIndex = (root.currentIndex >= 0 && root.currentIndex < root.modelCount
                                     && root.displayPosition(root.currentIndex) >= 0)
                                    ? root.currentIndex
                                    : (visible.length > 0 ? visible[0].index : -1);
            updatePosition();
        }
        onOpened: {
            updatePosition();
            if (root.searchable)
                searchField.forceInputFocus();
            else
                popupList.forceActiveFocus();
            const position = root.displayPosition(root.highlightedIndex);
            if (position >= 0)
                popupList.positionViewAtIndex(position, ListView.Contain);
        }
        onWidthChanged: if (opened) updatePosition()
        onHeightChanged: if (opened) updatePosition()

        background: Rectangle {
            color: Md3.surfaceContainer
            radius: Md3.shapeExtraSmall
            border.width: 1
            border.color: Md3.outlineVariant
        }

        contentItem: ColumnLayout {
            spacing: root.searchable ? 4 : 0

            Components.SearchField {
                id: searchField
                visible: root.searchable
                Layout.fillWidth: true
                implicitHeight: 40
                placeholder: root.searchPlaceholder
                navigationKeysEnabled: root.searchable
                onTextChanged: root.searchText = text
                onAccepted: root.activateHighlighted()
                onNavigateUp: root.moveHighlight(-1)
                onNavigateDown: root.moveHighlight(1)
                onEscapeRequested: {
                    popup.close();
                    root.forceActiveFocus();
                }
            }

            ListView {
                id: popupList
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                visible: root.filteredEntries.length > 0
                implicitHeight: Math.min(contentHeight, 320)
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: root.filteredEntries
                spacing: 0
                focus: true
                keyNavigationEnabled: false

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
                        const visible = root.filteredEntries;
                        if (visible.length > 0)
                            root.setHighlighted(visible[0].index);
                        event.accepted = true;
                    } else if (event.key === Qt.Key_End) {
                        const visible = root.filteredEntries;
                        if (visible.length > 0)
                            root.setHighlighted(visible[visible.length - 1].index);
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
                    popup.close();
                    root.forceActiveFocus();
                    event.accepted = true;
                }

                delegate: Item {
                    id: entry

                    required property var modelData

                    readonly property int sourceIndex: modelData.index
                    readonly property string label: modelData.label

                    width: popup.availableWidth
                    height: 44
                    Accessible.role: Accessible.ListItem
                    Accessible.name: entry.label
                    Accessible.selected: entry.sourceIndex === root.currentIndex
                    Accessible.focusable: true
                    Accessible.onPressAction: {
                        popup.close();
                        root.selectIndex(entry.sourceIndex);
                        root.forceActiveFocus();
                    }

                    Rectangle {
                        anchors.fill: parent
                        radius: Md3.shapeExtraSmall
                        color: entry.sourceIndex === root.currentIndex ? Md3.secondaryContainer
                                                                       : (entry.sourceIndex === root.highlightedIndex
                                                                          || entryMouse.containsMouse
                                                                          ? Md3.surfaceContainerHighest : "transparent")
                    }

                    Text {
                        anchors.left: parent.left
                        anchors.leftMargin: 12
                        anchors.right: checkIcon.left
                        anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        text: entry.label
                        color: entry.sourceIndex === root.currentIndex ? Md3.onSecondaryContainer : Md3.onSurface
                        font.family: Md3.fontFamily
                        font.pixelSize: Md3.bodyMedium
                        font.weight: entry.sourceIndex === root.currentIndex ? Font.DemiBold : Font.Normal
                        elide: Text.ElideRight
                    }

                    Md3Icon {
                        id: checkIcon
                        anchors.right: parent.right
                        anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        visible: entry.sourceIndex === root.currentIndex
                        name: "check"
                        size: 18
                        color: Md3.onSecondaryContainer
                    }

                    MouseArea {
                        id: entryMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onEntered: root.highlightedIndex = entry.sourceIndex
                        onClicked: {
                            popup.close();
                            root.selectIndex(entry.sourceIndex);
                            root.forceActiveFocus();
                        }
                    }
                }
            }

            Text {
                visible: root.searchable && root.filteredEntries.length === 0
                Layout.fillWidth: true
                Layout.topMargin: 20
                Layout.bottomMargin: 20
                horizontalAlignment: Text.AlignHCenter
                text: root.emptyText
                color: Md3.onSurfaceVariant
                font.family: Md3.fontFamily
                font.pixelSize: Md3.bodyMedium
            }
        }
    }
}
