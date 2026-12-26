// one of the two stations that matter, with its label in plain sight: green for the cheapest, blue for the nearest
import QtQuick 2.0

Rectangle {
    id: c
    property var s: null
    property string label: ""
    property string kind: "near"                  // cheap, near, both, none
    property string empty: ""
    property color strong: kind === "cheap" || kind === "both" ? "#35c46f" : kind === "near" ? "#4aa3ff" : "#66788a"
    radius: 22; color: kind === "cheap" || kind === "both" ? "#12402a" : kind === "near" ? "#12324f" : "#1d2a35"
    border.width: 3; border.color: strong
    Rectangle {
        id: head
        width: parent.width; height: 48; radius: 22; color: c.strong
        Rectangle { y: 24; width: parent.width; height: 24; color: c.strong }
        Text { x: 20; width: parent.width - 32 - (far.visible ? far.implicitWidth + 12 : 0); elide: Text.ElideRight; anchors.verticalCenter: parent.verticalCenter; text: c.label; font.pixelSize: 25; font.bold: true; color: "#07131c" }
        Text { id: far; visible: c.s !== null && c.s.price > 0; anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; text: c.s ? app.distance(c.s.m) + " " + app.way(c.s) : ""; font.pixelSize: 23; font.bold: true; color: "#07131c" }
    }
    Rectangle { anchors.fill: parent; radius: 22; color: "#30ffffff"; visible: tap.pressed }
    MouseArea { id: tap; anchors.fill: parent; enabled: c.s !== null; onClicked: app.chosen = c.s }
    T { visible: c.s === null; x: 20; y: 64; width: parent.width - 40; height: parent.height - 72; wrapMode: Text.Wrap; font.pixelSize: 23; color: "#d8ffffff"; text: c.empty }
    Item {
        visible: c.s !== null
        x: 20; y: 54; width: parent.width - 36; height: parent.height - 60
        Text { id: big; objectName: "big"; color: "#ffffff"; font.pixelSize: 58; font.bold: true; text: !c.s ? "" : c.s.price ? app.price(c.s.price) : app.distance(c.s.m) }
        T { anchors.left: big.right; anchors.leftMargin: 10; anchors.baseline: big.baseline; color: "#d8ffffff"; text: !c.s ? "" : c.s.price ? app.priceUnit() : app.way(c.s) }
        T { id: nm; y: 72; width: parent.width; kind: "head"; text: c.s ? c.s.name : "" }
        T { y: 106; width: parent.width; kind: "small"; text: c.s ? c.s.addr : "" }
        T { y: 134; width: parent.width; kind: "small"; color: c.s && (c.s.open === 2 || (!app.priced && !app.charging && !c.s.premium)) ? "#ffd98a" : "#d8ffffff"; text: app.about(c.s) }
    }
}
