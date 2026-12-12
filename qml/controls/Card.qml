// SPDX-License-Identifier: GPL-3.0-or-later
// White rounded card with an optional header (icon, title, subtitle, extra
// controls on the right). Children stack vertically in the body.
import QtQuick
import ".."

Rectangle {
    id: card
    property string title: ""
    property string subtitle: ""
    property string icon: ""
    property color accent: Theme.pink
    property int pad: Theme.pad
    property int spacing: 8
    default property alias content: body.data
    property alias headerRight: right.data
    property string decor: ""          // a small pencil doodle in the top-right corner (only when the header has no controls)
    implicitHeight: col.implicitHeight + 2 * pad
    radius: Theme.radius
    color: Theme.panel
    border.color: Theme.lineSoft
    SoftShadow { radius: card.radius; strength: 0.8; lift: 2 }
    Image {
        visible: card.decor.length > 0 && right.children.length === 0
        source: visible ? card.decor : ""
        width: 40; height: 19; sourceSize: Qt.size(108, 52)
        fillMode: Image.PreserveAspectFit
        anchors.right: parent.right; anchors.top: parent.top; anchors.rightMargin: 12; anchors.topMargin: 10
        rotation: -6; opacity: 0.9
        asynchronous: true
    }

    Column {
        id: col
        x: card.pad; y: card.pad
        width: card.width - 2 * card.pad
        spacing: card.spacing
        Item {
            visible: card.title.length > 0
            width: parent.width
            height: Math.max(24, head.implicitHeight)
            Row {
                id: head
                spacing: 9
                anchors.verticalCenter: parent.verticalCenter
                Rectangle {
                    visible: card.icon.length > 0
                    width: 24; height: width; radius: 7
                    color: Theme.alpha(card.accent, 0.5)
                    anchors.verticalCenter: parent.verticalCenter
                    Image { anchors.centerIn: parent; source: card.icon; width: 13; height: width; sourceSize: Qt.size(36, 36) }
                }
                Column {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 0
                    Text { text: card.title; color: Theme.text; font.family: Theme.display; font.pixelSize: Theme.fsCard
                           font.weight: Font.DemiBold }
                    Text { visible: card.subtitle.length > 0; text: card.subtitle; color: Theme.textDim
                           font.family: Theme.font; font.pixelSize: Theme.fsSmall
                           width: Math.min(implicitWidth, col.width - 60 - right.width); elide: Text.ElideRight }
                }
            }
            Row {
                id: right
                spacing: 8
                anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
            }
        }
        Column {
            id: body
            width: parent.width
            spacing: card.spacing
        }
    }
}
