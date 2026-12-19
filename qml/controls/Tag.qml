// SPDX-License-Identifier: GPL-3.0-or-later
// Small rounded label.
import QtQuick
import ".."

Rectangle {
    property alias text: t.text
    property color tint: Theme.lavender
    property color textColor: Theme.lilacText
    implicitWidth: t.implicitWidth + 16
    implicitHeight: 22
    radius: Theme.r(11)
    color: Theme.alpha(tint, 0.4)
    Text { id: t; anchors.centerIn: parent; color: parent.textColor
           font.family: Theme.labelFont; font.pixelSize: Theme.fsTiny; font.weight: Theme.wStrong }
}
