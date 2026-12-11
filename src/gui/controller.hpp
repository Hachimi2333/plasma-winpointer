#pragma once
#include "device_model.hpp"
#include "draft.hpp"
#include "state.hpp"
#include <QFileSystemWatcher>
#include <QObject>
#include <QThread>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>
#include <functional>

namespace winpointer
{
class GuiWorker;

class GuiController : public QObject
{
	Q_OBJECT
	Q_PROPERTY(int pageIndex READ pageIndex WRITE setPageIndex NOTIFY changed)
	Q_PROPERTY(bool draftEnabled READ draftEnabled NOTIFY changed)
	Q_PROPERTY(int draftPointerSpeed READ draftPointerSpeed NOTIFY changed)
	Q_PROPERTY(bool draftEpp READ draftEpp NOTIFY changed)
	Q_PROPERTY(bool draftTrace READ draftTrace NOTIFY changed)
	Q_PROPERTY(bool dirty READ dirty NOTIFY changed)
	Q_PROPERTY(bool busy READ busy NOTIFY changed)
	Q_PROPERTY(bool applying READ applying NOTIFY changed)
	Q_PROPERTY(bool valid READ valid NOTIFY changed)
	Q_PROPERTY(bool conflict READ conflict NOTIFY changed)
	Q_PROPERTY(bool canEdit READ canEdit NOTIFY changed)
	Q_PROPERTY(bool canApply READ canApply NOTIFY changed)
	Q_PROPERTY(bool canRevert READ canRevert NOTIFY changed)
	Q_PROPERTY(bool canReset READ canReset NOTIFY changed)
	Q_PROPERTY(bool healthy READ healthy NOTIFY changed)
	Q_PROPERTY(bool loaded READ loaded NOTIFY changed)
	Q_PROPERTY(QString configError READ configError NOTIFY changed)
	Q_PROPERTY(QString configFile READ configFile CONSTANT)
	Q_PROPERTY(QString bannerMessage READ bannerMessage NOTIFY changed)
	Q_PROPERTY(QString runtimeSummary READ runtimeSummary NOTIFY changed)
	Q_PROPERTY(QString draftStateText READ draftStateText NOTIFY changed)
	Q_PROPERTY(QString devicesError READ devicesError NOTIFY changed)
	Q_PROPERTY(QString diagnosticsError READ diagnosticsError NOTIFY changed)
	Q_PROPERTY(QVariantMap statusFacts READ statusFacts NOTIFY changed)
	Q_PROPERTY(QVariantMap diagnosticFacts READ diagnosticFacts NOTIFY changed)
	Q_PROPERTY(QObject* deviceModel READ deviceModel CONSTANT)
	Q_PROPERTY(int deviceCount READ deviceCount NOTIFY changed)

public:
	explicit GuiController(QObject* parent = nullptr);
	~GuiController() override;

	const Config& draft() const
	{
		return m_config.value();
	}
	const QJsonObject& status() const
	{
		return m_status;
	}
	const QJsonObject& diagnostics() const
	{
		return m_diagnostics;
	}
	QList<DeviceInfo> devices() const;
	QString devicesError() const
	{
		return m_devicesError;
	}
	QString diagnosticsError() const
	{
		return m_diagnostics["error"].toString();
	}
	bool dirty() const
	{
		return m_config.dirty();
	}
	bool busy() const
	{
		return m_busy;
	}
	bool applying() const
	{
		return m_applying;
	}
	bool valid() const
	{
		return m_config.valid();
	}
	bool conflict() const
	{
		return m_config.conflict();
	}
	bool canEdit() const
	{
		return valid() && !m_applying;
	}
	bool canApply() const
	{
		return valid() && !m_busy && dirty() && !conflict();
	}
	bool canRevert() const
	{
		return !m_busy && (dirty() || conflict());
	}
	bool canReset() const
	{
		return !m_busy && loaded();
	}
	bool healthy() const
	{
		return m_status["healthy"].toBool();
	}
	bool loaded() const
	{
		return m_status["loaded"].toBool();
	}
	bool draftEnabled() const
	{
		return m_config.value().enabled;
	}
	int draftPointerSpeed() const
	{
		return m_config.value().settings.pointerSpeed;
	}
	bool draftEpp() const
	{
		return m_config.value().settings.enhancePointerPrecision;
	}
	bool draftTrace() const
	{
		return m_config.value().trace;
	}
	QString message() const
	{
		return m_message;
	}
	QString configError() const
	{
		return m_config.error();
	}
	QString configFile() const;
	QString bannerMessage() const;
	QString runtimeSummary() const;
	QString draftStateText() const;
	QVariantMap statusFacts() const;
	QVariantMap diagnosticFacts() const;
	QObject* deviceModel()
	{
		return &m_deviceModel;
	}
	int deviceCount() const
	{
		return m_deviceModel.rowCount();
	}
	Page page() const
	{
		return m_page;
	}
	int pageIndex() const
	{
		return static_cast<int>(m_page);
	}

	void setPage(Page page);
	Q_INVOKABLE void setPageIndex(int index);
	Q_INVOKABLE void setEnabled(bool enabled);
	Q_INVOKABLE void setPointerSpeed(int speed);
	Q_INVOKABLE void setEpp(bool enhanced);
	Q_INVOKABLE void setTrace(bool trace);
	Q_INVOKABLE void setExcluded(const QString& id, bool excluded);
	Q_INVOKABLE void refresh(bool full = true);
	Q_INVOKABLE void revert();
	Q_INVOKABLE void apply();
	Q_INVOKABLE void resetState();
	Q_INVOKABLE void exportDiagnostics(const QUrl& url);
	Q_INVOKABLE void setPollingActive(bool active);
	Q_INVOKABLE void copyText(const QString& text) const;

signals:
	void changed();
	void applyFinished(bool saved, bool applied);

private:
	void syncDeviceModel();
	void edit(const std::function<void(Config&)>& change);
	void dispatch(const std::function<GuiResult(GuiWorker*)>& operation,
	    const std::function<void(const GuiResult&)>& complete = {});
	void accept(const GuiSnapshot& snapshot);

	QThread m_thread;
	GuiWorker* m_worker;
	QTimer m_poll, m_attributes;
	QFileSystemWatcher m_files;
	ConfigDraft m_config;
	QJsonObject m_status, m_diagnostics;
	QList<DeviceInfo> m_devices;
	DeviceModel m_deviceModel;
	QString m_devicesError;
	QString m_message;
	Page m_page = Page::Settings;
	bool m_busy = false, m_applying = false;
	bool m_pending = false, m_fullPending = false, m_polling = true;
};
} // namespace winpointer
