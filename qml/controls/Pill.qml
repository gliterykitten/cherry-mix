// SPDX-License-Identifier: GPL-3.0-or-later
// Toggle "pill" button used for routing (A1/B1), mute, solo, mono, presets.
import QtQuick
import ".."

Rectangle {
    id: p
    property string text: ""
    property bool checked: false
    property bool checkable: true
    property color accent: Theme.pink        // fill when checked
    property color textOn: Theme.onAccent
    property int fontSize: Theme.fsTiny
    property string tip: ""
    signal clicked()

    implicitWidth: Math.max(28, label.implicitWidth + 18)
    implicitHeight: 24
    radius: height / 2
    color: checked ? accent : (ma.containsMouse ? Theme.raised : Theme.panel)
    border.color: checked ? Qt.darker(accent, 1.12) : (ma.containsMouse ? Theme.alpha(Theme.hot, 0.45) : Theme.line)
    scale: ma.pressed ? 0.95 : 1
    Behavior on color { ColorAnimation { duration: Theme.fast } }
    Behavior on scale { NumberAnimation { duration: 90 } }

    Text {
        id: label
        anchors.centerIn: parent
        text: p.text
        color: p.checked ? p.textOn : Theme.textSoft
        font.family: Theme.font; font.pixelSize: p.fontSize; font.weight: Font.DemiBold
        font.letterSpacing: 0.4
    }
    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: p.clicked()
    }
    ToolTipLite { text: p.tip; shown: ma.containsMouse && p.tip.length > 0 }
}
