// SPDX-License-Identifier: GPL-3.0-or-later
// Horizontal level meter with peak hold (value/peak 0..1): a rounded pink
// bar, the held peak as a slim line inside it. Three plain rectangles, so it
// is cheap to redraw at meter rate.
import QtQuick
import ".."

Item {
    id: m
    property real value: 0
    property real peak: 0
    property real clipAt: 60 / 66     // 0 dBFS on the -60..+6 scale
    implicitWidth: 200
    implicitHeight: 7
    // The level arrives 60 times a second (30 with Balanced or Light). With
    // "Fluid" meter updates the bar also glides to each new value over one
    // update interval, so it follows a faster screen (120 or 144 Hz) too.
    // Only the drawing is smoothed: the audio and its timing are untouched.
    property real drawn: Math.max(0, Math.min(1, m.value))
    Behavior on drawn {
        enabled: Theme.motionScale > 0 && bm.prefs.meterRate === "fluid"
        NumberAnimation { duration: Math.round(1000 / bm.tickHz); easing.type: Easing.Linear }
    }
    Rectangle { anchors.fill: parent; radius: height / 2; color: Theme.trackBg }
    Rectangle {
        id: fill
        width: parent.width * m.drawn; height: parent.height; radius: height / 2
        visible: width > 0.5
        readonly property color topColor: m.value >= m.clipAt ? Theme.meterClip : Theme.meterHigh
        color: topColor
        gradient: Theme.meterGradient ? grad : null
        Gradient {
            id: grad
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: Theme.meterLow }
            GradientStop { position: 0.5; color: Theme.meterMid }
            GradientStop { position: 1; color: fill.topColor }
        }
    }
    Rectangle {
        visible: m.peak > 0.01
        x: Math.max(1, Math.min(parent.width - 3, parent.width * m.peak - 1)); width: 2
        height: Math.max(2, parent.height - 2); y: 1; radius: Theme.r(1)
        readonly property color holdColor: Theme.alpha(Theme.roseText, 0.6)   // worked out once, not per frame
        color: m.peak >= m.clipAt ? Theme.meterClip : holdColor
    }
}
