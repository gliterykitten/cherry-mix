// SPDX-License-Identifier: GPL-3.0-or-later
// Audio Mixer: every channel as a horizontal card, grouped by what it is.
import QtQuick
import "../controls"
import ".."

Page {
    id: mixer
    readonly property int n: columns(400)

    component Section: Text {
        color: Theme.textDim; font.family: Theme.font; font.pixelSize: Theme.fsTiny
        font.weight: Font.Bold; font.letterSpacing: 0.9
        topPadding: 4
    }

    Section { text: "MICROPHONES & HARDWARE INPUTS" }
    Grid {
        columns: mixer.n; spacing: Theme.gap; width: mixer.innerWidth
        Repeater { model: bm.hwCount; ChannelCard { required property int index; si: index; width: mixer.colWidth(mixer.n) } }
    }
    Section { text: "APP CHANNELS · apps play into these Cherry devices" }
    Grid {
        columns: mixer.n; spacing: Theme.gap; width: mixer.innerWidth
        Repeater { model: bm.virtualCount; ChannelCard { required property int index; si: bm.hwCount + index; width: mixer.colWidth(mixer.n) } }
    }
    Section { text: "WHAT YOU HEAR · outputs" }
    Grid {
        columns: mixer.n; spacing: Theme.gap; width: mixer.innerWidth
        Repeater { model: bm.aCount; OutputCard { required property int index; bi: index; width: mixer.colWidth(mixer.n) } }
    }
    Section { text: "WHAT OTHERS HEAR · virtual microphones" }
    Grid {
        columns: mixer.n; spacing: Theme.gap; width: mixer.innerWidth
        Repeater { model: bm.bCount; OutputCard { required property int index; bi: bm.aCount + index; width: mixer.colWidth(mixer.n) } }
    }
}
