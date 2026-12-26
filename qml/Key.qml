// a free key for prices: typed here, or taken from a USB stick while this page is open; it is tried at once
import QtQuick 2.0

Item {
    id: pg
    property string text: ""
    property bool caps: false
    property bool sent: false
    property var k: app.keyInfo(app.keyFor)
    property string tried: app.st && app.st.key_try.key === app.keyFor ? app.st.key_try.result : ""
    property int keyH: app.tile ? 40 : 68
    property int gap: app.tile ? 5 : 8

    function press(c) {
        sent = false
        if (c === "DEL") text = text.slice(0, -1)
        else if (c === "CAPS") caps = !caps
        else if (text.length < 71) text += caps ? c.toUpperCase() : c
    }
    Component.onCompleted: app.send("keypage?name=" + app.keyFor)
    Component.onDestruction: app.send("keypage?name=")

    Btn { objectName: "back"; x: 8; y: app.tile ? 2 : 10; height: app.tile ? 52 : 72; kind: "icon"; icon: "arrow_back"; onClicked: app.page = app.keyBack }
    T { x: 90; y: app.tile ? 10 : 28; width: parent.width - 110; kind: "title"; font.pixelSize: app.tile ? 26 : 34; text: pg.k ? "Fuel prices in " + pg.k.where : "" }
    T {
        id: how
        visible: !app.tile; x: 24; y: 96; width: parent.width - 48; wrapMode: Text.Wrap; font.pixelSize: 23; lineHeight: 1.1
        text: pg.k ? "They need a free key. Ask for one at " + pg.k.site + ", then type it here.\n\nOr let a USB stick do it: save the key, or the whole email it came in, as fuel-key.txt on the stick and plug it in now." : ""
    }
    Rectangle {
        id: field
        x: 16; y: app.tile ? 58 : how.y + how.height + 18; width: parent.width - 32; height: app.tile ? 54 : 68; radius: 16; color: "#40000000"; border.width: 2; border.color: "#90ffffff"
        T { objectName: "typed"; x: 18; width: parent.width - 36; anchors.verticalCenter: parent.verticalCenter; elide: Text.ElideLeft; font.pixelSize: 25; color: pg.text === "" ? "#c0ffffff" : "#ffffff"
            text: pg.text !== "" ? pg.text + "|" : pg.k && pg.k.have ? "A key is saved. Type to replace it" : "Type the key" }
    }
    Row {
        id: does
        x: 16; y: field.y + field.height + (app.tile ? 6 : 14); spacing: 12
        Btn { objectName: "key:save"; height: app.tile ? 50 : 68; kind: "fill"; label: "Save and check"; on: pg.text.length >= 8 && pg.tried !== "checking"
            onClicked: app.send("key?name=" + app.keyFor + "&value=" + encodeURIComponent(pg.text), function (r) { if (r && r.ok) pg.sent = true }) }
        Btn { objectName: "key:remove"; height: app.tile ? 50 : 68; visible: pg.k !== null && pg.k.have && pg.text === ""; label: "Remove key"; onClicked: app.send("key?name=" + app.keyFor + "&value=") }
    }
    T {
        objectName: "tried"
        x: 24 + does.width + 8; width: parent.width - x - 20; y: does.y; height: does.height; verticalAlignment: Text.AlignVCenter; wrapMode: Text.Wrap; font.pixelSize: 21
        color: pg.tried === "ok" ? "#7fe7a8" : "#ffd98a"
        text: pg.tried === "checking" ? "Checking..." : pg.tried === "ok" ? "The key works" : pg.tried === "saved" ? "Saved. Used when you are there" : pg.tried === "refused" ? "Not accepted. Compare it with the email" : pg.tried === "failed" ? "Saved, but no answer yet. Tried again later" : ""
    }
    Column {
        id: keys
        anchors.bottom: parent.bottom; anchors.bottomMargin: 8; x: 10; width: parent.width - 20; spacing: pg.gap
        Repeater {
            model: [["1", "2", "3", "4", "5", "6", "7", "8", "9", "0"], ["q", "w", "e", "r", "t", "y", "u", "i", "o", "p"], ["a", "s", "d", "f", "g", "h", "j", "k", "l", "-"], ["CAPS", "z", "x", "c", "v", "b", "n", "m", "_", "DEL"]]
            Row {
                id: line
                property var row_: modelData
                spacing: pg.gap
                Repeater {
                    model: line.row_
                    Rectangle {
                        objectName: "key:" + modelData
                        width: (keys.width - 9 * pg.gap) / 10; height: pg.keyH; radius: 12
                        color: hit.pressed ? "#80ffffff" : modelData === "CAPS" && pg.caps ? "#4aa3ff" : "#30ffffff"
                        Ic { visible: modelData === "DEL"; anchors.centerIn: parent; size: 32; name: "backspace" }
                        T { visible: modelData !== "DEL"; anchors.centerIn: parent; font.pixelSize: modelData === "CAPS" ? 20 : 28; text: modelData === "CAPS" ? "ABC" : pg.caps ? modelData.toUpperCase() : modelData }
                        MouseArea { id: hit; anchors.fill: parent; onClicked: pg.press(modelData) }
                    }
                }
            }
        }
    }
}
