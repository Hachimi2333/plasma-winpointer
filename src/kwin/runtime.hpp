#pragma once
#include "config/config.hpp"
#include "diagnostics.hpp"
#include "input/report.hpp"
#include "input_batch.hpp"
#include "input_session.hpp"
#include <QObject>
#include <array>
#include <memory>

#ifdef PW_TESTING
class TestBackend;
#endif

namespace winpointer
{
class PointerRuntime : public QObject
{
public:
	PointerRuntime();
	~PointerRuntime() override;
	QJsonObject status() const;
	QJsonObject deviceList() const;
	QJsonObject diagnosticSnapshot() const
	{
		return diagnostics.snapshot(config.trace, fault);
	}
	QJsonObject applyConfig();
	QJsonObject setTemporaryEnabled(bool enabled);
	QJsonObject resetState();
	QJsonObject shutdown();
#ifdef PW_TESTING
	QString TestHotplug();
	QString TestEnvironment() const;
	QString TestReports(const QString& payload);
#endif

private:
	bool deactivate();
	void fail(const QString& message);
	void apply();
	void motion(const QPointF& delta,
	    const QPointF& raw,
	    std::chrono::microseconds time,
	    KWin::InputDevice* source,
	    const QString& sys);
	void replay(std::span<const PwReport> reports, std::span<Device*> mapped);
	InputBatch batch;
	InputSession session;
	Config config;
	PointerEngine engine;
	std::optional<bool> temporary;
	bool compatibility = false;
	QString fault;
	InputDiagnostics diagnostics;
#ifdef PW_TESTING
	TestBackend* testBackend = nullptr;
#endif
};
} // namespace winpointer
