// SPDX-License-Identifier: GPL-3.0-or-later
// One labelled setting: a title and a short explanation on the left, its
// control on the right, a hairline underneath.
import QtQuick
import ".."

Item {
    id: r
    property string title
    property string description
    property bool divider: true
    property bool enabledRow: true
    default property alias control: slot.data
    width: parent ? parent.width : 400
    implicitHeight: Math.max(34, txt.implicitHeight + 12, slot.childrenRect.height + 8)
    opacity: enabledRow ? 1 : Theme.disabledOpacity

    Column {
        id: txt
        anchors.left: parent.left; anchors.right: slot.left; anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        spacing: 1
        Text { width: parent.width; text: r.title; color: Theme.text; wrapMode: Text.WordWrap
               font.family: Theme.font; font.pixelSize: Theme.fs; font.weight: Theme.wMedium }
        Text { visible: r.description.length > 0; width: parent.width; text: r.description; wrapMode: Text.WordWrap
               color: Theme.textDim; font.family: Theme.labelFont; font.weight: Theme.wLabel; font.pixelSize: Theme.fsSmall; lineHeight: 1.0 }
    }
    Item {
        id: slot
        anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
        width: childrenRect.width; height: childrenRect.height
    }
    Rectangle {
        visible: r.divider
        anchors.bottom: parent.bottom; width: parent.width; height: 1
        color: Theme.lineSoft
    }
}
