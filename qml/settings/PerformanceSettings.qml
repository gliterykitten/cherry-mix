// SPDX-License-Identifier: GPL-3.0-or-later
// Settings > Performance: renderer, meter rate, the live bar, and what
// Cherry is using right now.
import QtQuick
import "../controls"
import ".."

Page {
    id: page
    property real mem: 0
    property real cpu: 0
    readonly property bool restartNeeded: bm.prefs.renderer !== bm.rendererChoiceAtStart
    Timer {   // live numbers while this page is open
        interval: 2000; running: true; repeat: true; triggeredOnStart: true
        onTriggered: { page.mem = bm.memoryMb(); page.cpu = bm.cpuPercent() }
    }

    Card {
        width: page.innerWidth
        title: "Right now"; icon: "qrc:/assets/icons/gauge.svg"
        Grid {
            id: stats
            readonly property int n: Math.max(2, Math.min(4, Math.floor(width / 170)))
            width: parent.width; columns: n; spacing: 12
            Repeater {
                model: [
                    { k: "CPU (this app)", v: page.cpu.toFixed(1) + " %" },
                    { k: "Memory", v: page.mem > 0 ? page.mem.toFixed(0) + " MB" : "—" },
                    { k: "Audio DSP load", v: (bm.dspLoad * 100).toFixed(1) + " %" },
                    { k: "Renderer", v: bm.renderer === "gpu" ? "GPU" : (bm.renderer === "software" ? "Software" : "From environment") } ]
                Rectangle {
                    required property var modelData
                    width: (stats.width - (stats.n - 1) * 12) / stats.n; height: 64; radius: 14
                    color: Theme.alpha(Theme.baby, 0.7); border.color: Theme.lineSoft
                    Column {
                        x: 14; anchors.verticalCenter: parent.verticalCenter; spacing: 2
                        Text { text: modelData.v; color: Theme.plum; font.family: Theme.display; font.pixelSize: Theme.fsPage; font.weight: Font.DemiBold }
                        Text { text: modelData.k; color: Theme.textDim; font.family: Theme.font; font.pixelSize: Theme.fsSmall }
                    }
                }
            }
        }
        Text { width: parent.width; wrapMode: Text.WordWrap
               text: "CPU is measured over the last two seconds for the whole app, audio included; 100 % is one core."
               color: Theme.textDim; font.family: Theme.font; font.pixelSize: Theme.fsSmall }
    }

    Card {
        width: page.innerWidth
        title: "Drawing"; icon: "qrc:/assets/icons/app.svg"
        SettingRow {
            title: "Renderer"
            description: "Automatic uses Qt's software renderer: it only redraws what changes and works on every computer. Try GPU if the window feels slow on a very large screen; if it opens white, switch back."
                         + (bm.renderer === "environment" ? " QT_QUICK_BACKEND is set, so it decides for now." : "")
            Segmented { model: [ { id: "auto", text: "Automatic" }, { id: "gpu", text: "GPU" }, { id: "software", text: "Software" } ]
                        current: bm.prefs.renderer; onPicked: (id) => bm.setPref("renderer", id) }
        }
        Rectangle {
            visible: page.restartNeeded
            width: parent.width; height: 50; radius: 14
            color: Theme.alpha(Theme.pink, 0.45); border.color: Theme.alpha(Theme.hot, 0.5)
            Text { x: 16; anchors.verticalCenter: parent.verticalCenter; width: parent.width - rb.width - 44; wrapMode: Text.WordWrap
                   text: "The new renderer is used after Cherry restarts."
                   color: Theme.text; font.family: Theme.font; font.pixelSize: Theme.fsSmall + 1; font.weight: Font.DemiBold }
            IconButton { id: rb; anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter
                         primary: true; icon: "qrc:/assets/icons/refresh.svg"; text: "Restart Cherry"; onClicked: bm.restartApp() }
        }
        SettingRow {
            title: "Meter updates"
            description: bm.prefs.meterRate === "light" ? "Meters and the live bar redraw 15 times a second: less CPU, a little less fluid."
                         : bm.prefs.meterRate === "fluid" ? "Level bars glide at your screen's frame rate between updates: the smoothest, at about twice the drawing work."
                         : "Meters and the live bar redraw 30 times a second while something moves."
            Segmented { model: [ { id: "fluid", text: "Fluid" }, { id: "smooth", text: "Smooth · 30/s" }, { id: "light", text: "Light · 15/s" } ]
                        current: bm.prefs.meterRate; onPicked: (id) => bm.setPref("meterRate", id) }
        }
        SettingRow {
            divider: false
            title: "Live microphone bar"; description: "The wave or spectrum along the bottom of the main window."
            Switch { checked: bm.prefs.micBar; onToggled: (v) => bm.setPref("micBar", v) }
        }
    }

    Card {
        width: page.innerWidth
        title: "Always on"; icon: "qrc:/assets/icons/heart.svg"
        Text {
            width: parent.width; wrapMode: Text.WordWrap; lineHeight: 1.15
            text: "Cherry already stops drawing while its windows are hidden or minimised, and goes quiet when nothing on screen changes. None of these settings touch the audio itself: the engine, its buffer and its latency stay the same."
            color: Theme.textSoft; font.family: Theme.font; font.pixelSize: Theme.fs
        }
    }
}
