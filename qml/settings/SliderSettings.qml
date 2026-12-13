// SPDX-License-Identifier: GPL-3.0-or-later
// Settings > Slider Customization: how every volume bar looks and feels.
// The bar at the top is a real control: your microphone's volume.
import QtQuick
import "../controls"
import ".."

Page {
    id: page
    readonly property int si: bm.micStrip
    readonly property var s: { bm.revision; return bm.strip(si) }

    Card {
        width: page.innerWidth
        title: "Try it"; subtitle: "This bar is the real volume of “" + (page.s.label || "") + "”: changes are heard straight away"
        icon: "qrc:/assets/icons/mic.svg"
        HSlider {
            width: parent.width
            name: "Slider settings preview: microphone volume"
            value: page.s.fader; dimmed: page.s.mute; valueText: Theme.gain(page.s.gainDb)
            onMoved: (v) => bm.setStrip(page.si, "fader", v)
        }
        Text {
            width: parent.width; wrapMode: Text.WordWrap
            text: "Drag anywhere on the bar. " + (Theme.doubleClickReset ? "Double-click puts it back to 0 dB. " : "")
                  + "Shift-drag is " + Theme.fineFactor + "× finer; the wheel and arrow keys move it " + (Theme.wheelStep * 100).toFixed(1) + " % a step."
            color: Theme.textDim; font.family: Theme.font; font.pixelSize: Theme.fsSmall
        }
    }

    Card {
        width: page.innerWidth
        title: "Look"; icon: "qrc:/assets/icons/brush.svg"
        SettingRow {
            title: "Bar thickness"; description: "How thick the bars are at rest. They grow a little under the pointer."
            Segmented { model: [ { id: "slim", text: "Slim" }, { id: "regular", text: "Regular" }, { id: "bold", text: "Bold" } ]
                        current: bm.prefs.sliderSize; onPicked: (id) => bm.setPref("sliderSize", id) }
        }
        SettingRow {
            divider: false
            title: "Value bubble"; description: "Shows the value above the bar while you drag it."
            Switch { checked: bm.prefs.sliderBubble; onToggled: (v) => bm.setPref("sliderBubble", v) }
        }
    }

    Card {
        width: page.innerWidth
        title: "Feel"; icon: "qrc:/assets/icons/tune.svg"
        SettingRow {
            title: "Wheel and arrow-key step"; description: "How far one notch of the mouse wheel or one arrow key moves a bar."
            Segmented { model: [ { id: "fine", text: "Fine · 0.5 %" }, { id: "normal", text: "Normal · 1 %" }, { id: "coarse", text: "Coarse · 2 %" } ]
                        current: bm.prefs.wheelStep; onPicked: (id) => bm.setPref("wheelStep", id) }
        }
        SettingRow {
            title: "Fine adjustment with Shift"; description: "Holding Shift slows the bar down by this much, for tiny changes."
            Segmented { model: [ { id: "5", text: "5× finer" }, { id: "10", text: "10× finer" } ]
                        current: String(bm.prefs.fineFactor); onPicked: (id) => bm.setPref("fineFactor", Number(id)) }
        }
        SettingRow {
            divider: false
            title: "Double-click to reset"; description: "Double-clicking a bar returns it to its default (0 dB for volumes, centre for balance)."
            Switch { checked: bm.prefs.doubleClickReset; onToggled: (v) => bm.setPref("doubleClickReset", v) }
        }
    }
}
