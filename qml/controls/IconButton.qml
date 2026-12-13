// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import ".."

Rectangle {
    id: b
    property string icon: ""
    property string text: ""
    property string tip: ""
    property bool active: false
    property bool primary: false          // filled pink call-to-action
    property int iconSize: 14
    signal clicked()
    implicitWidth: text.length ? row.implicitWidth + 20 : 28
    implicitHeight: 28
    radius: 8
    color: primary ? (ma.containsMouse ? Theme.hot : Theme.pink)
         : active ? Theme.baby
         : (ma.containsMouse ? Theme.raised : Theme.panel)
    border.color: primary ? Theme.alpha(Theme.hot, 0.8) : (active ? Theme.alpha(Theme.hot, 0.55) : Theme.line)
    scale: ma.pressed ? 0.96 : 1
    Behavior on color { ColorAnimation { duration: Theme.fast } }
    Behavior on scale { NumberAnimation { duration: 90 } }
    SoftShadow { radius: b.radius; lift: 2; strength: ma.containsMouse ? 1.2 : 0.7 }
    Row {
        id: row
        anchors.centerIn: parent
        spacing: 7
        Image {
            visible: b.icon.length > 0
            source: b.icon
            width: b.iconSize; height: b.iconSize
            sourceSize: Qt.size(b.iconSize * 2, b.iconSize * 2)
            anchors.verticalCenter: parent.verticalCenter
        }
        Text {
            visible: b.text.length > 0
            text: b.text
            color: Theme.text
            font.family: Theme.font; font.pixelSize: Theme.fsSmall; font.weight: Font.DemiBold
            anchors.verticalCenter: parent.verticalCenter
        }
    }
    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: b.clicked()
    }
    ToolTipLite { text: b.tip; shown: ma.containsMouse && b.tip.length > 0 }
}
