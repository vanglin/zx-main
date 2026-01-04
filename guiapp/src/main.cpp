#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QFontDatabase>
#include <QVariantMap>

#include "pageSource.hpp"
#include "pageDataList.hpp"
#include "customQml/libCameraQml.hpp"

int main(int argc, char *argv[])
{
	QGuiApplication app(argc, argv);

	// Register custom QML types
	qmlRegisterType<LibCameraQml>("LibCamera", 1, 0, "LibCamera");

	// Add Font Path
	QFontDatabase::addApplicationFont("/usr/guiapp/fonts/DejaVuSans.ttf");

	QQmlApplicationEngine engine;

	// Add search path for QML,js modules
	engine.addImportPath("/usr/lib/qt6/qml");
	engine.addImportPath("/usr/guiapp/ui");
	engine.addImportPath("/usr/guiapp/ui/qml");

	// init main page source
	PageSource pageSource(&engine);
	pageSource.setTitle("Hi, what can I do for you?");
	auto* model = new PageDataList(&pageSource);
	// Use QVariantMap-based API for easier future extension
	model->addItem(QVariantMap{{"delegate", "Settings"}});
	model->addItem(QVariantMap{{"delegate", "Camera"}});
	pageSource.setDataList(model);
	engine.rootContext()->setContextProperty("pageSource", &pageSource);

	const QUrl mainQml = QUrl::fromLocalFile("/usr/guiapp/ui/qml/main.qml");
	engine.load(mainQml);
	if (engine.rootObjects().isEmpty()) {
		return -1; // failed to load QML
	}

	return app.exec();
}