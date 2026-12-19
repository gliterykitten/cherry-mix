// SPDX-License-Identifier: GPL-3.0-or-later
// A setting with a slider for one numeric token. The preview follows every
// move; a pause makes the change one undo step. Double-click: the default.
import QtQuick
import BunnyMix 1.0
import "../controls"
import ".."

SettingRow {
    id: row
    property string key
    property string unit: ""
    property var format: null          // function(value) -> text
    property int step: 1
    readonly property var spec: Studio.spec(key)
    readonly property real value: Studio.look[key]
    readonly property string testId: "studio-" + key
    HSlider {
        width: Math.max(180, Math.min(280, row.width * 0.42))
        from: row.spec.min; to: row.spec.max
        value: row.value
        defaultValue: row.spec.def
        valueText: row.format ? row.format(row.value) : Math.round(row.value) + row.unit
        readoutWidth: 64
        name: row.title
        onMoved: (v) => {
            Studio.set(row.key, Math.round(v / row.step) * row.step)
            settle.restart()
        }
    }
    Timer { id: settle; interval: 400; onTriggered: Studio.commit() }
}
