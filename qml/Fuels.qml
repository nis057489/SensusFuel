// what to look for: a grade of petrol, diesel, or chargers
import QtQuick 2.0

Bar {
    property var grades: app.aki ? ["95", "diesel"] : ["95", "98", "diesel"]
    names: app.aki ? ["Premium 91+", "Diesel", "Chargers"] : ["Premium 95+", "98 only", "Diesel", "Chargers"]
    chosen: app.charging ? names.length - 1 : app.st ? Math.max(0, grades.indexOf(app.st.settings.grade)) : 0
    onPicked: {
        if (which === names.length - 1) app.send("set?key=mode&value=charge")
        else { app.send("set?key=grade&value=" + grades[which]); if (app.charging) app.send("set?key=mode&value=fuel") }
    }
}
