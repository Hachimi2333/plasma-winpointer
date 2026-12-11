#include "gui/controller.hpp"
#include "platform/json_io.hpp"
#include "platform/paths.hpp"
#include <QFile>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QTemporaryDir>
#include <QtTest/QtTest>

class GuiKirigamiTest : public QObject
{
	Q_OBJECT

private slots:
	void initTestCase()
	{
		QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
	}

	void loadsKirigamiQmlWithoutErrorsAndHandlesDraftFlow()
	{
		winpointer::GuiController controller;
		QTRY_VERIFY_WITH_TIMEOUT(controller.valid() && !controller.busy(), 5000);

		QQmlApplicationEngine engine;
		QList<QQmlError> warnings;
		connect(&engine,
		    &QQmlApplicationEngine::warnings,
		    this,
		    [&warnings](const QList<QQmlError>& list)
		    {
			    for (const auto& err : list)
			    {
				    if (err.url().toString().startsWith(QStringLiteral("qrc:/qml/")))
					    warnings.append(err);
			    }
		    });
		engine.rootContext()->setContextProperty(QStringLiteral("controller"), &controller);
		engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));

		QVERIFY2(warnings.isEmpty(), qPrintable(warnings.isEmpty() ? QString() : warnings.first().toString()));
		QCOMPARE(engine.rootObjects().size(), 1);
		auto* root = engine.rootObjects().first();
		QVERIFY(root->findChild<QObject*>("enabledSwitch") != nullptr);
		QVERIFY(root->findChild<QObject*>("speedSlider") != nullptr);
		QVERIFY(root->findChild<QObject*>("speedSpinBox") != nullptr);
		QVERIFY(root->findChild<QObject*>("eppCheckBox") != nullptr);
		QVERIFY(root->findChild<QObject*>("applyButton") != nullptr);
		QVERIFY(root->findChild<QObject*>("revertButton") != nullptr);
		QVERIFY(root->findChild<QObject*>("traceCheckBox") != nullptr);
		QVERIFY(root->findChild<QObject*>("exportButton") != nullptr);
		QVERIFY(root->findChild<QObject*>("resetButton") != nullptr);

		// Draft edit -> dirty -> revert
		QVERIFY(!controller.dirty());
		controller.setPointerSpeed(14);
		controller.setEpp(false);
		QVERIFY(controller.dirty());
		QCOMPARE(controller.draftPointerSpeed(), 14);
		QCOMPARE(controller.draftEpp(), false);
		QVERIFY(controller.canApply());
		QVERIFY(controller.canRevert());

		controller.revert();
		QTRY_VERIFY_WITH_TIMEOUT(!controller.busy(), 5000);
		QVERIFY(!controller.dirty());
		QCOMPARE(controller.draftPointerSpeed(), 10);
		QCOMPARE(controller.draftEpp(), true);

		// Apply offline (no KWin on private bus) still saves config cleanly
		controller.setPointerSpeed(13);
		controller.setTrace(true);
		QSignalSpy applySpy(&controller, &winpointer::GuiController::applyFinished);
		controller.apply();
		QTRY_VERIFY_WITH_TIMEOUT(applySpy.count() == 1 && !controller.busy(), 5000);
		QVERIFY(applySpy.first().at(0).toBool()); // saved == true
		QVERIFY(!controller.dirty());
		const auto saved = winpointer::readConfig();
		QCOMPARE(saved.settings.pointerSpeed, 13);
		QCOMPARE(saved.trace, true);

		// Export diagnostics JSON
		QTemporaryDir tmp;
		QVERIFY(tmp.isValid());
		const QString exportPath = tmp.filePath("diag.json");
		controller.exportDiagnostics(QUrl::fromLocalFile(exportPath));
		QTRY_VERIFY_WITH_TIMEOUT(!controller.busy(), 5000);
		QVERIFY(QFile::exists(exportPath));
		QString readErr;
		const auto exported = winpointer::readJson(exportPath, &readErr);
		QVERIFY2(readErr.isEmpty(), qPrintable(readErr));
		QVERIFY(exported.contains("configuration"));
		QVERIFY(exported.contains("status"));
	}
};

QTEST_MAIN(GuiKirigamiTest)
#include "gui_test.moc"
