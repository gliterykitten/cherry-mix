// SPDX-License-Identifier: GPL-3.0-or-later
// Customize > Backgrounds: the theme's own colours, one colour, a gradient,
// or a picture of yours with its fit, position, opacity, blur and a
// readability layer.
import QtQuick
import BunnyMix 1.0
import "../controls"
import "../studio"
import ".."

Page {
    id: page
    readonly property string mode: Studio.look.bgMode

    Card {
        width: page.innerWidth
        title: "Background"; icon: Theme.icon("image")
        subtitle: "What's behind the sidebar and the cards"
        TokenChoice {
            key: "bgMode"; title: "Show"
            divider: page.mode !== "theme"
            description: page.mode === "theme" ? "The window gradient from the theme's colours."
                       : page.mode === "solid" ? "One flat colour."
                       : page.mode === "gradient" ? "Two colours of your choice."
                       : "A picture from your computer."
            labels: ({ theme: "Theme colours", solid: "One colour", gradient: "Gradient", image: "Picture" })
        }
        Grid {
            visible: page.mode === "solid" || page.mode === "gradient"
            width: parent.width; columns: width > 500 ? 2 : 1; spacing: 8
            ColorField { key: "bgColor"; label: page.mode === "gradient" ? "To" : "Colour"
                         width: parent.columns === 2 ? (parent.width - 8) / 2 : parent.width }
            ColorField { visible: page.mode === "gradient"; key: "bgColor2"; label: "From"
                         width: parent.columns === 2 ? (parent.width - 8) / 2 : parent.width }
        }
        TokenChoice {
            visible: page.mode === "gradient"; divider: false
            key: "bgDirection"; title: "Direction"
            labels: ({ vertical: "Down", horizontal: "Across", diagonal: "Corner to corner" })
        }
        SettingRow {
            visible: page.mode === "image"
            title: "Picture"
            description: Studio.look.bgImage.length === 0 ? "No picture chosen yet. PNG, JPEG, WebP, BMP or GIF."
                       : Studio.backgroundBusy ? "Preparing the picture…"
                       : Studio.backgroundSource.toString().length ? "Cherry keeps its own copy, so the file can move afterwards."
                       : "The picture can't be read. Choose another one."
            FilePick {
                purpose: "background"; testId: "bg-choose"
                text: Studio.look.bgImage.length ? "Choose another…" : "Choose picture…"; icon: Theme.icon("image")
                onPicked: (path) => { const r = Studio.setBackgroundImage(path); if (!r.ok) bm.say(r.message) }
            }
        }
        TokenChoice {
            visible: page.mode === "image"
            key: "bgFill"; title: "Fit"
            labels: ({ cover: "Fill", fit: "Fit", stretch: "Stretch", tile: "Tile", center: "Centre" })
            description: ({ cover: "Covers the window; the edges may be cut off.", fit: "The whole picture, with space around it.",
                            stretch: "Covers the window exactly; the picture may look squashed.", tile: "Repeats the picture.",
                            center: "Actual size, in the middle." })[Studio.look.bgFill]
        }
        TokenChoice {
            visible: page.mode === "image" && Studio.look.bgFill !== "stretch"
            key: "bgAlign"; title: "Position"
            labels: ({ center: "Centre", top: "Top", bottom: "Bottom", left: "Left", right: "Right" })
        }
        TokenSlider {
            visible: page.mode === "image"
            key: "bgOpacity"; title: "Opacity"; unit: " %"
            description: "Lower lets the theme's colours show through."
        }
        TokenSlider {
            visible: page.mode === "image"
            key: "bgBlur"; title: "Blur"; unit: " px"
            description: "Softens the picture. It is blurred once, not on every frame."
        }
        TokenSlider {
            visible: page.mode === "image"; divider: false
            key: "bgScrim"; title: "Readability layer"; unit: " %"
            description: "A veil of the background colour over the picture, so text stays easy to read."
        }
    }

    Card {
        width: page.innerWidth
        visible: Studio.issues.length > 0
        title: "Readability"; icon: Theme.icon("info"); accent: Theme.rose
        subtitle: "Raise the readability layer or the card opacity (Effects) if text is hard to read"
        Repeater {
            model: Studio.issues
            Text { required property string modelData; width: parent.width; wrapMode: Text.WordWrap
                   text: "• " + modelData; color: Theme.text
                   font.family: Theme.font; font.pixelSize: Theme.fs; font.weight: Theme.wBody }
        }
    }
    Preview { width: page.innerWidth }
}
