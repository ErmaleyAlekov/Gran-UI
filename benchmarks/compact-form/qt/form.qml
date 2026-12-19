import QtQuick
Rectangle {
    width: 960; height: 620; color: "#202830"
    property int tick: 0
    Timer { interval: 50; running: true; repeat: true; onTriggered: tick = (tick + 1) % 101 }
    Column {
        x: 24; y: 24; spacing: 10
        Text { text: "Activity monitor"; font.pixelSize: 24; color: "white" }
        Repeater {
            model: 8
            Column {
                required property int index
                spacing: 10
                Text { text: "Channel " + (index + 1); font.pixelSize: 16; color: "white" }
                Rectangle {
                    width: 880; height: 12; color: "#354451"
                    Rectangle { height: 12; width: 8.8 * ((tick + index * 11 + 10) % 101); color: "#59b8ed" }
                }
            }
        }
    }
}
