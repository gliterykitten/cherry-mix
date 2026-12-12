// SPDX-License-Identifier: GPL-3.0-or-later
// Smooth mouse-wheel scrolling for a Flickable. Qt moves the content in one
// jump per wheel notch; here each notch glides there instead (OutCubic), and
// quick notches add up. Touchpads keep Qt's own handling, which already
// follows the fingers. Controls under the pointer that use the wheel (bars,
// knobs) still get it first. With animations off, Qt's jump is used.
import QtQuick
import ".."

WheelHandler {
    id: h
    required property Flickable flick
    property real step: 120              // pixels per notch, the same distance as before
    property real goal: 0
    acceptedDevices: PointerDevice.Mouse
    enabled: Theme.motionScale > 0
    target: null
    onWheel: (ev) => {
        const max = Math.max(0, flick.contentHeight - flick.height)
        // pixel deltas come from touchpads (Wayland reports them as a mouse)
        if (max <= 0 || ev.angleDelta.y === 0 || ev.pixelDelta.y !== 0) { ev.accepted = false; return }
        const from = anim.running ? goal : flick.contentY
        goal = Math.max(0, Math.min(max, from - ev.angleDelta.y / 120 * step))
        anim.to = goal
        anim.restart()
        Theme.wheelLatchUntil = Date.now() + 450

    }
    property NumberAnimation anim: NumberAnimation {
        target: h.flick; property: "contentY"
        duration: Math.round(180 * Theme.motionScale); easing.type: Easing.OutCubic
    }
    // a drag or a flick takes over at once
    property Connections takeOver: Connections {
        target: h.flick
        function onMovementStarted() { h.anim.stop() }
    }
}
