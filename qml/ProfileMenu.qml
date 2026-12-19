// SPDX-License-Identifier: GPL-3.0-or-later
// Profile switcher: load / save / delete mixer profiles.
import QtQuick
import QtQuick.Templates as T
import "."
import "controls"

Rectangle {
    id: pm
    property bool compact: false     // one small line, for the page header
    implicitWidth: compact ? 176 : 240; implicitHeight: compact ? 24 : 38
    radius: compact ? 12 : 12
    color: ma.containsMouse || pop.visible ? Theme.panelHi : Theme.panel
    border.color: pop.visible ? Theme.hot : Theme.line
    SoftShadow { radius: pm.radius; lift: 2; strength: 0.8 }
    Row {
        anchors.left: parent.left; anchors.leftMargin: 10; anchors.verticalCenter: parent.verticalCenter
        spacing: pm.compact ? 6 : 8
        Image { source: Theme.icon("save"); width: pm.compact ? 12 : 16; height: width; sourceSize: Qt.size(32, 32)
                anchors.verticalCenter: parent.verticalCenter }
        Column {
            anchors.verticalCenter: parent.verticalCenter
            Text { visible: !pm.compact; text: "Profile"; color: Theme.textDim; font.family: Theme.labelFont; font.pixelSize: Theme.fsTiny; font.weight: Theme.wStrong }
            Text { text: bm.currentProfile.length ? bm.currentProfile : (pm.compact ? "Profile: unsaved" : "Unsaved setup"); color: Theme.text
                   font.family: Theme.labelFont; font.pixelSize: pm.compact ? Theme.fsTiny : Theme.fsSmall; font.weight: pm.compact ? Theme.wMedium : Theme.wStrong
                   width: pm.compact ? pm.width - 52 : 160; elide: Text.ElideRight }
        }
    }
    Image { source: Theme.icon("chevron"); width: pm.compact ? 9 : 12; height: width; sourceSize: Qt.size(24, 24)
            anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; opacity: 0.7 }
    MouseArea { id: ma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                onClicked: pop.visible ? pop.close() : pop.open() }

    T.Popup {
        id: pop
        y: pm.height + 6
        x: pm.compact ? pm.width - width : 0     // in the header it sits at the right edge
        width: 300
        padding: 12
        focus: true
        implicitHeight: implicitContentHeight + topPadding + bottomPadding   // the template does not size itself
        closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutside
        enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.fast } }
        background: Rectangle { radius: Theme.r(16); color: Theme.panel; border.color: Theme.line
                                SoftShadow { radius: Theme.r(16); lift: 6; strength: 2.2 } }
        contentItem: Column {
            spacing: 8
            Text { text: "Saved profiles"; color: Theme.textDim; font.family: Theme.labelFont; font.pixelSize: Theme.fsTiny
                   font.weight: Theme.wStrong }
            Repeater {
                model: bm.profiles
                Rectangle {
                    required property string modelData
                    width: 276; height: 30; radius: Theme.r(8)
                    color: row.containsMouse ? Theme.raised : (modelData === bm.currentProfile ? Theme.baby : Theme.alpha(Theme.baby, 0))
                    Text { anchors.left: parent.left; anchors.leftMargin: 10; anchors.verticalCenter: parent.verticalCenter
                           text: modelData; color: Theme.text; font.family: Theme.labelFont; font.weight: Theme.wLabel; font.pixelSize: Theme.fsSmall }
                    MouseArea { id: row; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                onClicked: { bm.loadProfile(modelData); pop.close() } }
                    IconButton { anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                                 width: 26; height: 26; iconSize: 13; icon: Theme.icon("trash"); tip: "Delete"
                                 onClicked: bm.deleteProfile(modelData) }
                }
            }
            Text { visible: bm.profiles.length === 0; text: "No profiles yet — save your first one below."
                   color: Theme.textDim; font.family: Theme.labelFont; font.weight: Theme.wLabel; font.pixelSize: Theme.fsSmall }
            Rectangle { width: 276; height: 1; color: Theme.lineSoft }
            Row {
                spacing: 6
                Rectangle {
                    width: 196; height: 30; radius: Theme.r(8)
                    color: Theme.panel; border.color: nameIn.activeFocus ? Theme.hot : Theme.line
                    TextInput {
                        id: nameIn
                        anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 8
                        verticalAlignment: TextInput.AlignVCenter
                        color: Theme.text; font.family: Theme.labelFont; font.weight: Theme.wLabel; font.pixelSize: Theme.fsSmall
                        clip: true; selectByMouse: true; maximumLength: 40
                        selectionColor: Theme.pink; selectedTextColor: Theme.text
                        text: bm.currentProfile
                        onAccepted: { bm.saveProfile(text); pop.close() }
                        Text { visible: !nameIn.text.length; text: "Profile name"; color: Theme.textFaint
                               font: nameIn.font; anchors.verticalCenter: parent.verticalCenter }
                    }
                }
                IconButton { text: "Save"; icon: Theme.icon("save"); height: 30; primary: true
                             onClicked: { bm.saveProfile(nameIn.text); pop.close() } }
            }
            IconButton { text: "Reset to defaults"; icon: Theme.icon("refresh"); height: 28
                         onClicked: { bm.resetToDefaults(); pop.close() } }
        }
    }
}
