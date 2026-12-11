#include "controller.hpp"
#include "platform/paths.hpp"
#include "worker.hpp"
#include <QClipboard>
#include <QDBusServiceWatcher>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHash>
#include <QJsonArray>
#include <QPointer>
#include <QSet>

static void initPlasmaWinPointerQmlResources()
{
	Q_INIT_RESOURCE(qml);
}

namespace winpointer
{
namespace
{
QString displayText(const QJsonValue& value)
{
	if (value.isUndefined() || value.isNull())
		return "—";
	const auto s = value.toVariant().toString();
	return s.isEmpty() ? "—" : s;
}

QString yesNo(const QJsonValue& value)
{
	return value.isUndefined() ? "—" : value.toBool() ? "是" : "否";
}

QString stateName(const QJsonValue& value)
{
	static const QHash<QString, QString> labels{{"active", "正在生效"},
	    {"idle", "已启用，等待鼠标输入"},
	    {"disabled", "已停用"},
	    {"error", "运行故障"},
	    {"ready", "就绪"},
	    {"not-installed", "未安装"},
	    {"pending-login", "需要重新登录"},
	    {"repair-required", "需要重新编译安装"},
	    {"unsupported", "KWin 版本尚未支持"},
	    {"blocked", "已阻止加载"},
	    {"pending-kwin", "等待 Plasma 会话"},
	    {"load-failed", "模块加载失败"}};
	return labels.value(value.toString(), displayText(value));
}
} // namespace

GuiController::GuiController(QObject* parent) : QObject(parent), m_worker(new GuiWorker)
{
	initPlasmaWinPointerQmlResources();
	m_worker->moveToThread(&m_thread);
	connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
	m_thread.start();
	m_poll.setInterval(2000);
	m_attributes.setInterval(30000);
	connect(&m_poll,
	    &QTimer::timeout,
	    this,
	    [this]
	    {
		    refresh(false);
	    });
	connect(&m_attributes,
	    &QTimer::timeout,
	    this,
	    [this]
	    {
		    if (m_busy)
			    return;
		    const Page currentPage = m_page;
		    dispatch(
		        [currentPage](GuiWorker* w)
		        {
			        return GuiResult{w->inspect(currentPage, false, true), {}, {}};
		        });
	    });
	auto* kwin = new QDBusServiceWatcher(
	    "org.kde.KWin", QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForOwnerChange, this);
	connect(kwin,
	    &QDBusServiceWatcher::serviceOwnerChanged,
	    this,
	    [this]
	    {
		    refresh(true);
	    });
	// Watching parents keeps QSaveFile's atomic replacement visible to other windows.
	connect(&m_files,
	    &QFileSystemWatcher::fileChanged,
	    this,
	    [this]
	    {
		    refresh(true);
	    });
	connect(&m_files,
	    &QFileSystemWatcher::directoryChanged,
	    this,
	    [this]
	    {
		    if (!m_busy)
		    {
			    const Page currentPage = m_page;
			    dispatch(
			        [currentPage](GuiWorker* w)
			        {
				        return GuiResult{w->inspect(currentPage, false, true), {}, {}};
			        });
		    }
		    else
		    {
			    m_pending = true;
		    }
	    });
	m_poll.start();
	m_attributes.start();
	QTimer::singleShot(0,
	    this,
	    [this]
	    {
		    refresh(true);
	    });
}

GuiController::~GuiController()
{
	m_thread.quit();
	m_thread.wait();
}

QString GuiController::configFile() const
{
	return configPath();
}

QString GuiController::bannerMessage() const
{
	QString text;
	if (!configError().isEmpty())
		text = "配置无效，已禁止保存：" + configError() + "\n" + configFile();
	else if (conflict())
		text = "配置已被外部修改，草稿已保留。请撤销修改以重新加载。";
	else
		text = m_message;
	const auto runtimeError = m_status["error"].toString();
	if (!runtimeError.isEmpty() && !text.contains(runtimeError))
		text += (text.isEmpty() ? "" : "\n") + runtimeError;
	return text;
}

QString GuiController::runtimeSummary() const
{
	const QString health = m_status["healthy"].isUndefined() ? "正在检查…"
	                       : m_status["healthy"].toBool()    ? "正常"
	                                                         : "需要处理";
	return stateName(m_status["state"]) + "  ·  实际生效：" + yesNo(m_status["active"]) + "  ·  健康：" + health;
}

QString GuiController::draftStateText() const
{
	return conflict() ? "外部配置已变化" : dirty() ? "有未应用的修改" : "草稿与保存配置一致";
}

QVariantMap GuiController::statusFacts() const
{
	return {{"state", stateName(m_status["state"])},
	    {"configured_enabled", yesNo(m_status["configured_enabled"])},
	    {"loaded", yesNo(m_status["loaded"])},
	    {"active", yesNo(m_status["active"])},
	    {"temporary_override", yesNo(m_status["temporary_override"])},
	    {"healthy",
	        m_status["healthy"].isUndefined() ? "正在检查…"
	        : m_status["healthy"].toBool()    ? "正常"
	                                          : "需要处理"},
	    {"startup_state", stateName(m_status["startup_state"])},
	    {"running_compatible", yesNo(m_status["running_compatible"])},
	    {"startup_compatible", yesNo(m_status["startup_compatible"])},
	    {"repair_required", yesNo(m_status["repair_required"])},
	    {"relogin_required", yesNo(m_status["relogin_required"])},
	    {"installed_kwin_version", displayText(m_status["installed_kwin_version"])}};
}

QVariantMap GuiController::diagnosticFacts() const
{
	const auto sample = m_diagnostics["last"].toObject();
	auto pairText = [&](const char* key) -> QString
	{
		const auto values = sample[key].toArray();
		return values.size() == 2 ? displayText(values[0]) + ", " + displayText(values[1]) : "—";
	};
	const QString lastAge =
	    m_diagnostics["last_age_ms"].toInt(-1) >= 0 ? displayText(m_diagnostics["last_age_ms"]) + " ms" : "尚无输入样本";
	const QString display =
	    sample.contains("scale") ? displayText(sample["scale"]) + " / " + displayText(sample["dpi"]) + " DPI" : "—";
	const QString traceState = m_diagnostics["trace_enabled"].isUndefined() ? "—"
	                           : m_diagnostics["trace_enabled"].toBool()    ? "记录中"
	                                                                        : "已关闭";
	const QString traceSamples = m_diagnostics.contains("trace_samples")
	                                 ? displayText(m_diagnostics["trace_samples"]) + " / " +
	                                       displayText(m_diagnostics["trace_capacity"])
	                                 : "—";
	return {{"processed", displayText(m_diagnostics["processed"])},
	    {"passthrough", displayText(m_diagnostics["passthrough"])},
	    {"batches", displayText(m_diagnostics["batches"])},
	    {"last_age_ms", lastAge},
	    {"device", displayText(sample["device"])},
	    {"raw", pairText("raw")},
	    {"output", pairText("output")},
	    {"display", display},
	    {"trace_enabled", traceState},
	    {"trace_samples", traceSamples}};
}

void GuiController::syncDeviceModel()
{
	m_deviceModel.update(devices(), canEdit());
}

void GuiController::dispatch(
    const std::function<GuiResult(GuiWorker*)>& operation, const std::function<void(const GuiResult&)>& complete)
{
	if (m_busy)
		return;
	m_busy = true;
	syncDeviceModel();
	emit changed();
	QPointer<GuiController> guard(this);
	auto* worker = m_worker;
	QMetaObject::invokeMethod(
	    worker,
	    [worker, guard, operation, complete]
	    {
		    const auto result = operation(worker);
		    if (!guard)
			    return;
		    QMetaObject::invokeMethod(
		        guard,
		        [guard, result, complete]
		        {
			        if (!guard)
				        return;
			        guard->m_busy = false;
			        guard->accept(result.snapshot);
			        if (complete)
				        complete(result);
			        guard->syncDeviceModel();
			        emit guard->changed();
			        if (guard->m_pending)
			        {
				        const bool full = guard->m_fullPending;
				        guard->m_pending = guard->m_fullPending = false;
				        QTimer::singleShot(0,
				            guard,
				            [guard, full]
				            {
					            if (guard)
						            guard->refresh(full);
				            });
			        }
		        },
		        Qt::QueuedConnection);
	    },
	    Qt::QueuedConnection);
}

void GuiController::accept(const GuiSnapshot& snapshot)
{
	if (m_config.accept(snapshot.configuration))
		m_message = "配置已被外部修改。草稿已保留，请撤销修改以重新加载。";
	m_status = snapshot.status;
	if (snapshot.devices)
	{
		m_devices = *snapshot.devices;
		m_devicesError = snapshot.devicesError;
	}
	if (snapshot.diagnostics)
	{
		m_diagnostics = *snapshot.diagnostics;
		if (!snapshot.diagnosticsError.isEmpty())
			m_diagnostics["error"] = snapshot.diagnosticsError;
	}
	QStringList watch;
	for (const auto& path : snapshot.paths)
	{
		if (QFileInfo::exists(path))
			watch << path;
		auto parent = QFileInfo(path).path();
		while (!QFileInfo::exists(parent) && parent != "/")
			parent = QFileInfo(parent).path();
		watch << parent;
	}
	watch.removeDuplicates();
	const auto old = m_files.files() + m_files.directories();
	QStringList remove, add;
	for (const auto& path : old)
		if (!watch.contains(path))
			remove << path;
	for (const auto& path : watch)
		if (!old.contains(path))
			add << path;
	if (!remove.isEmpty())
		m_files.removePaths(remove);
	if (!add.isEmpty())
		m_files.addPaths(add);
}

QList<DeviceInfo> GuiController::devices() const
{
	auto list = m_devices;
	QSet<QString> connected;
	for (auto& device : list)
	{
		connected.insert(device.id);
		device.excluded = m_config.value().excluded.contains(device.id);
	}
	auto known = m_config.savedValue().excluded + m_config.value().excluded;
	known.removeDuplicates();
	for (const auto& id : known)
		if (!connected.contains(id))
			list.append({id, "未连接的设备", true, false, false, m_config.value().excluded.contains(id)});
	return list;
}

void GuiController::setPage(Page page)
{
	if (m_page == page)
		return;
	m_page = page;
	emit changed();
	refresh(false);
}

void GuiController::setPageIndex(int index)
{
	if (index < 0 || index > 2)
		return;
	setPage(static_cast<Page>(index));
}

void GuiController::edit(const std::function<void(Config&)>& change)
{
	if (!valid() || m_applying)
		return;
	m_config.edit(change);
	m_message.clear();
	syncDeviceModel();
	emit changed();
}

void GuiController::setEnabled(bool enabled)
{
	edit(
	    [enabled](Config& c)
	    {
		    c.enabled = enabled;
	    });
}

void GuiController::setPointerSpeed(int speed)
{
	if (speed < 1 || speed > 20)
		return;
	edit(
	    [speed](Config& c)
	    {
		    c.settings.pointerSpeed = static_cast<std::uint8_t>(speed);
	    });
}

void GuiController::setEpp(bool enhanced)
{
	edit(
	    [enhanced](Config& c)
	    {
		    c.settings.enhancePointerPrecision = enhanced;
	    });
}

void GuiController::setTrace(bool trace)
{
	edit(
	    [trace](Config& c)
	    {
		    c.trace = trace;
	    });
}

void GuiController::setExcluded(const QString& id, bool excluded)
{
	for (const auto& device : devices())
		if (device.id == id && device.eligible)
		{
			edit(
			    [&](Config& c)
			    {
				    c.excluded.removeAll(id);
				    if (excluded)
					    c.excluded.append(id);
			    });
			return;
		}
}

void GuiController::refresh(bool full)
{
	if (m_busy)
	{
		m_pending = true;
		m_fullPending |= full;
		return;
	}
	const Page currentPage = m_page;
	dispatch(
	    [currentPage, full](GuiWorker* w)
	    {
		    return GuiResult{w->inspect(currentPage, full), {}, {}};
	    });
}

void GuiController::revert()
{
	if (m_busy)
		return;
	m_config.revert();
	m_message.clear();
	syncDeviceModel();
	emit changed();
	refresh(true);
}

void GuiController::apply()
{
	if (!valid() || !dirty() || m_busy || m_config.conflict())
		return;
	const auto target = m_config.value();
	const auto revision = m_config.revision();
	const auto page = m_page;
	m_applying = true;
	dispatch(
	    [target, revision, page](GuiWorker* w)
	    {
		    return w->apply(target, revision, page);
	    },
	    [this](const GuiResult& result)
	    {
		    m_applying = false;
		    const auto& commit = *result.commit;
		    if (commit.saved)
		    {
			    m_config.revert();
			    m_message = commit.applied ? "配置已保存并生效。" : "配置已保存，尚未应用。" + commit.error;
		    }
		    else
		    {
			    m_config.markConflict(commit.conflict);
			    m_message = "保存失败：" + commit.error;
		    }
		    emit applyFinished(commit.saved, commit.applied);
	    });
}

void GuiController::resetState()
{
	if (m_busy)
		return;
	const auto page = m_page;
	dispatch(
	    [page](GuiWorker* w)
	    {
		    return w->reset(page);
	    },
	    [this](const GuiResult& result)
	    {
		    m_message = result.message;
	    });
}

void GuiController::exportDiagnostics(const QUrl& url)
{
	if (m_busy)
		return;
	if (!url.isLocalFile())
	{
		m_message = "请选择本地文件。";
		emit changed();
		return;
	}
	const auto path = url.toLocalFile();
	if (QFileInfo(path).absoluteFilePath() == QFileInfo(configPath()).absoluteFilePath())
	{
		m_message = "诊断导出不能覆盖程序配置。";
		emit changed();
		return;
	}
	dispatch(
	    [path](GuiWorker* w)
	    {
		    return w->exportDiagnostics(path);
	    },
	    [this](const GuiResult& result)
	    {
		    m_message = result.message;
	    });
}

void GuiController::setPollingActive(bool active)
{
	if (m_polling == active)
		return;
	m_polling = active;
	if (active)
	{
		m_poll.start();
		m_attributes.start();
		refresh(true);
	}
	else
	{
		m_poll.stop();
		m_attributes.stop();
	}
}

void GuiController::copyText(const QString& text) const
{
	if (auto* clipboard = QGuiApplication::clipboard())
		clipboard->setText(text);
}
} // namespace winpointer
