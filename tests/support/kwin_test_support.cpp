#include "engine/reference_model.hpp"
#include "input/capture.hpp"
#include "input/validation.hpp"
#include "kwin/runtime.hpp"
#include "virtual_devices.hpp"
#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <cstring>
#include <kwin/core/output.h>
#include <kwin/input.h>
#include <kwin/workspace.h>

namespace winpointer
{
namespace
{
QString jsonText(const QJsonObject& json)
{
	return QString::fromUtf8(QJsonDocument(json).toJson(QJsonDocument::Compact));
}
} // namespace

QString PointerRuntime::TestHotplug()
{
	if (!testBackend || !QCoreApplication::arguments().contains("--virtual"))
		return "{}";
	auto* old = testBackend->mice[1];
	const auto sys = old->sys;
	Q_EMIT testBackend->deviceRemoved(old);
	delete old;
	auto* replacement = new TestMouse(sys, false);
	testBackend->mice[1] = replacement;
	Q_EMIT testBackend->deviceAdded(replacement);
	session.devices().entries.at(replacement).eligible = true;
	return jsonText(status());
}

QString PointerRuntime::TestEnvironment() const
{
	return jsonText({{"DISPLAY", qEnvironmentVariable("DISPLAY")},
	    {"WAYLAND_DISPLAY", qEnvironmentVariable("WAYLAND_DISPLAY")},
	    {"XAUTHORITY", qEnvironmentVariable("XAUTHORITY")}});
}

QString PointerRuntime::TestReports(const QString& payload)
{
	if (!QCoreApplication::arguments().contains("--virtual") || qgetenv("PLASMA_WINPOINTER_ISOLATED_TEST") != "1")
		return "{}";
	if (!testBackend)
	{
		auto backend = std::make_unique<TestBackend>();
		testBackend = backend.get();
		KWin::input()->addInputBackend(std::move(backend));
		for (auto* m : testBackend->mice)
			session.devices().entries.at(m).eligible = !m->isTouchpad();
	}
	const auto input = QJsonDocument::fromJson(payload.toUtf8()).object();
	const auto list = input["reports"].toArray();
	if (list.isEmpty())
		return "{}";
	if (input["center"].toBool(true))
		KWin::input()->warpPointer(KWin::workspace()->geometry().center());
	if (input["position"].isArray())
	{
		const auto p = input["position"].toArray();
		KWin::input()->warpPointer({p[0].toDouble(), p[1].toDouble()});
	}
	if (input["reset"].toBool(true))
		resetState();
	const auto testConfig = parseConfig(status()["settings"].toObject());
	test::ReferenceModel reference(testConfig.settings);
	MotionSpy spy;
	KWin::input()->installInputEventSpy(&spy);
	QPointF sum, raw;
	std::uint64_t timestamp = 0;
	QJsonArray expected;
	auto* first = testBackend->mice.at(list[0].toObject()["device"].toInt());
	for (const auto& value : list)
	{
		const auto o = value.toObject();
		const int which = o["device"].toInt();
		PwReport r{o["dx"].toDouble(),
		    o["dy"].toDouble(),
		    o["x"].toDouble(),
		    o["y"].toDouble(),
		    static_cast<std::uint64_t>(o["time"].toDouble()),
		    {}};
		auto* m = testBackend->mice.at(which);
		std::strncpy(r.sysName, m->sys.toLocal8Bit().constData(), sizeof(r.sysName) - 1);
		if (session.active())
			capture::appendForTest(r);
		sum += QPointF(r.dx, r.dy);
		raw += QPointF(r.rawX, r.rawY);
		timestamp = r.timeUsec;
		QPointF expectedDelta(r.dx, r.dy);
		if (session.active() && !m->pad && !testConfig.excluded.contains(session.devices().entries.at(m).id))
		{
			const auto integer = rawMotion(r.rawX, r.rawY);
			if (integer)
			{
				// Matches motion_replay.cpp Wayland logical 96-DPI alignment.
				auto out = reference.apply(*integer, 96);
				expectedDelta = {double(out.x), double(out.y)};
			}
		}
		expected.append(QJsonObject{{"dx", expectedDelta.x()},
		    {"dy", expectedDelta.y()},
		    {"raw_x", r.rawX},
		    {"raw_y", r.rawY},
		    {"device", m->name()},
		    {"time", double(r.timeUsec)}});
	}
	if (input["corrupt"].toBool())
		raw.rx() += 1;
	if (input["overflow"].toBool() && session.active())
		for (std::size_t i = 0; i <= PW_REPORT_CAPACITY; ++i)
			capture::appendForTest({});
	Q_EMIT first->pointerMotion(sum, raw, std::chrono::microseconds(timestamp), first);
	Q_EMIT first->pointerFrame(first);
	KWin::input()->uninstallInputEventSpy(&spy);
	QJsonObject result{{"observed", spy.samples}, {"positions", spy.positions}, {"status", status()}};
	if (input["reset"].toBool(true))
		result["expected"] = expected;
	return jsonText(result);
}
} // namespace winpointer
