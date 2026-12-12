// SPDX-License-Identifier: GPL-3.0-or-later
// Settings > Theme: three light-pink palettes, previewed with their own
// colours. Text colours are the same in all three.
import QtQuick
import "../controls"
import ".."

Page {
    id: page
    readonly property var themes: [
        { id: "blush", name: "Blush", d: "The classic Cherry pink" },
        { id: "sakura", name: "Cream", d: "Paler and airy, like cherries in cream" },
        { id: "rose", name: "Rose", d: "Deeper and warmer" } ]

    Card {
        width: page.innerWidth
        title: "Colour palette"; subtitle: "Changes both windows at once"
        icon: "qrc:/assets/icons/palette.svg"
        Grid {
            id: g
            readonly property int n: Math.max(1, Math.min(3, Math.floor((width + 16) / 220)))
            width: parent.width; columns: n; spacing: 10
            Repeater {
                model: page.themes
                Rectangle {
                    id: tile
                    required property var modelData
                    readonly property var p: Theme.palettes[modelData.id]
                    readonly property bool on: bm.prefs.theme === modelData.id
                    readonly property string testId: "theme-" + modelData.id
                    width: (g.width - (g.n - 1) * 10) / g.n; height: 150
                    radius: 18
                    color: Theme.panel
                    border.color: on ? Theme.hot : (tma.containsMouse ? Theme.line : Theme.lineSoft)
                    border.width: on ? 2 : 1
                    Behavior on border.color { ColorAnimation { duration: Theme.fast } }
                    // a little window in this palette
                    Rectangle {
                        id: mini
                        x: 10; y: 10; width: parent.width - 20; height: 84; radius: 10
                        gradient: Gradient { GradientStop { position: 0; color: tile.p.bgTop } GradientStop { position: 1; color: tile.p.bg } }
                        border.color: tile.p.line
                        Rectangle {   // sidebar
                            x: 1; y: 1; width: 46; height: parent.height - 2; radius: 11
                            color: Qt.rgba(1, 1, 1, 0.5)
                            Column {
                                x: 8; y: 12; spacing: 6
                                Rectangle { width: 30; height: 8; radius: 4; color: tile.p.pink }
                                Rectangle { width: 26; height: 6; radius: 3; color: tile.p.lineSoft }
                                Rectangle { width: 28; height: 6; radius: 3; color: tile.p.lineSoft }
                                Rectangle { width: 22; height: 6; radius: 3; color: tile.p.lineSoft }
                            }
                        }
                        Rectangle {   // a card with a bar
                            x: 56; y: 10; width: parent.width - 66; height: parent.height - 20; radius: 10
                            color: tile.p.panel; border.color: tile.p.lineSoft
                            Rectangle { x: 10; y: 10; width: 60; height: 7; radius: 3.5; color: "#4b1f3e"; opacity: 0.8 }
                            Rectangle { x: 10; y: 22; width: parent.width - 40; height: 5; radius: 2.5; color: tile.p.lineSoft }
                            Rectangle {
                                x: 10; y: parent.height - 20; width: parent.width - 20; height: 10; radius: 5; color: tile.p.trackBg
                                Rectangle { width: parent.width * 0.62; height: parent.height; radius: 5
                                            gradient: Gradient { orientation: Gradient.Horizontal
                                                GradientStop { position: 0; color: tile.p.pink } GradientStop { position: 1; color: tile.p.hot } } }
                            }
                        }
                    }
                    Row {   // swatches
                        anchors.right: parent.right; anchors.rightMargin: 14; y: mini.y + mini.height + 10
                        spacing: 4
                        Repeater {
                            model: ["bg", "pink", "hot", "lavender"]
                            Rectangle { required property string modelData; width: 12; height: 12; radius: 6
                                        color: tile.p[modelData]; border.color: Qt.rgba(0, 0, 0, 0.08) }
                        }
                    }
                    Column {
                        x: 12; y: mini.y + mini.height + 7
                        spacing: 1
                        Row {
                            spacing: 6
                            Text { text: tile.modelData.name; color: tile.on ? Theme.roseText : Theme.text
                                   font.family: Theme.font; font.pixelSize: Theme.fs; font.weight: Font.DemiBold }
                            Image { visible: tile.on; source: "qrc:/assets/icons/check.svg"; width: 14; height: 14; sourceSize: Qt.size(28, 28)
                                    anchors.verticalCenter: parent.verticalCenter }
                        }
                        Text { text: tile.modelData.d; color: Theme.textDim; font.family: Theme.font; font.pixelSize: Theme.fsSmall
                               width: tile.width - 24; elide: Text.ElideRight }
                    }
                    MouseArea { id: tma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                onClicked: bm.setPref("theme", tile.modelData.id) }
                    Accessible.role: Accessible.RadioButton
                    Accessible.name: tile.modelData.name
                    Accessible.checked: tile.on
                }
            }
        }
    }

    Card {
        width: page.innerWidth
        title: "Readable by design"; icon: "qrc:/assets/icons/info.svg"
        Text {
            width: parent.width; wrapMode: Text.WordWrap; lineHeight: 1.15
            text: "All three palettes keep the same dark rose text, so body text stays at 9:1 contrast or better and secondary text at 4.5:1. Only pinks are used: no other accent colours."
            color: Theme.textSoft; font.family: Theme.font; font.pixelSize: Theme.fs
        }
    }
}
