// is it worth going to the cheapest: green for yes, amber for no. A tap goes to the station that is worth it
import QtQuick 2.0

Rectangle {
    id: r
    property var v: app.verdict()
    visible: v !== null; radius: 16; color: v && v.yes ? "#12402a" : "#43351a"; border.width: 2; border.color: v && v.yes ? "#35c46f" : "#ffc85a"
    MouseArea { anchors.fill: parent; enabled: r.v !== null && r.v.to !== null; onClicked: app.chosen = r.v.to }
    T { x: 18; y: 8; width: parent.width - 36; kind: "head"; color: r.v && r.v.yes ? "#7fe7a8" : "#ffd98a"; text: r.v ? r.v.head : "" }
    T { x: 18; y: 42; width: parent.width - 36; kind: "small"; text: r.v ? r.v.text : "" }
}
