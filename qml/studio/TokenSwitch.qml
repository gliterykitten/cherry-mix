// SPDX-License-Identifier: GPL-3.0-or-later
// A setting with an on/off switch for one token.
import QtQuick
import BunnyMix 1.0
import "../controls"
import ".."

SettingRow {
    id: row
    property string key
    readonly property string testId: "studio-" + key
    Switch { checked: Studio.look[row.key] === true; onToggled: (v) => Studio.setNow(row.key, v) }
}
