// SPDX-License-Identifier: GPL-3.0-or-later
// Settings > Appearance: window, decorations, motion.
import QtQuick
import "../controls"
import ".."

Page {
    id: page
    readonly property bool restartNeeded: bm.prefs.uiSize !== bm.uiSizeAtStart

    Card {
        width: page.innerWidth
        title: "Window"; icon: "qrc:/assets/icons/app.svg"
        SettingRow {
            title: "Interface size"
            description: "Makes text, buttons and spacing bigger or smaller together. 125 % is the default."
            Segmented { model: [ { id: "normal", text: "100 %" }, { id: "large", text: "125 %" },
                                 { id: "larger", text: "150 %" }, { id: "largest", text: "175 %" } ]
                        current: bm.prefs.uiSize; onPicked: (id) => bm.setPref("uiSize", id) }
        }
        Rectangle {
            visible: page.restartNeeded
            width: parent.width; height: 50; radius: 14
            color: Theme.alpha(Theme.pink, 0.45); border.color: Theme.alpha(Theme.hot, 0.5)
            Text { x: 16; anchors.verticalCenter: parent.verticalCenter; width: parent.width - rb.width - 44; wrapMode: Text.WordWrap
                   text: "The new size is used after Cherry restarts."
                   color: Theme.text; font.family: Theme.font; font.pixelSize: Theme.fsSmall + 1; font.weight: Font.DemiBold }
            IconButton { id: rb; anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter
                         primary: true; icon: "qrc:/assets/icons/refresh.svg"; text: "Restart Cherry"; onClicked: bm.restartApp() }
        }
        SettingRow {
            title: "Translucent background"
            description: "Lets a compositor that supports it (KDE Plasma, Hyprland) blur the desktop softly behind Cherry."
            Switch { checked: bm.prefs.translucent; onToggled: (v) => bm.setPref("translucent", v) }
        }
        SettingRow {
            divider: false
            title: "Cherry decorations"
            description: "Small hand-drawn cherries, branches and leaves beside titles and on the home page."
            Switch { checked: bm.prefs.decorations; onToggled: (v) => bm.setPref("decorations", v) }
        }
    }

    Card {
        width: page.innerWidth
        title: "Motion"; icon: "qrc:/assets/icons/sparkle.svg"
        SettingRow {
            divider: false
            title: "Animations"
            description: bm.prefs.motion === "off" ? "Everything changes instantly."
                       : bm.prefs.motion === "reduced" ? "Transitions are quicker and shorter."
                       : "Gentle fades and slides when things change. Nothing moves while you are not doing anything."
            Segmented { model: [ { id: "full", text: "Full" }, { id: "reduced", text: "Reduced" }, { id: "off", text: "Off" } ]
                        current: bm.prefs.motion; onPicked: (id) => bm.setPref("motion", id) }
        }
    }

    Card {
        width: page.innerWidth
        title: "More looks"; icon: "qrc:/assets/icons/palette.svg"
        SettingRow {
            divider: false
            title: "Colours"; description: "Three shades of pink are in Theme. Slider size and feel are in Slider Customization."
            Row {
                spacing: 8
                IconButton { text: "Theme"; icon: "qrc:/assets/icons/palette.svg"; onClicked: page.navigate("theme") }
                IconButton { text: "Sliders"; icon: "qrc:/assets/icons/tune.svg"; onClicked: page.navigate("sliders") }
            }
        }
    }
}
