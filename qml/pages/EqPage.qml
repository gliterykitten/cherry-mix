// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import "../controls"
import ".."

Page {
    id: page
    readonly property var order: { bm.revision; return bm.chainOrder(bm.selectedStrip) }
    ChannelPicker {}
    ModuleCard {
        strip: bm.selectedStrip; moduleId: "eq"
        position: page.order.indexOf("eq"); count: page.order.length
        width: page.innerWidth; height: 440
    }
    ModuleGrid { width: page.innerWidth; ids: ["highpass", "deesser"]; cardHeight: 270 }
}
