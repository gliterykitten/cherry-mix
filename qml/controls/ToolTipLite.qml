// SPDX-License-Identifier: GPL-3.0-or-later
// Small tooltip bubble (no Qt Quick Controls style dependency). Created only
// while shown, so hundreds of buttons do not keep hundreds of tooltips alive.
import QtQuick
import ".."

Loader {
    id: t
    property string text: ""
    property bool shown: false
    z: 1000
    active: shown
    anchors.bottom: parent.top; anchors.bottomMargin: 6
    anchors.horizontalCenter: parent.horizontalCenter
    sourceComponent: Rectangle {
        width: tl.implicitWidth + 16; height: tl.implicitHeight + 9
        radius: Theme.r(8)
        color: Theme.alpha(Theme.text, 0.94)
        Text {
            id: tl
            anchors.centerIn: parent
            text: t.text
            color: Theme.onStrong
            font.family: Theme.labelFont; font.pixelSize: Theme.fsTiny; font.weight: Theme.wMedium
        }
    }
}
