// SPDX-License-Identifier: GPL-3.0-or-later
// The window's background (Customize > Backgrounds): the theme's own
// gradient, one colour, a gradient of your own, or a picture. A picture is
// decoded once at screen size (a blurred one is prepared once by Studio and
// kept), so nothing here redraws while you are not changing it. A layer of
// the background colour over the picture keeps text readable.
import QtQuick
import QtQuick.Window
import BunnyMix 1.0
import "."

Item {
    id: bgl
    readonly property string mode: Theme.t.bgMode
    readonly property real a: Theme.windowAlpha
    readonly property bool picture: mode === "image" && img.status === Image.Ready

    // the theme's gradient (also under a picture that is still loading or see-through)
    Rectangle {
        anchors.fill: parent
        visible: bgl.mode === "theme" || bgl.mode === "image"
        gradient: Gradient {
            GradientStop { position: 0; color: Theme.alpha(Theme.bgTop, bgl.a) }
            GradientStop { position: 1; color: Theme.alpha(Theme.bg, bgl.a) }
        }
    }
    Rectangle {   // one colour
        anchors.fill: parent
        visible: bgl.mode === "solid"
        color: Theme.alpha(Theme.t.bgColor, bgl.a)
    }
    Item {   // a gradient of your own: down, across, or corner to corner
        anchors.fill: parent
        visible: bgl.mode === "gradient"
        clip: Theme.t.bgDirection === "diagonal"
        Rectangle {
            readonly property bool diag: Theme.t.bgDirection === "diagonal"
            readonly property real d: Math.ceil(Math.hypot(parent.width, parent.height))
            width: diag ? d : parent.width; height: diag ? d : parent.height
            anchors.centerIn: parent
            rotation: diag ? -45 : 0
            gradient: Gradient {
                orientation: Theme.t.bgDirection === "horizontal" ? Gradient.Horizontal : Gradient.Vertical
                GradientStop { position: 0; color: Theme.alpha(Theme.t.bgColor2, bgl.a) }
                GradientStop { position: 1; color: Theme.alpha(Theme.t.bgColor, bgl.a) }
            }
        }
    }
    Image {
        id: img
        anchors.fill: parent
        visible: bgl.picture
        source: bgl.mode === "image" ? Studio.backgroundSource : ""
        asynchronous: true
        cache: false
        readonly property string fill: Theme.t.bgFill
        fillMode: fill === "fit" ? Image.PreserveAspectFit : fill === "stretch" ? Image.Stretch
                : fill === "tile" ? Image.Tile : fill === "center" ? Image.Pad : Image.PreserveAspectCrop
        // decoded at screen size, not window size, so resizing the window doesn't decode it again
        sourceSize: fill === "tile" || fill === "center" ? undefined
                    : Qt.size(Math.round(Screen.width * Screen.devicePixelRatio), Math.round(Screen.height * Screen.devicePixelRatio))
        readonly property string align: Theme.t.bgAlign
        horizontalAlignment: align === "left" ? Image.AlignLeft : align === "right" ? Image.AlignRight : Image.AlignHCenter
        verticalAlignment: align === "top" ? Image.AlignTop : align === "bottom" ? Image.AlignBottom : Image.AlignVCenter
        opacity: Theme.t.bgOpacity / 100 * bgl.a
    }
    Rectangle {   // readability layer over the picture
        anchors.fill: parent
        visible: bgl.picture && Theme.t.bgScrim > 0
        color: Theme.alpha(Theme.bg, Theme.t.bgScrim / 100 * bgl.a)
    }
    Rectangle {   // one soft colour wash, drawn once
        visible: Theme.wash && bgl.mode !== "image"
        width: 640; height: 640; radius: 320; x: parent.width - 420; y: -380
        gradient: Gradient { GradientStop { position: 0; color: Theme.alpha(Theme.pink, 0.30) } GradientStop { position: 1; color: Theme.alpha(Theme.pink, 0) } }
    }
}
