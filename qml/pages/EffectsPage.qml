// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import "../controls"
import ".."

Page {
    id: page
    ChannelPicker {}
    ModuleGrid { width: page.innerWidth; ids: ["agc", "compressor", "reverb", "limiter"]; minWidth: 520; cardHeight: 290 }
}
