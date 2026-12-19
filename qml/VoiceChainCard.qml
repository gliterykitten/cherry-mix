// SPDX-License-Identifier: GPL-3.0-or-later
// The voice chain of one channel: presets, and every module in processing
// order with its on switch, move earlier / later, and "Adjust" (opens the
// module's page). Used by the Microphone page and Settings > Audio Processing.
import QtQuick
import "."
import "controls"

Card {
    id: vc
    readonly property int strip: bm.selectedStrip   // the channel picked in ChannelPicker
    signal adjust(string page)   // a main-window page id: noise | eq | effects
    readonly property var about: ({
        highpass: { d: "Removes rumble, desk thumps and breath pops", page: "eq" },
        denoise: { d: "AI noise removal for fans, keyboards and hiss", page: "noise" },
        gate: { d: "Silences the mic between your words", page: "noise" },
        expander: { d: "Gently lowers the background between words", page: "noise" },
        agc: { d: "Keeps your level steady when you move", page: "effects" },
        eq: { d: "Shapes the tone of your voice", page: "eq" },
        deesser: { d: "Tames sharp S and T sounds", page: "eq" },
        compressor: { d: "Evens out loud and quiet moments", page: "effects" },
        reverb: { d: "Adds a sense of room", page: "effects" },
        limiter: { d: "Makes sure your voice never clips", page: "effects" }
    })
    readonly property var order: { bm.revision; return bm.chainOrder(strip) }
    readonly property var tel: bm.selectedTelemetry
    title: "Voice chain"; subtitle: "Runs top to bottom · " + (vc.tel.latencyMs || 0).toFixed(1) + " ms processing delay"
    icon: Theme.icon("sparkle")
    headerRight: [
        Text { text: "Presets"; color: Theme.textDim; font.family: Theme.labelFont; font.weight: Theme.wLabel; font.pixelSize: Theme.fsSmall; anchors.verticalCenter: parent.verticalCenter },
        Repeater {
            model: [ { id: "natural", t: "Natural" }, { id: "broadcast", t: "Broadcast" }, { id: "noisy", t: "Noisy room" }, { id: "bypass", t: "Bypass all" } ]
            Pill { required property var modelData; text: modelData.t; checkable: false; anchors.verticalCenter: parent.verticalCenter
                   onClicked: bm.applyVoicePreset(vc.strip, modelData.id) }
        }
    ]
    Repeater {
        model: vc.order
        Rectangle {
            id: row
            required property string modelData
            required property int index
            readonly property var m: { bm.revision; return bm.module(vc.strip, modelData) }
            readonly property bool on: m.on === true
            width: parent.width; height: 52; radius: Theme.r(14)
            color: on ? Theme.panelHi : (hov.containsMouse ? Theme.alpha(Theme.panelHi, 0.6) : Theme.alpha(Theme.panelHi, 0))
            border.color: on ? Theme.alpha(Theme.hot, 0.35) : Theme.lineSoft
            MouseArea { id: hov; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.NoButton }
            Text { id: num; x: 14; width: 20; anchors.verticalCenter: parent.verticalCenter; text: row.index + 1
                   color: Theme.textFaint; font.family: Theme.display; font.pixelSize: Theme.fsCard; font.weight: Theme.wHeading }
            Switch { id: sw; anchors.left: num.right; anchors.leftMargin: 6; anchors.verticalCenter: parent.verticalCenter
                     checked: row.on; onToggled: (v) => bm.setModuleParam(vc.strip, row.modelData, "on", v) }
            Column {
                anchors.left: sw.right; anchors.leftMargin: 14; anchors.verticalCenter: parent.verticalCenter
                anchors.right: tools.left; anchors.rightMargin: 12
                Text { text: bm.moduleName(row.modelData); color: row.on ? Theme.text : Theme.textDim
                       font.family: Theme.font; font.pixelSize: Theme.fs; font.weight: Theme.wStrong }
                Text { width: parent.width; elide: Text.ElideRight; text: (vc.about[row.modelData] || {}).d || ""
                       color: Theme.textDim; font.family: Theme.labelFont; font.weight: Theme.wLabel; font.pixelSize: Theme.fsTiny }
            }
            Row {
                id: tools
                anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter
                spacing: 6
                IconButton { width: 30; height: 30; iconSize: 13; icon: Theme.icon("left"); rotation: 90; tip: "Earlier in the chain"
                             opacity: row.index > 0 ? 1 : 0.3; onClicked: if (row.index > 0) bm.moveModule(vc.strip, row.index, row.index - 1) }
                IconButton { width: 30; height: 30; iconSize: 13; icon: Theme.icon("right"); rotation: 90; tip: "Later in the chain"
                             opacity: row.index < vc.order.length - 1 ? 1 : 0.3
                             onClicked: if (row.index < vc.order.length - 1) bm.moveModule(vc.strip, row.index, row.index + 1) }
                IconButton { height: 30; text: "Adjust"; onClicked: vc.adjust((vc.about[row.modelData] || {}).page || "mic") }
            }
        }
    }
}
