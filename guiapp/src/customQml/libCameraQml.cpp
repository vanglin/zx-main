// Temporarily undef Qt macros to avoid conflicts with libcamera's Signal API
#ifdef emit
#undef emit
#endif
#ifdef signals
#undef signals
#endif
#ifdef slots
#undef slots
#endif

// Include libcamera first to avoid Qt macro clashes
#include <libcamera/stream.h>
#include <libcamera/camera.h>
#include <libcamera/request.h>
#include <libcamera/framebuffer_allocator.h>
#include <libcamera/camera_manager.h>
#include <libcamera/framebuffer.h>

#include <sys/mman.h>
#include <unistd.h>

#include "libCameraQml.hpp"
#include <QDebug>
#include <QVideoFrame>

LibCameraQml::LibCameraQml(QObject *parent) : QObject(parent)
{
    // 初始化libcamera管理器
    m_cameraManager = std::make_unique<libcamera::CameraManager>();
    try {
        m_cameraManager->start();
    } catch (const std::exception& e) {
        emit errorOccurred(QString("Libcamera init failed: %1").arg(e.what()));
        return;
    }

    // 检查摄像头数量
    if (m_cameraManager->cameras().empty()) {
        emit errorOccurred("No cameras found!");
        return;
    }

    // 选择第一个摄像头
    m_camera = m_cameraManager->cameras()[0];
    if (m_camera->acquire() != 0) {
        emit errorOccurred("Failed to acquire camera!");
        m_camera.reset();
        return;
    }
}

LibCameraQml::~LibCameraQml()
{
    stopCamera();
    if (m_camera) {
        m_camera->release();
    }
    if (m_cameraManager) {
        m_cameraManager->stop();
    }
}

void LibCameraQml::setVideoSink(QVideoSink* sink)
{
    if (m_videoSink == sink) return;
    m_videoSink = sink;
    emit videoSinkChanged();
}

void LibCameraQml::startCamera()
{
    if (m_isRunning || !m_camera) return;

    // 配置摄像头：选择视图取景角色
    auto config = m_camera->generateConfiguration({libcamera::StreamRole::Viewfinder});
    // 根据用户设置的 m_frameSize 来配置分辨率；若未设置，则使用默认并写回
    if (m_frameSize.isValid() && m_frameSize.width() > 0 && m_frameSize.height() > 0) {
        config->at(0).size = libcamera::Size(m_frameSize.width(), m_frameSize.height());
    } else {
        // IMX219 (Camera Module v2) 默认支持的分辨率：
        // 1080p47: 1920 × 1080
        // 1640 × 1232p41: 1640 × 1232
        // 640 × 480p206: 640 × 480
        config->at(0).size = libcamera::Size(1920, 1080); // 分辨率按需调整
        m_frameSize = QSize(config->at(0).size.width, config->at(0).size.height);
    }

    if (m_camera->configure(config.get()) != 0) {
        emit errorOccurred("Failed to configure camera!");
        return;
    }

    // 分配帧缓冲区
    m_allocator = std::make_unique<libcamera::FrameBufferAllocator>(m_camera);
    if (m_allocator->allocate(config->at(0).stream()) < 0) {
        emit errorOccurred("Failed to allocate frame buffers!");
        return;
    }

    // 创建请求并绑定回调
    m_request = m_camera->createRequest();
    const libcamera::Stream* stream = config->at(0).stream();
    // FrameBufferAllocator::buffers expects non-const Stream*
    auto& bufVec = m_allocator->buffers(const_cast<libcamera::Stream*>(stream));
    if (bufVec.empty()) {
        emit errorOccurred("No frame buffers available!");
        return;
    }
    libcamera::FrameBuffer* buffer = bufVec.at(0).get();
    m_request->addBuffer(stream, buffer);
    // 连接到Camera的requestCompleted信号
    m_camera->requestCompleted.connect(this, &LibCameraQml::onRequestComplete);

    // 启动摄像头
    if (m_camera->start() != 0) {
        emit errorOccurred("Failed to start camera!");
        return;
    }

    // 提交第一个请求
    m_camera->queueRequest(m_request.get());

    m_isRunning = true;
    emit isRunningChanged();
}

void LibCameraQml::stopCamera()
{
    if (!m_isRunning) return;

    m_stopping = true;

    // Disconnect signal to avoid callbacks during teardown
    if (m_camera)
        m_camera->requestCompleted.disconnect(this, &LibCameraQml::onRequestComplete);

    if (m_camera) {
        m_camera->stop();
    }

    m_request.reset();
    m_allocator.reset();

    m_isRunning = false;
    emit isRunningChanged();

    m_stopping = false;
}

