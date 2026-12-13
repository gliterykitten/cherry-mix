// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import ".."

Rectangle {
    id: s
    property bool checked: false
    property color accent: Theme.hot
    signal toggled(bool on)
    implicitWidth: 36; implicitHeight: 20
    radius: 10
    color: checked ? accent : Theme.well
    border.color: checked ? Qt.darker(accent, 1.1) : Theme.line
    Behavior on color { ColorAnimation { duration: Theme.normal } }
    Rectangle {
        width: 16; height: 16; radius: 8
        y: 2
        x: s.checked ? s.width - width - 2 : 2
        color: "#ffffff"
        border.color: s.checked ? Theme.alpha(Theme.line, 0) : Theme.line
        Behavior on x { NumberAnimation { duration: Theme.normal; easing.type: Easing.OutCubic } }
    }
    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: s.toggled(!s.checked)
    }
}
