// SPDX-License-Identifier: GPL-3.0-or-later
// A small editable name (channel and output names). Applies on Enter or when
// it loses focus.
import QtQuick
import "../controls"
import ".."

Rectangle {
    id: f
    property string value
    property string prefix: ""
    signal edited(string text)
    width: 210; height: 28; radius: Theme.r(9)
    color: inp.activeFocus ? Theme.panel : Theme.alpha(Theme.well, 0.7)
    border.color: inp.activeFocus ? Theme.hot : Theme.lineSoft
    Behavior on color { ColorAnimation { duration: Theme.fast } }
    Text { id: pre; visible: f.prefix.length > 0; x: 10; anchors.verticalCenter: parent.verticalCenter; text: f.prefix
           color: Theme.textDim; font.family: Theme.labelFont; font.weight: Theme.wLabel; font.pixelSize: Theme.fsSmall + 1 }
    TextInput {
        id: inp
        anchors.left: pre.visible ? pre.right : parent.left; anchors.leftMargin: pre.visible ? 5 : 10
        anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter
        text: f.value; maximumLength: 24; clip: true; selectByMouse: true
        color: Theme.text; font.family: Theme.labelFont; font.pixelSize: Theme.fsSmall + 1; font.weight: Theme.wStrong
        selectionColor: Theme.pink; selectedTextColor: Theme.text
        onEditingFinished: if (text.trim().length && text !== f.value) f.edited(text)
    }
    Accessible.role: Accessible.EditableText
    Accessible.name: "Name"
}
