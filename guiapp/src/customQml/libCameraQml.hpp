#ifndef LIBCAMERAQML_H
#define LIBCAMERAQML_H

#include <QObject>
#include <QVideoSink>
#include <QImage>
#include <memory>

// Forward declarations to avoid including libcamera headers in the header,
// preventing Qt moc macro collisions.
namespace libcamera {
class CameraManager;
class Camera;
class Stream;
class FrameBuffer;
class FrameBufferAllocator;
class Request;
}

class LibCameraQml : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVideoSink* videoSink READ videoSink WRITE setVideoSink NOTIFY videoSinkChanged)
    Q_PROPERTY(bool isRunning READ isRunning NOTIFY isRunningChanged)
    Q_PROPERTY(QSize frameSize READ frameSize WRITE setFrameSize NOTIFY frameSizeChanged)

public:
    explicit LibCameraQml(QObject *parent = nullptr);
    ~LibCameraQml() override;

    QVideoSink* videoSink() const { return m_videoSink; }
    void setVideoSink(QVideoSink* sink);

    bool isRunning() const { return m_isRunning; }

    // Expose frame size control
    QSize frameSize() const { return m_frameSize; }
    void setFrameSize(const QSize &size) { if (m_frameSize == size) return; m_frameSize = size; Q_EMIT frameSizeChanged(); }

public Q_SLOTS:
    // QML调用：启动/停止摄像头
    void startCamera();
    void stopCamera();

Q_SIGNALS:
    void videoSinkChanged();
    void isRunningChanged();
    void errorOccurred(const QString& error);
    void frameSizeChanged();

private:
    // libcamera帧回调
    void onRequestComplete(libcamera::Request* request);

    // 成员变量
    QVideoSink* m_videoSink = nullptr;
    bool m_isRunning = false;

    // libcamera核心对象
    std::unique_ptr<libcamera::CameraManager> m_cameraManager;
    std::shared_ptr<libcamera::Camera> m_camera;
    std::unique_ptr<libcamera::FrameBufferAllocator> m_allocator;
    std::unique_ptr<libcamera::Request> m_request;
    QSize m_frameSize; // configured viewfinder size
    bool m_stopping = false; // guard to avoid requeue during stop
};

#endif // LIBCAMERAQML_H
