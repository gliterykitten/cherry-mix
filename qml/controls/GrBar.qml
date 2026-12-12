// SPDX-License-Identifier: GPL-3.0-or-later
// Gain-reduction indicator: grows from the right as reduction increases.
import QtQuick
import ".."

Item {
    id: g
    property real db: 0          // positive = reduction
    property real range: 20
    property color accent: Theme.lilac
    implicitHeight: 4
    Rectangle { anchors.fill: parent; radius: height / 2; color: Theme.well }
    Rectangle {
        anchors.right: parent.right
        height: parent.height; radius: height / 2
        width: parent.width * Math.min(1, Math.max(0, g.db) / g.range)
        color: g.accent
    }
}
