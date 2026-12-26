// choices side by side; tells which was touched
import QtQuick 2.0

Row {
    id: bar
    property var names: []
    property int chosen: 0
    property int high: 60
    signal picked(int which)
    spacing: 8
    Repeater {
        model: bar.names
        Rectangle {
            property bool on: index === bar.chosen
            width: (bar.width - bar.spacing * (bar.names.length - 1)) / bar.names.length; height: bar.high; radius: 14; color: on ? "#ffffff" : tap.pressed ? "#48ffffff" : "#22ffffff"
            Text { anchors.centerIn: parent; text: modelData; font.pixelSize: 23; font.bold: true; color: parent.on ? "#12304f" : "#ffffff" }
            MouseArea { id: tap; objectName: "bar:" + modelData; anchors.fill: parent; onClicked: bar.picked(index) }
        }
    }
}
