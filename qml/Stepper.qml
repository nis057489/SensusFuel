// a number to set with - and +; "auto" is what the car says, given in "own", and the first tap starts from there
import QtQuick 2.0

Item {
    id: c
    property string key: ""
    property string title: ""
    property string unit: ""
    property string note: ""
    property real own: 0
    property var values: []
    property string value: app.st ? app.st.settings[key] : ""
    property bool auto_: value === "auto"
    property int at: values.indexOf(value)
    function step(by) {
        var n = at + by, i
        if (auto_) for (n = 0, i = 1; i < values.length; i++) if (Math.abs(values[i] - own) < Math.abs(values[n] - own)) n = i
        if (n >= 0 && n < values.length) app.send("set?key=" + key + "&value=" + values[n])
    }
    width: parent ? parent.width : 0; height: 76
    T { x: 4; y: c.note === "" ? 23 : 8; width: parent.width - 440; text: c.title }
    T { x: 4; y: 42; width: parent.width - 440; kind: "small"; text: c.note }
    Btn { objectName: c.key + ":-"; x: parent.width - 424; anchors.verticalCenter: parent.verticalCenter; label: "-"; on: c.auto_ || c.at > 0; onClicked: c.step(-1) }
    T { x: parent.width - 300; width: 176; horizontalAlignment: Text.AlignHCenter; anchors.verticalCenter: parent.verticalCenter; text: (c.auto_ ? c.own : c.value) + " " + c.unit }
    Btn { objectName: c.key + ":+"; x: parent.width - 120; anchors.verticalCenter: parent.verticalCenter; label: "+"; on: c.auto_ || c.at < c.values.length - 1; onClicked: c.step(1) }
}
