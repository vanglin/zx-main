import QtQuick 6.0
import Theme 1.0

Item {
    id: myText
    property alias text: label.text
    property int fontSize: Size.titleFontSize
    property color textColor: Color.getThemeColor().text
    property int fontWeight: Font.Normal
    property bool wrapMode: false
    width: label.contentWidth
    height: label.contentHeight

    Text {
        id: label
        anchors.fill: parent
        font.pixelSize: myText.fontSize
        color: myText.textColor
        font.weight: myText.fontWeight
        wrapMode: myText.wrapMode ? Text.WordWrap : Text.NoWrap
    }
}