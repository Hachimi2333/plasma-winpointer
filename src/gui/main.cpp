#include "control/protocol.hpp"
#include "controller.hpp"
#include <QApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <iostream>

int main(int argc, char** argv)
{
	if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE"))
		QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));

	QApplication app(argc, argv);
	app.setApplicationName(QStringLiteral("plasma-winpointer"));
	app.setApplicationDisplayName(QStringLiteral("Plasma WinPointer"));
	app.setApplicationVersion(QStringLiteral("1.0.0"));
	app.setOrganizationDomain(QStringLiteral("hachimi2333.top"));
	QGuiApplication::setDesktopFileName(QString::fromLatin1(winpointer::appDesktopId));
	app.setWindowIcon(QIcon::fromTheme(
	    QStringLiteral("plasma-winpointer"), QIcon::fromTheme(QStringLiteral("input-mouse"))));

	winpointer::GuiController controller;

	QQmlApplicationEngine engine;
	engine.rootContext()->setContextProperty(QStringLiteral("controller"), &controller);
	engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));

	if (engine.rootObjects().isEmpty())
	{
		std::cerr << "[plasma-winpointer] Failed to load Kirigami QML interface" << std::endl;
		return 1;
	}

	return app.exec();
}
