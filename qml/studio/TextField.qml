// SPDX-License-Identifier: GPL-3.0-or-later
// A one-line text box. `accepted` fires on Enter.
import QtQuick
import "../controls"
import ".."

Rectangle {
    id: f
    property alias text: inp.text
    property string placeholder: ""
    property int maximumLength: 200
    property bool mono: false
    signal accepted(string text)
    implicitWidth: 220; implicitHeight: Theme.ctl(28)
    radius: Theme.r(9)
    color: inp.activeFocus ? Theme.panel : Theme.alpha(Theme.well, 0.7)
    border.color: inp.activeFocus ? Theme.focus : Theme.lineSoft
    border.width: Math.max(1, Theme.border)
    Behavior on color { ColorAnimation { duration: Theme.fast } }
    function focusInput() { inp.forceActiveFocus(); inp.selectAll() }
    TextInput {
        id: inp
        anchors.left: parent.left; anchors.right: parent.right; anchors.leftMargin: 10; anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        maximumLength: f.maximumLength; clip: true; selectByMouse: true
        color: Theme.text; font.family: f.mono ? "monospace" : Theme.font; font.pixelSize: Theme.fs; font.weight: Theme.wBody
        selectionColor: Theme.pink; selectedTextColor: Theme.onAccent
        onAccepted: f.accepted(text)
        Text {
            visible: !inp.text.length && !inp.activeFocus
            anchors.verticalCenter: parent.verticalCenter
            text: f.placeholder; color: Theme.textFaint
            font.family: Theme.labelFont; font.pixelSize: Theme.fsSmall; font.weight: Theme.wLabel
        }
    }
    Accessible.role: Accessible.EditableText
    Accessible.name: placeholder
}
