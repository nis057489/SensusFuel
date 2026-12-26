// the half screen, 748 x 397: only the two that matter
import QtQuick 2.0

Item {
    Where { x: 10; y: 2; most: parent.width - 100 }
    Btn { objectName: "full"; anchors.right: parent.right; anchors.rightMargin: 12; y: 2; kind: "icon"; icon: "fullscreen"; iconSize: 44; onClicked: app.fullScreenAsked() }
    Picks { x: 16; y: 84; width: parent.width - 32; height: 220 }
    Verdict { id: worth; objectName: "verdict"; x: 16; y: 312; width: parent.width - 32; height: 74 }
    T { visible: !worth.visible; x: 24; y: 334; width: parent.width - 48; kind: "small"; color: app.noPrices() !== "" ? "#ffd98a" : "#d8ffffff"; text: app.noPrices() !== "" ? app.noPrices() : "Distances are in a straight line. Cheapest within " + app.reach() + "."
        MouseArea { objectName: "key:open"; enabled: app.keyWanted(); anchors.fill: parent; anchors.margins: -12; onClicked: app.askKey(app.st.key_here, "") } }
}
