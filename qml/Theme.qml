// SPDX-License-Identifier: GPL-3.0-or-later
// Cherry design tokens: one soft, light-pink family. A light pink window,
// pink-white cards, pastel pink as the primary accent, a dusty berry pink as
// the secondary (it marks virtual mics and app channels), rose for mute and
// warnings, deep plum-berry for text. Every colour sits at hue 318-338
// (pink); text keeps at least 5:1 contrast on the backgrounds, 11:1 for body
// text. The "lavender"/"lilac" names are kept for the secondary role.
pragma Singleton
import QtQml
import QtQuick

QtObject {
    // ---- app settings (bound from Main.qml to bm.prefs)
    property string variant: "blush"       // blush | sakura (paler) | rose (deeper)
    property string motion: "full"         // full | reduced | off
    property bool translucent: true
    property bool decorations: true        // small pencil cherries and sprigs
    property string sliderSize: "regular"  // slim | regular | bold
    property bool sliderBubble: true
    property real wheelStep: 0.01          // per wheel notch or arrow key
    property int fineFactor: 5             // Shift makes drags this much finer
    property bool doubleClickReset: true

    // Three light-pink palettes. Text colours are shared and keep their
    // contrast on all of them (see docs/DESIGN.md).
    readonly property var palettes: ({
        blush: { bgTop: "#ffeef5", bg: "#fde2ed", panel: "#fff8fb", panelHi: "#fff0f6", raised: "#ffe5ef", well: "#fbe1ec",
                 trackBg: "#f9d9e6", line: "#f1c3d6", lineSoft: "#f7d9e5", pink: "#ffbfd6", baby: "#ffe2ed", hot: "#ee82ad",
                 lavender: "#ecc6dc" },
        sakura: { bgTop: "#fff6f9", bg: "#fdeef3", panel: "#fffcfd", panelHi: "#fff5f8", raised: "#fdeef4", well: "#fcebf1",
                  trackBg: "#f8e1ea", line: "#f2d0dd", lineSoft: "#f8e6ed", pink: "#fcc9da", baby: "#ffeaf1", hot: "#ec8fb2",
                  lavender: "#f0d3e2" },
        rose: { bgTop: "#fde3ee", bg: "#fad5e4", panel: "#fff4f8", panelHi: "#ffe9f1", raised: "#fddbe8", well: "#f8d6e4",
                trackBg: "#f3c6d8", line: "#eab0c7", lineSoft: "#f2cadb", pink: "#fbaecb", baby: "#ffd9e7", hot: "#e5709f",
                lavender: "#e6b3cf" }
    })
    readonly property var pal: palettes[variant] || palettes.blush

    // ---- surfaces
    readonly property color bgTop: pal.bgTop      // window gradient, top: very soft pastel pink
    readonly property color bg: pal.bg            // window gradient, bottom
    readonly property color panel: pal.panel      // cards
    readonly property color panelHi: pal.panelHi  // selected card, popups
    readonly property color raised: pal.raised    // hover
    readonly property color well: pal.well        // insets: meter troughs, fields
    readonly property color trackBg: pal.trackBg  // slider tracks
    readonly property color line: pal.line        // borders
    readonly property color lineSoft: pal.lineSoft   // hairlines
    readonly property color shadow: "#a0446f"     // used with low alpha only

    // ---- accents
    readonly property color pink: pal.pink        // primary pastel pink (fills)
    readonly property color baby: pal.baby        // palest pink (tints)
    readonly property color hot: pal.hot          // stronger pink: arcs, meters, dots
    readonly property color rose: "#cc3b72"       // mute, clipping, warnings
    readonly property color roseText: "#a83a65"   // pink-family text on white
    readonly property color lavender: pal.lavender   // secondary: dusty pink (fills)
    readonly property color lilac: "#b2568a"      // secondary, strong: berry pink (arcs, on-states)
    readonly property color lilacText: "#9c4872"  // lavender-family text on white
    readonly property color plum: "#5c2347"       // headings, wordmark
    readonly property color mint: "#ffd1e4"       // "ok" tint stays in the pink family

    // ---- text
    readonly property color text: "#4b1f3e"
    readonly property color textSoft: "#7a3f63"
    readonly property color textDim: "#874c6e"
    readonly property color textFaint: "#a86b90"
    readonly property color onAccent: "#4b1f3e"   // text on pastel fills
    readonly property color onStrong: "#ffffff"   // text on rose / lilac fills

    // translucency for the window (a compositor may blur behind it)
    readonly property real windowAlpha: translucent ? 0.97 : 1.0

    // ---- type (px). One family, Rubik: slightly rounded, with a large
    // x-height, so it stays readable at the small sizes a dense window needs.
    // Labels are in sentence case, without letter-spaced capitals.
    // Weights: Regular for text, Medium for labels and row titles, SemiBold for
    // titles and the selected item.
    readonly property string font: "Rubik"
    readonly property string display: font
    readonly property int fsHero: 21       // the greeting and the welcome screen
    readonly property int fsPage: 18       // page titles
    readonly property int fsTitle: 15      // section titles
    readonly property int fsCard: 14       // card titles
    readonly property int fs: 13           // body, row titles, buttons
    readonly property int fsSmall: 12      // descriptions
    readonly property int fsTiny: 12       // captions, small controls (as big as descriptions since 1.0.1)
    readonly property int fsMicro: 11      // the smallest labels

    // ---- shape & spacing
    readonly property int radius: 12
    readonly property int radiusSmall: 8
    readonly property int gap: 10          // between cards
    readonly property int pad: 12          // inside cards
    readonly property int sidebarWidth: 204
    readonly property int micBarHeight: 68

    // ---- motion (one-shot transitions only; nothing loops forever)
    // Scroll latching: while a page is being wheel-scrolled, a slider or knob
    // that slides under the still pointer must not catch the next notch and
    // change a volume by accident. SmoothWheel sets this; wheel-driven
    // controls pass the wheel on to the page until it has passed.
    property real wheelLatchUntil: 0
    function wheelLatched() { return Date.now() < wheelLatchUntil }
    readonly property real motionScale: motion === "off" ? 0 : (motion === "reduced" ? 0.5 : 1)
    readonly property int fast: Math.round(120 * motionScale)
    readonly property int normal: Math.round(200 * motionScale)
    readonly property int slow: Math.round(380 * motionScale)
    readonly property int sliderBar: sliderSize === "slim" ? 12 : (sliderSize === "bold" ? 20 : 16)

    // Test and debugging trace, silent unless QT_LOGGING_RULES="bunnymix.ui.info=true".
    readonly property LoggingCategory uiLog: LoggingCategory { name: "bunnymix.ui"; defaultLogLevel: LoggingCategory.Warning }
    // Navigation trace for tests: QT_LOGGING_RULES="bunnymix.nav.info=true".
    readonly property LoggingCategory navLog: LoggingCategory { name: "bunnymix.nav"; defaultLogLevel: LoggingCategory.Warning }

    function gain(v) { return v <= -60 ? "−∞ dB" : db(v) }
    function balance(v) { return Math.abs(v) < 0.01 ? "Center" : (v < 0 ? "L " : "R ") + Math.round(Math.abs(v) * 100) }
    function alpha(c, a) { return Qt.rgba(c.r, c.g, c.b, a) }
    function db(v) { return (v > 0 ? "+" : "") + v.toFixed(1) + " dB" }
    function hz(v) { return v >= 1000 ? (v / 1000).toFixed(v >= 10000 ? 0 : 1) + " kHz" : Math.round(v) + " Hz" }
}
