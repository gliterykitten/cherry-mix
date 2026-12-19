// SPDX-License-Identifier: GPL-3.0-or-later
// Five-band EQ curve. Drag a node: left/right = frequency, up/down = gain.
// Mouse wheel on a node = width (Q). Double-click a node = flat.
// The curve is computed by the same C++ code the audio thread uses.
import QtQuick
import "."

Item {
    id: eq
    property int strip: 0
    property var bands: []
    property bool active: true
    readonly property real maxDb: 18
    readonly property var curve: { bm.revision; return bm.eqResponse(strip, 120) }

    function xOf(f) { return width * Math.log(f / 20) / Math.log(1000) }
    function fOf(x) { return 20 * Math.pow(1000, Math.max(0, Math.min(1, x / width))) }
    function yOf(db) { return height / 2 - db / maxDb * (height / 2 - 6) }
    function dbOf(y) { return Math.max(-maxDb, Math.min(maxDb, (height / 2 - y) / (height / 2 - 6) * maxDb)) }

    Rectangle { anchors.fill: parent; radius: Theme.r(10); color: Theme.alpha(Theme.well, 0.55) }

    Canvas {
        id: cv
        anchors.fill: parent
        opacity: eq.active ? 1 : 0.4
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.lineWidth = 1
            ctx.strokeStyle = Theme.alpha(Theme.text, 0.07)
            for (const f of [50, 100, 200, 500, 1000, 2000, 5000, 10000]) {
                ctx.beginPath(); ctx.moveTo(eq.xOf(f), 0); ctx.lineTo(eq.xOf(f), height); ctx.stroke()
            }
            for (const d of [-12, -6, 6, 12]) {
                ctx.beginPath(); ctx.moveTo(0, eq.yOf(d)); ctx.lineTo(width, eq.yOf(d)); ctx.stroke()
            }
            ctx.strokeStyle = Theme.alpha(Theme.text, 0.18)
            ctx.beginPath(); ctx.moveTo(0, eq.yOf(0)); ctx.lineTo(width, eq.yOf(0)); ctx.stroke()
            const c = eq.curve
            if (!c || c.length < 2) return
            const grad = ctx.createLinearGradient(0, 0, width, 0)
            grad.addColorStop(0, Theme.lilac); grad.addColorStop(1, Theme.hot)
            ctx.beginPath()
            for (let i = 0; i < c.length; ++i) {
                const x = width * i / (c.length - 1), y = eq.yOf(c[i])
                if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y)
            }
            ctx.lineWidth = 2.5; ctx.strokeStyle = grad; ctx.stroke()
            ctx.lineTo(width, eq.yOf(0)); ctx.lineTo(0, eq.yOf(0)); ctx.closePath()
            ctx.fillStyle = Theme.alpha(Theme.hot, 0.14); ctx.fill()
        }
        Connections { target: eq; function onCurveChanged() { cv.requestPaint() } function onWidthChanged() { cv.requestPaint() } }
        Component.onCompleted: requestPaint()
    }
    Repeater {
        model: eq.bands.length
        Rectangle {
            id: node
            required property int index
            readonly property var band: eq.bands[index]
            width: 16; height: 16; radius: 8
            x: eq.xOf(band.freq) - 8
            y: eq.yOf(band.gainDb) - 8
            color: index === 0 || index === 4 ? Theme.lilac : Theme.hot
            border.color: Theme.thumb; border.width: drag.containsMouse || drag.pressed ? 3 : 2
            scale: drag.containsMouse || drag.pressed ? 1.15 : 1
            Behavior on scale { NumberAnimation { duration: Theme.fast } }
            opacity: eq.active ? 1 : 0.5
            Text { anchors.centerIn: parent; text: node.index + 1; color: Theme.onStrong
                   font.family: Theme.labelFont; font.pixelSize: Theme.fsMicro; font.weight: Theme.wHeading }
            MouseArea {
                id: drag
                anchors.fill: parent; anchors.margins: -6
                hoverEnabled: true
                cursorShape: Qt.SizeAllCursor
                onPositionChanged: (m) => {
                    if (!pressed) return
                    const p = mapToItem(eq, m.x, m.y)
                    bm.setEqBand(eq.strip, node.index, eq.fOf(p.x), eq.dbOf(p.y), node.band.q)
                }
                onWheel: (w) => {
                    if (Theme.wheelLatched()) { w.accepted = false; return }   // the page is scrolling
                    bm.setEqBand(eq.strip, node.index, node.band.freq, node.band.gainDb,
                                 node.band.q * (w.angleDelta.y > 0 ? 1.12 : 1 / 1.12))
                }
                onDoubleClicked: bm.setEqBand(eq.strip, node.index, node.band.freq, 0, node.band.q)
            }
            Rectangle {
                visible: drag.containsMouse || drag.pressed
                anchors.bottom: parent.top; anchors.bottomMargin: 6
                anchors.horizontalCenter: parent.horizontalCenter
                width: tip.implicitWidth + 12; height: tip.implicitHeight + 6; radius: Theme.r(6)
                color: Theme.alpha(Theme.text, 0.94)
                Text { id: tip; anchors.centerIn: parent; color: Theme.onStrong; font.family: Theme.labelFont; font.weight: Theme.wLabel; font.pixelSize: Theme.fsTiny
                       text: Theme.hz(node.band.freq) + "  " + (node.band.gainDb > 0 ? "+" : "") + node.band.gainDb.toFixed(1) + " dB  Q " + node.band.q.toFixed(2) }
            }
        }
    }
    Repeater {
        model: [ { f: 50, t: "50" }, { f: 200, t: "200" }, { f: 1000, t: "1k" }, { f: 5000, t: "5k" }, { f: 10000, t: "10k" } ]
        Text {
            required property var modelData
            x: eq.xOf(modelData.f) + 3
            y: eq.height - 14
            text: modelData.t
            color: Theme.textDim
            font.family: Theme.labelFont; font.weight: Theme.wLabel; font.pixelSize: Theme.fsMicro
        }
    }
}
