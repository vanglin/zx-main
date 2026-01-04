## Compile

cd /data/zhenxue/workspace/main/_build/rpi6/guiapp
cmake /data/zhenxue/workspace/main/guiapp -GNinja -DCMAKE_BUILD_TYPE=Release -DQt6_DIR=/data/zhenxue/workspace/os/_build/rpi6/rootfs/lib/cmake/Qt6 -DCMAKE_TOOLCHAIN_FILE=/data/zhenxue/workspace/os/_build/rpi6/toolchain/toolchain.cmake
cmake --build .

## Install

### qt6 archieve

scp -p /data/zhenxue/workspace/os/_build/rpi6/rootfs/lib/libQt6* root@192.168.1.10:/usr/lib/qt6/
scp -pr /data/zhenxue/workspace/os/_build/rpi6/rootfs/plugins  root@192.168.1.10:/usr/lib/qt6/
scp -pr /data/zhenxue/workspace/os/_build/rpi6/rootfs/qml  root@192.168.1.10:/usr/lib/qt6/
scp -r /data/zhenxue/workspace/os/_build/rpi6/rootfs/lib/libjpeg.so.8.3.2 root@192.168.1.10:/usr/lib/aarch64-linux-gnu/

### application resource

scp -p /data/zhenxue/workspace/main/_build/rpi6/guiapp/guiapp root@192.168.1.10:/usr/guiapp/
scp -pr /data/zhenxue/workspace/main/guiapp/ui root@192.168.1.10:/usr/guiapp/
download *.ttf into root@192.168.0.103:/usr/guiapp/fonts/

## Run

export LD_LIBRARY_PATH=/usr/lib/qt6
export QT_PLUGIN_PATH=/usr/lib/qt6/plugins
export QT_QPA_PLATFORM=wayland
./guiapp

## Test

1. 启用Qt全局调试日志（输出插件加载、模块初始化、错误信息）
export QT_DEBUG_PLUGINS=1
2. 启用Qt Wayland模块调试（输出Wayland连接、窗口创建细节）
export QT_WAYLAND_DEBUG=1
3. 启用QML加载调试（输出QML模块查找、解析过程）
export QML_IMPORT_TRACE=1
4. 强制Qt输出警告/错误到终端（避免日志被静默）
export QT_LOGGING_RULES="*.debug=true;qt.wayland.*=true;qt.qml.import=true"
5. 查看窗口信息
wlrctl window list

## References

[wayland-and-qt](https://doc.qt.io/qt-6/zh/wayland-and-qt.html)
