import QtQuick 6.0
import QtQuick.Controls 6.0
import Theme 1.0

Rectangle {
    id: root
    signal clicked()
    property alias source: icon.source
    property alias text: label.text
    property int iconWidth: Size.MAIN_BUTTON_WIDTH
    property int iconHeight: Size.MAIN_BUTTON_HEIGHT
    color: "transparent"
    implicitWidth: content.implicitWidth
    implicitHeight: content.implicitHeight

    Column {
        id: content
        spacing: 0
        anchors.fill: parent
        Image {
            id: icon
            width: iconWidth
            height: iconHeight
            fillMode: Image.PreserveAspectFit
            anchors.horizontalCenter: parent.horizontalCenter
        }
        Label {
            id: label
            visible: text.length > 0
            font.pointSize: Size.iconFontSize
            color: Color.getThemeColor().text
            anchors.horizontalCenter: parent.horizontalCenter
        }
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
