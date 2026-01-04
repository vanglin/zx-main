
import QtQuick 6.0
import QtQuick.Window 6.0
import QtQuick.Controls 6.0
import BaseComponent 1.0
import Theme 1.0

Window {
    id: main
    width: Size.SCREEN_WIDTH
    height: Size.SCREEN_HEIGHT
    visibility: Window.FullScreen
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    color: Color.getThemeColor().background
    title: "guiapp"

    // Predefine page components to use with Loader
    property Component settingsComp: Component { MySettings { objectName: "Settings" } }
    property Component cameraComp: Component { MyCamera { objectName: "Camera" } }

    Image {
        id: background
        anchors.fill: parent
        fillMode: Image.PreserveAspectFit
        source: "/usr/guiapp/ui/background/main.jpg"
    }

    MyText {
        id: subtitle
        text: pageSource ? pageSource.title : ""
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin: 20
    }

    Loader {
        id: pageLoader
        anchors.fill: parent
        sourceComponent: null
        onLoaded: {
            console.warn("LoaderCompleted: page loaded ->", item ? item.objectName : "none")
        }
    }

    GridView {
        id: menuGrid
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.leftMargin: 30
        anchors.bottomMargin: 30
        width: parent.width * 0.6
        height: parent.height * 0.3
        cellWidth: 200
        cellHeight: 200
        model: pageSource ? pageSource.dataList : null
        delegate: MyButton {
            // For QAbstractItemModel, role names are exposed directly, not under modelData!
            text: delegate
            source: "qrc:/source/svg/" + String(delegate).toLowerCase() + ".svg"
            onClicked: {
                console.warn("Clicked on " + delegate.toString())
                loadPage(delegate)
            }
        }
    }

    function loadPage(name) {
        var comp = null
        if (name === "Settings") {
            comp = settingsComp
        } else if (name === "Camera") {
            comp = cameraComp
        }
        pageLoader.sourceComponent = comp
    }
}