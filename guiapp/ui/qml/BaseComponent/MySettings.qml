import QtQuick 6.0
import QtQuick.Controls 6.0

ListView {
    id: settingsList
    width: parent ? parent.width * 0.5 : 400
    height: parent ? parent.height * 0.6 : 300
    clip: true
    spacing: 8

    // Simple demo model; replace with real settings model
    model: [
        { name: "Wi-Fi", value: "On" },
        { name: "Bluetooth", value: "Off" },
        { name: "Brightness", value: "80%" },
        { name: "Volume", value: "50%" }
    ]

    delegate: Frame {
        width: settingsList.width
        height: 48
        padding: 8
        Row {
            anchors.fill: parent
            spacing: 12
            Label { text: modelData.name; width: settingsList.width * 0.4 }
            Label { text: String(modelData.value); }
        }
    }

    ScrollBar.vertical: ScrollBar { }
}
