// SPDX-License-Identifier: GPL-3.0-or-later
// "Editing: [Microphone] [Input 2] …" — picks the channel the voice pages edit.
import QtQuick
import "."
import "controls"

Row {
    id: cp
    property bool hardwareOnly: false
    property string label: "Editing"
    spacing: 12
    readonly property var items: {
        bm.revision
        const n = cp.hardwareOnly ? bm.hwCount : bm.stripCount
        const out = []
        for (let i = 0; i < n; ++i) out.push({ id: String(i), text: bm.strip(i).label })
        return out
    }
    Text { text: cp.label; color: Theme.textDim; font.family: Theme.labelFont; font.pixelSize: Theme.fsSmall
           font.weight: Theme.wStrong; anchors.verticalCenter: parent.verticalCenter }
    Segmented {
        model: cp.items
        current: String(bm.selectedStrip)
        itemHeight: 28
        onPicked: (id) => bm.selectedStrip = Number(id)
    }
}
