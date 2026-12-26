// one setting with its choices side by side
import QtQuick 2.0

Item {
    id: c
    property string key: ""
    property string title: ""
    property var values: []
    property var names: []
    width: parent ? parent.width : 0; height: 116
    T { x: 4; y: 0; text: c.title }
    Row {
        y: 38; spacing: 10
        Repeater {
            model: c.values
            Rectangle {
                property bool on: app.st !== null && app.st.settings[c.key] === modelData
                width: (c.width - 10 * (c.values.length - 1)) / c.values.length; height: 66; radius: 16; color: on ? "#ffffff" : tap.pressed ? "#48ffffff" : "#2effffff"
                Text { anchors.centerIn: parent; text: c.names[index]; font.pixelSize: 23; font.bold: true; color: parent.on ? "#12304f" : "#ffffff" }
                MouseArea { id: tap; objectName: c.key + ":" + modelData; anchors.fill: parent; onClicked: app.send("set?key=" + c.key + "&value=" + modelData) }
            }
        }
    }
}
