// SPDX-License-Identifier: GPL-3.0-or-later
// Segmented control: model [{ id, text, icon? }], `current` is an id.
import QtQuick
import ".."

Rectangle {
    id: seg
    property var model: []
    property string current: ""
    property int itemHeight: Theme.ctl(22)
    signal picked(string id)
    implicitWidth: row.implicitWidth + 6
    implicitHeight: itemHeight + 6
    radius: height / 2
    color: Theme.well
    Row {
        id: row
        x: 3; y: 3
        Repeater {
            model: seg.model
            Rectangle {
                required property var modelData
                readonly property bool on: modelData.id === seg.current
                width: Math.max(seg.itemHeight + 8, lbl.implicitWidth + (ic.visible ? 22 : 0) + 22)
                height: seg.itemHeight; radius: height / 2
                color: on ? Theme.panel : (ma.pressed ? Theme.pressed : (ma.containsMouse ? Theme.alpha(Theme.panel, 0.55) : Theme.alpha(Theme.panel, 0)))
                border.color: on ? Theme.alpha(Theme.hot, 0.55) : Theme.alpha(Theme.hot, 0)
                Behavior on color { ColorAnimation { duration: Theme.fast } }
                Row {
                    anchors.centerIn: parent
                    spacing: 6
                    Image { id: ic; visible: (modelData.icon || "").length > 0; source: modelData.icon || ""
                            width: 13; height: 13; sourceSize: Qt.size(26, 26); anchors.verticalCenter: parent.verticalCenter
                            opacity: on ? 1 : 0.65 }
                    Text { id: lbl; text: modelData.text || ""; visible: text.length > 0
                           color: on ? Theme.roseText : Theme.textDim
                           font.family: Theme.buttonFont; font.pixelSize: Theme.fsButton; font.weight: Theme.wButton
                           anchors.verticalCenter: parent.verticalCenter }
                }
                MouseArea { id: ma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: seg.picked(modelData.id) }
            }
        }
    }
}
