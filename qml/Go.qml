// asks before the car's navigation is given a new destination: it may be guiding somewhere already
import QtQuick 2.0

Rectangle {
    id: g
    property var s: app.chosen
    color: "#b0000000"
    MouseArea { anchors.fill: parent; onClicked: app.chosen = null }
    Rectangle {
        anchors.centerIn: parent; width: Math.min(parent.width - 60, 640); height: 262; radius: 24; color: "#1d3346"; border.width: 2; border.color: "#4aa3ff"
        MouseArea { anchors.fill: parent }
        T { x: 28; y: 22; width: parent.width - 56; kind: "small"; text: "Navigate with the car's own navigation to" }
        T { x: 28; y: 56; width: parent.width - 56; kind: "head"; text: g.s ? g.s.name : "" }
        T { x: 28; y: 92; width: parent.width - 56; kind: "small"; text: g.s ? g.s.addr : "" }
        T { x: 28; y: 122; width: parent.width - 56; kind: "small"; text: g.s ? app.distance(g.s.m) + " " + app.way(g.s) + (g.s.price ? ", " + app.price(g.s.price) + " " + app.priceUnit() : "") : "" }
        Row {
            x: 28; y: 168; spacing: 16
            Btn { objectName: "go:yes"; kind: "fill"; label: "Navigate"; onClicked: app.navigate(g.s) }
            Btn { objectName: "go:no"; label: "Cancel"; onClicked: app.chosen = null }
        }
    }
}
