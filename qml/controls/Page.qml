// SPDX-License-Identifier: GPL-3.0-or-later
// Scrollable page body. Children stack vertically; `columns(min)` helps
// pages lay cards out in as many columns as fit.
import QtQuick
import ".."

Flickable {
    id: page
    default property alias content: col.data
    signal navigate(string page)
    signal aboutRequested()
    readonly property real innerWidth: col.width
    // minWidth is for the default look; Customize > Layout > Card width scales it
    function columns(minWidth) {
        const w = minWidth * Theme.cardMinWidth / 340
        return Math.max(1, Math.floor((col.width + Theme.gap) / (w + Theme.gap)))
    }
    function colWidth(n) { return (col.width - (n - 1) * Theme.gap) / n }

    contentHeight: col.implicitHeight + 12
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    SmoothWheel { flick: page }
    Column {
        id: col
        width: page.width - 10
        spacing: Theme.gap
    }
    Rectangle {   // scroll position
        visible: page.contentHeight > page.height + 1
        anchors.right: parent.right
        y: page.visibleArea.yPosition * page.height
        height: page.visibleArea.heightRatio * page.height
        width: 3; radius: width / 2
        color: Theme.alpha(Theme.hot, 0.4)
    }
}
