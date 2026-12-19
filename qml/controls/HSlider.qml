// SPDX-License-Identifier: GPL-3.0-or-later
// Horizontal bar slider: the value is a pink pill, followed after a small gap
// by the rest of the track as a second, paler pill. No knob, no dots. For volumes, pass the fader taper position (0..1, 0.75 ==
// 0 dB) with from 0, to 1, defaultValue 0.75.
//
// Feel: grab the bar anywhere. Near the fill's edge you take hold of the
// value where it is; elsewhere a press jumps there. While you drag, the fill
// edge stays exactly under the pointer and every move is sent at once (no
// smoothing between your hand and the audio). Anything that is not a drag
// (a click, double-click reset, wheel, keys, a profile load) applies the value
// immediately and only eases the picture there. The bar swells a little
// under the pointer and while pressed, and the value shows in a bubble.
//
// Precision: Shift-drag is 5x finer (and never jumps); wheel or arrow keys
// step 1 % (Shift: a fifth of that); Page Up/Down 10 %; double-click or Home
// resets. Bar size, the bubble, the steps, the Shift factor and double-click
// reset follow Settings > Slider Customization (Theme). Nothing animates
// while idle.
import QtQuick
import ".."

Item {
    id: s
    property real from: 0
    property real to: 1
    property real value: 0.75
    property real defaultValue: 0.75
    property real origin: from            // where the fill starts (balance: 0, the centre)
    property string valueText: ""         // e.g. "-6.0 dB"; shown on the right and in the bubble
    property int readoutWidth: valueText.length > 0 ? 62 : 0
    property string name: ""              // what it controls, for screen readers and tests
    property color accent: Theme.sliderFill
    property color accentSoft: Theme.pink
    property bool dimmed: false
    signal moved(real value)
    implicitWidth: 240
    implicitHeight: 32
    activeFocusOnTab: true
    z: ma.pressed ? 20 : 0
    Accessible.role: Accessible.Slider
    Accessible.name: name
    Accessible.description: valueText

    // Where values 0 and 1 are on screen, in window coordinates (tests).
    function trackGeometry() {
        const a = area.mapToItem(null, 0, area.height / 2)
        return { x0: a.x, x1: a.x + area.width, y: a.y }
    }
    function clamp01(n) { return Math.max(0, Math.min(1, n)) }
    function toNorm(v) { return clamp01((v - from) / (to - from)) }
    function send(n) { s.moved(from + clamp01(n) * (to - from)) }

    readonly property real norm: toNorm(value)
    readonly property real originNorm: toNorm(origin)
    readonly property bool engaged: ma.pressed || ma.containsMouse

    // Where the fill edge is drawn: the pointer while dragging (instant), the
    // value otherwise (eased).
    property real pos: ma.dragging ? ma.dragNorm : norm
    Behavior on pos {
        enabled: !ma.dragging
        NumberAnimation { duration: Math.round(160 * Theme.motionScale); easing.type: Easing.OutCubic }
    }

    Item {
        id: area
        anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom
        anchors.right: readout.left; anchors.rightMargin: s.readoutWidth > 0 ? 12 : 0
        readonly property real edgeX: s.pos * width

        Rectangle {   // keyboard focus ring
            anchors.fill: bar; anchors.margins: -3
            radius: height / 2
            color: "transparent"
            border.color: Theme.alpha(Theme.focus, 0.7); border.width: 1.5
            opacity: s.activeFocus && !ma.containsMouse && !ma.pressed ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: Theme.fast } }
        }

        // The bar: a pink pill for the value, a small gap, then the rest of the
        // track as its own pill (balance draws a pill on each side).
        Item {
            id: bar
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width
            height: Theme.sliderBar + (ma.pressed ? 3 : (ma.containsMouse ? 2 : 0))
            Behavior on height { NumberAnimation { duration: Math.round(160 * Theme.motionScale); easing.type: Easing.OutCubic } }
            readonly property real radius: height / 2
            readonly property real gap: 3
            readonly property real a: Math.min(s.originNorm, s.pos) * width       // value span, px
            readonly property real b: Math.max(s.originNorm, s.pos) * width
            readonly property bool hasValue: b - a > 0.5

            Rectangle {   // the track before the value (balance left of the centre)
                readonly property real w: (bar.hasValue ? bar.a - bar.gap : bar.a)
                visible: w > 1
                x: 0; width: Math.max(w, 0); height: parent.height
                radius: Math.min(height / 2, width / 2)
                color: Theme.trackBg
            }
            Rectangle {   // the value
                x: bar.a
                width: Math.max(bar.hasValue ? Math.min(parent.height, parent.width) : 0, bar.b - bar.a)
                height: parent.height; radius: height / 2
                color: s.engaged ? Qt.darker(s.accent, 1.05) : s.accent
                // Customize > UI Appearance > Slider fill: from the paler colour to the accent
                gradient: Theme.sliderGradient ? fillGrad : null
                Gradient {
                    id: fillGrad
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: s.accentSoft }
                    GradientStop { position: 1; color: s.engaged ? Qt.darker(s.accent, 1.05) : s.accent }
                }
                opacity: s.dimmed ? 0.4 : 1
                Behavior on opacity { NumberAnimation { duration: Theme.normal } }
                Behavior on color { ColorAnimation { duration: Theme.fast } }
            }
            Rectangle {   // the track after the value
                readonly property real x0: bar.hasValue ? Math.max(bar.b, bar.a + parent.height) + bar.gap : bar.b
                visible: parent.width - x0 > 1
                x: x0; width: Math.max(0, parent.width - x0); height: parent.height
                radius: Math.min(height / 2, width / 2)
                color: Theme.trackBg
            }
        }

        Rectangle {   // value bubble while pressed
            visible: opacity > 0 && s.valueText.length > 0 && Theme.sliderBubble
            opacity: ma.pressed ? 1 : 0
            scale: ma.pressed ? 1 : 0.85
            Behavior on opacity { NumberAnimation { duration: Theme.fast } }
            Behavior on scale { NumberAnimation { duration: Theme.fast; easing.type: Easing.OutBack } }
            width: bubbleText.implicitWidth + 18; height: 24; radius: 12
            x: Math.max(-6, Math.min(area.width - width + 6, area.edgeX - width / 2))
            y: bar.y - height - 7
            color: Theme.roseText
            SoftShadow { radius: Theme.r(12); lift: 2; strength: 0.8 }
            Text { id: bubbleText; anchors.centerIn: parent; text: s.valueText; color: Theme.onStrong
                   font.family: Theme.labelFont; font.pixelSize: Theme.fsSmall; font.weight: Theme.wStrong }
        }

        MouseArea {
            id: ma
            anchors.fill: parent
            anchors.topMargin: -4; anchors.bottomMargin: -4
            hoverEnabled: true
            cursorShape: pressed ? Qt.ClosedHandCursor : Qt.PointingHandCursor
            preventStealing: true
            property bool dragging: false
            property real dragNorm: 0
            property real pressX: 0
            property real pressNorm: 0
            onPressed: (e) => {
                s.forceActiveFocus()
                pressX = e.x
                const fine = (e.modifiers & Qt.ShiftModifier) !== 0
                const nearEdge = Math.abs(e.x - area.edgeX) <= 8
                // take hold of the value near its edge (or with Shift); jump elsewhere
                pressNorm = (nearEdge || fine) ? s.norm : s.clamp01(e.x / area.width)
                dragNorm = pressNorm
                if (!nearEdge && !fine) s.send(pressNorm)
            }
            onPositionChanged: (e) => {
                if (!pressed) return
                if (!dragging && Math.abs(e.x - pressX) < 2) return
                const k = (e.modifiers & Qt.ShiftModifier) ? 1 / Theme.fineFactor : 1
                dragNorm = s.clamp01(pressNorm + k * (e.x - pressX) / area.width)
                dragging = true
                s.send(dragNorm)
            }
            onReleased: {
                dragging = false
                console.info(Theme.uiLog, "released|" + s.name + "|" + s.value.toFixed(4) + "|"
                             + Math.round(area.mapToItem(null, area.edgeX, 0).x) + "|" + s.valueText)
            }
            onCanceled: dragging = false
            onDoubleClicked: if (Theme.doubleClickReset) s.moved(s.defaultValue)
            onWheel: (w) => {
                if (Theme.wheelLatched()) { w.accepted = false; return }   // the page is scrolling
                const k = (w.modifiers & Qt.ShiftModifier) ? Theme.wheelStep / Theme.fineFactor : Theme.wheelStep
                const steps = (w.angleDelta.y !== 0 ? w.angleDelta.y : w.angleDelta.x) / 120
                s.send(s.norm + steps * k)
            }
        }
    }

    Keys.onPressed: (e) => {
        const fine = (e.modifiers & Qt.ShiftModifier) ? Theme.wheelStep / Theme.fineFactor : Theme.wheelStep
        if (e.key === Qt.Key_Left || e.key === Qt.Key_Down) s.send(s.norm - fine)
        else if (e.key === Qt.Key_Right || e.key === Qt.Key_Up) s.send(s.norm + fine)
        else if (e.key === Qt.Key_PageDown) s.send(s.norm - 0.1)
        else if (e.key === Qt.Key_PageUp) s.send(s.norm + 0.1)
        else if (e.key === Qt.Key_Home) s.moved(s.defaultValue)
        else return
        e.accepted = true
    }

    Rectangle {   // the current value, always visible
        id: readout
        visible: s.readoutWidth > 0
        anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
        width: s.readoutWidth; height: 22; radius: 11
        color: ma.pressed ? Theme.pink : Theme.baby
        border.color: ma.pressed ? Theme.alpha(s.accent, 0.5) : Theme.lineSoft
        Behavior on color { ColorAnimation { duration: Theme.fast } }
        Text { anchors.centerIn: parent; text: s.valueText
               color: s.dimmed ? Theme.textDim : Theme.roseText
               font.family: Theme.labelFont; font.pixelSize: Theme.fsSmall + 1; font.weight: Theme.wStrong }
    }
}
