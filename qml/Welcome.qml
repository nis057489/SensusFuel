// what is shown while there are no stations: the question before going online, waiting for a position, or what is wrong
import QtQuick 2.0

Item {
    id: w
    property string need: !app.st ? "" : !app.st.asked ? "online" : !app.st.online ? "off" : !app.st.known ? "position" : app.st.error !== "" ? "error" : "wait"
    property string gps: app.st ? app.st.gps : "off"

    Where { visible: w.need !== "online" && w.need !== "position"; x: 10; y: app.tile ? 2 : 8; most: parent.width - 100 }
    Btn { objectName: "settings"; visible: !app.tile; anchors.right: parent.right; anchors.rightMargin: 12; y: 8; kind: "icon"; icon: "settings"; onClicked: app.page = "settings" }
    Btn { objectName: "full"; visible: app.tile; anchors.right: parent.right; anchors.rightMargin: 12; y: 2; kind: "icon"; icon: "fullscreen"; iconSize: 44; onClicked: app.fullScreenAsked() }

    Fuels { visible: !app.tile && (w.need === "error" || w.need === "wait"); x: 20; y: 90; width: parent.width - 40 }      // the way back when there is nothing of the kind chosen

    Column {
        anchors.horizontalCenter: parent.horizontalCenter; anchors.verticalCenter: parent.verticalCenter; anchors.verticalCenterOffset: app.tile ? 14 : 0
        width: parent.width - 96; spacing: app.tile ? 14 : 26
        Image { visible: !app.tile; anchors.horizontalCenter: parent.horizontalCenter; source: "icons/pump.png"; width: 150; height: 150; smooth: true }
        T {
            width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; kind: "title"; font.pixelSize: app.tile ? 30 : 38
            text: w.need === "online" ? "Fuel near you" : w.need === "position" ? (w.gps === "missing" || w.gps === "none" ? "No position from the car" : "Waiting for the car's position") : w.need === "off" ? "The app is offline"
                : w.need === "error" ? "No stations yet" : "Looking for stations..."
        }
        T {
            visible: text !== ""; width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; font.pixelSize: app.tile ? 22 : 26; color: "#e4ffffff"
            text: w.need === "online" ? "To find it, the app goes online with the car's internet connection. It tells the price or map service only the area you look in, rounded to about 1 km."
                : w.need === "position" ? (w.gps === "missing" ? "This unit does not give it to apps. Search for a place instead." : w.gps === "none" ? "It may come when the car sees the sky. You can also search for a place." : "This can take a moment.")
                : w.need === "off" ? "Going online is turned off, so there are no prices."
                : w.need === "error" ? app.reason().replace(/\.$/, "") + ". It is tried again by itself." : ""
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter; spacing: 16
            Btn { objectName: "allow"; visible: w.need === "online" || w.need === "off"; kind: "fill"; label: "Go online"; onClicked: app.send("online?on=1") }
            Btn { objectName: "later"; visible: w.need === "online"; label: "Not now"; onClicked: app.send("online?on=0") }
            Btn { objectName: "find"; visible: w.need === "position"; label: "Find a place"; onClicked: app.page = "search" }
            Btn { objectName: "again"; visible: w.need === "error"; kind: "fill"; label: "Try again"; onClicked: app.refresh() }
        }
    }
}
