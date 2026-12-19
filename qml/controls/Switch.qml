// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import ".."

Rectangle {
    id: s
    property bool checked: false
    property color accent: Theme.sliderFill
    signal toggled(bool on)
    implicitWidth: Theme.ctl(36); implicitHeight: Theme.ctl(20)
    radius: height / 2
    color: checked ? accent : Theme.well
    border.color: checked ? Qt.darker(accent, 1.1) : Theme.line
    Behavior on color { ColorAnimation { duration: Theme.normal } }
    Rectangle {
        width: s.height - 4; height: width; radius: width / 2
        y: 2
        x: s.checked ? s.width - width - 2 : 2
        color: Theme.thumb
        border.color: s.checked ? Theme.alpha(Theme.line, 0) : Theme.line
        Behavior on x { NumberAnimation { duration: Theme.normal; easing.type: Easing.OutCubic } }
    }
    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: s.toggled(!s.checked)
    }
}
