// SPDX-License-Identifier: GPL-3.0-or-later
// A button that opens the desktop's file window (xdg-desktop-portal). Where
// there is none, or it fails, a box to type the path appears instead.
import QtQuick
import BunnyMix 1.0
import "../controls"
import ".."

Column {
    id: fp
    property string purpose
    property bool save: false
    property string suggestedName: ""
    property string text: "Choose…"
    property string icon: ""
    property bool primary: false
    property string testId: ""
    signal picked(string path)
    property bool manual: !Studio.portalAvailable
    property string error: ""
    spacing: 6
    IconButton {
        readonly property string testId: fp.testId
        visible: !fp.manual
        text: fp.text; icon: fp.icon; primary: fp.primary
        onClicked: Studio.pickFile(fp.purpose, fp.save, fp.suggestedName)
    }
    Row {
        visible: fp.manual
        spacing: 6
        TextField {
            id: path
            width: 260
            placeholder: fp.save ? "Where to save, e.g. ~/my-theme.json"
                       : "Path to the file, e.g. " + ({ background: "~/Pictures/sky.jpg", font: "~/Downloads/MyFont.ttf",
                                                       import: "~/my-theme.json" }[fp.purpose] || "~/file")
            onAccepted: (t) => use.clicked()
        }
        IconButton {
            id: use
            text: fp.save ? "Save" : "Use"; icon: fp.icon; primary: fp.primary
            onClicked: {
                let p = path.text.trim()
                if (p.startsWith("~/")) p = bm.homeDir + p.substring(1)
                if (p.length) fp.picked(p)
            }
        }
    }
    Text {
        visible: fp.error.length > 0
        width: 320; wrapMode: Text.WordWrap
        text: fp.error; color: Theme.roseText
        font.family: Theme.labelFont; font.pixelSize: Theme.fsSmall; font.weight: Theme.wLabel
    }
    Connections {
        target: Studio
        function onFilePicked(purpose, path) { if (purpose === fp.purpose) { fp.error = ""; fp.picked(path) } }
        function onPickFailed(purpose, message) {
            if (purpose !== fp.purpose || !message.length) return
            fp.error = message
            fp.manual = true
        }
    }
}
