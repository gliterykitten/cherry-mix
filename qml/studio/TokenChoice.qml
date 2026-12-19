// SPDX-License-Identifier: GPL-3.0-or-later
// A setting with a choice of a few options for one token.
import QtQuick
import BunnyMix 1.0
import "../controls"
import ".."

SettingRow {
    id: row
    property string key
    property var labels: ({})       // option -> text
    readonly property string testId: "studio-" + key
    Segmented {
        model: Studio.spec(row.key).options.map(o => ({ id: o, text: row.labels[o] || o }))
        current: String(Studio.look[row.key])
        onPicked: (id) => Studio.setNow(row.key, id)
    }
}
