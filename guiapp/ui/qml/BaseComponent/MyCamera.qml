import QtQuick 6.0
import QtMultimedia 6.0
import LibCamera 1.0
import Theme 1.0

Item {
    id: cameraPage
    // Ensure the component has size when used without explicit bindings
    anchors.fill: parent

    LibCamera {
        id: libCamera
        videoSink: preview.videoSink // 绑定到VideoOutput
        onErrorOccurred: console.warn("Libcamera error:", error)
    }

    VideoOutput {
        id: preview
        visible: true
        z: 1000
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 8
        width: parent.width / 4
        height: parent.height / 4
        fillMode: VideoOutput.PreserveAspectFit
    }

    // Visualize the preview area for debugging
    Rectangle {
        anchors.fill: preview
        color: "transparent"
        border.color: "#66FF00"
        border.width: 1
    }

    Component.onCompleted: {
        libCamera.startCamera()
    }

    Component.onDestruction: {
        libCamera.stopCamera()
    }
}