void LibCameraQml::onRequestComplete(libcamera::Request* request)
{
    if (m_stopping)
        return;
    if (!request || request->status() != libcamera::Request::RequestComplete) {
        request->reuse(libcamera::Request::ReuseBuffers);
        if (m_camera && m_isRunning)
            m_camera->queueRequest(request);
        return;
    }

    if (!m_videoSink) {
        request->reuse(libcamera::Request::ReuseBuffers);
        if (m_camera && m_isRunning)
            m_camera->queueRequest(request);
        return;
    }

    const auto &buffers = request->buffers();
    if (buffers.empty()) {
        request->reuse(libcamera::Request::ReuseBuffers);
        if (m_camera && m_isRunning)
            m_camera->queueRequest(request);
        return;
    }

    libcamera::FrameBuffer *fb = buffers.begin()->second; // FrameBuffer*
    if (!fb) {
        request->reuse(libcamera::Request::ReuseBuffers);
        if (m_camera && m_isRunning)
            m_camera->queueRequest(request);
        return;
    }

    const auto &planes = fb->planes();
    if (planes.empty()) {
        request->reuse(libcamera::Request::ReuseBuffers);
        if (m_camera && m_isRunning)
            m_camera->queueRequest(request);
        return;
    }

    // Auto-detect layout: XRGB8888 (1 plane) vs NV12 (2) vs YUV420 (3)
    const auto &meta = fb->metadata();
    int width = m_frameSize.width();
    int height = m_frameSize.height();
    const auto &mplanes = meta.planes();

    // Single-plane XRGB8888 fast path
    if (planes.size() == 1) {
        const auto &p0 = planes[0];
        void *addr = mmap(nullptr, p0.length, PROT_READ, MAP_SHARED, p0.fd.get(), p0.offset);
        if (addr == MAP_FAILED || addr == nullptr) {
            request->reuse(libcamera::Request::ReuseBuffers);
            if (m_camera && m_isRunning)
                m_camera->queueRequest(request);
            return;
        }

        int bytesUsed = (mplanes.size() > 0) ? mplanes[0].bytesused : 0;
        int srcStride = (bytesUsed > 0 && height > 0) ? (bytesUsed / height) : (width * 4);
        if (srcStride < width * 4) srcStride = width * 4;

        const int dstStride = width * 4;
        QByteArray rgba;
        rgba.resize(dstStride * height);

        const uint8_t *src = static_cast<const uint8_t *>(addr);
        uint8_t *dst = reinterpret_cast<uint8_t *>(rgba.data());
        for (int y = 0; y < height; ++y) {
            const uint8_t *s = src + y * srcStride;
            uint8_t *d = dst + y * dstStride;
            for (int x = 0; x < width; ++x) {
                // XRGB8888 little-endian in memory: B G R X -> RGBA
                d[0] = s[2];
                d[1] = s[1];
                d[2] = s[0];
                d[3] = 0xFF;
                s += 4;
                d += 4;
            }
        }

        QVideoFrameFormat fmt(QSize(width, height), QVideoFrameFormat::Format_RGBA8888);
        QVideoFrame frame(fmt);
        if (frame.map(QVideoFrame::WriteOnly)) {
            uchar *dst0 = frame.bits(0);
            const int dstSize = frame.mappedBytes(0);
            const int copySize = qMin(dstSize, rgba.size());
            memcpy(dst0, rgba.constData(), copySize);
            frame.unmap();
            m_videoSink->setVideoFrame(frame);
        }

        munmap(addr, p0.length);

        request->reuse(libcamera::Request::ReuseBuffers);
        if (m_camera && m_isRunning)
            m_camera->queueRequest(request);
        return;
    }

    // Map planes
    void *addrY = nullptr;
    void *addrU = nullptr;
    void *addrV = nullptr;
    void *addrUV = nullptr; // for NV12

    // Y plane
    const auto &pY = planes[0];
    addrY = mmap(nullptr, pY.length, PROT_READ, MAP_SHARED, pY.fd.get(), pY.offset);
    if (addrY == MAP_FAILED || addrY == nullptr) {
        request->reuse(libcamera::Request::ReuseBuffers);
        if (m_camera)
            m_camera->queueRequest(request);
        return;
    }

    bool isNV12 = (planes.size() == 2);
    if (!isNV12 && planes.size() < 3) {
        // Unsupported layout; clean up and skip
        munmap(addrY, pY.length);
        request->reuse(libcamera::Request::ReuseBuffers);
        if (m_camera && m_isRunning)
            m_camera->queueRequest(request);
        return;
    }

    if (isNV12) {
        const auto &pUV = planes[1];
        addrUV = mmap(nullptr, pUV.length, PROT_READ, MAP_SHARED, pUV.fd.get(), pUV.offset);
        if (addrUV == MAP_FAILED || addrUV == nullptr) {
            munmap(addrY, pY.length);
            request->reuse(libcamera::Request::ReuseBuffers);
            if (m_camera)
                m_camera->queueRequest(request);
            return;
        }
    } else {
        const auto &pU = planes[1];
        const auto &pV = planes[2];
        addrU = mmap(nullptr, pU.length, PROT_READ, MAP_SHARED, pU.fd.get(), pU.offset);
        addrV = mmap(nullptr, pV.length, PROT_READ, MAP_SHARED, pV.fd.get(), pV.offset);
        if (addrU == MAP_FAILED || addrU == nullptr || addrV == MAP_FAILED || addrV == nullptr) {
            munmap(addrY, pY.length);
            if (addrU && addrU != MAP_FAILED) munmap(addrU, pU.length);
            if (addrV && addrV != MAP_FAILED) munmap(addrV, pV.length);
            request->reuse(libcamera::Request::ReuseBuffers);
            if (m_camera)
                m_camera->queueRequest(request);
            return;
        }
    }

    // Derive strides safely from bytesused where available
    auto safeDiv = [](int a, int b) { return (b > 0) ? (a / b) : 0; };
    int yBytesUsed = (mplanes.size() > 0) ? mplanes[0].bytesused : 0;
    int yStride = (yBytesUsed > 0) ? safeDiv(yBytesUsed, height) : width;
    if (yStride < width) yStride = width;

    int cHeight = (height + 1) / 2;
    int uStride = 0, vStride = 0, uvStride = 0;
    if (isNV12) {
        int uvBytesUsed = (mplanes.size() > 1) ? mplanes[1].bytesused : 0;
        uvStride = (uvBytesUsed > 0) ? safeDiv(uvBytesUsed, cHeight) : width;
        if (uvStride < width) uvStride = width; // NV12 UV stride is often width
    } else {
        int uBytesUsed = (mplanes.size() > 1) ? mplanes[1].bytesused : 0;
        int vBytesUsed = (mplanes.size() > 2) ? mplanes[2].bytesused : 0;
        uStride = (uBytesUsed > 0) ? safeDiv(uBytesUsed, cHeight) : (width / 2);
        vStride = (vBytesUsed > 0) ? safeDiv(vBytesUsed, cHeight) : (width / 2);
        if (uStride < width / 2) uStride = width / 2;
        if (vStride < width / 2) vStride = width / 2;
    }

    // Prepare RGBA8888 output
    const int dstStride = width * 4;
    QByteArray rgba;
    rgba.resize(dstStride * height);

    const uint8_t *Y = static_cast<const uint8_t *>(addrY);
    const uint8_t *U = static_cast<const uint8_t *>(addrU);
    const uint8_t *V = static_cast<const uint8_t *>(addrV);
    const uint8_t *UV = static_cast<const uint8_t *>(addrUV);
    uint8_t *dst = reinterpret_cast<uint8_t *>(rgba.data());

    auto clamp = [](int v) -> uint8_t { return v < 0 ? 0 : (v > 255 ? 255 : v); };

    // BT.601 conversion (approx), treating input as limited range YUV
    for (int y = 0; y < height; ++y) {
        const uint8_t *rowY = Y + y * yStride;
        const uint8_t *rowU = nullptr;
        const uint8_t *rowV = nullptr;
        const uint8_t *rowUV = nullptr;
        if (isNV12) {
            rowUV = UV + (y / 2) * uvStride;
        } else {
            rowU = U + (y / 2) * uStride;
            rowV = V + (y / 2) * vStride;
        }

        uint8_t *rowDst = dst + y * dstStride;
        for (int x = 0; x < width; ++x) {
            int Yv = rowY[x];
            int Uv, Vv;
            if (isNV12) {
                int col = (x / 2) * 2;
                Uv = rowUV[col + 0];
                Vv = rowUV[col + 1];
            } else {
                Uv = rowU[x / 2];
                Vv = rowV[x / 2];
            }

            // Convert
            int C = Yv - 16;
            int D = Uv - 128;
            int E = Vv - 128;
            int R = clamp((298 * C + 409 * E + 128) >> 8);
            int G = clamp((298 * C - 100 * D - 208 * E + 128) >> 8);
            int B = clamp((298 * C + 516 * D + 128) >> 8);

            rowDst[x * 4 + 0] = static_cast<uint8_t>(R);
            rowDst[x * 4 + 1] = static_cast<uint8_t>(G);
            rowDst[x * 4 + 2] = static_cast<uint8_t>(B);
            rowDst[x * 4 + 3] = 0xFF;
        }
    }

    // Push to sink
    QVideoFrameFormat fmt(QSize(width, height), QVideoFrameFormat::Format_RGBA8888);
    QVideoFrame frame(fmt);
    if (frame.map(QVideoFrame::WriteOnly)) {
        uchar *dst0 = frame.bits(0);
        const int dstSize = frame.mappedBytes(0);
        const int copySize = qMin(dstSize, rgba.size());
        memcpy(dst0, rgba.constData(), copySize);
        frame.unmap();
        m_videoSink->setVideoFrame(frame);
    }

    // Unmap planes
    munmap(addrY, pY.length);
    if (isNV12) {
        const auto &pUV = planes[1];
        munmap(addrUV, pUV.length);
    } else {
        const auto &pU = planes[1];
        const auto &pV = planes[2];
        munmap(addrU, pU.length);
        munmap(addrV, pV.length);
    }

    // Requeue the request for continuous capture
    request->reuse(libcamera::Request::ReuseBuffers);
    if (m_camera && m_isRunning)
        m_camera->queueRequest(request);
}
