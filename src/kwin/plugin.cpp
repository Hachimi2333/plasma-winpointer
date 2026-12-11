#include "platform/build_metadata.hpp"
#include "platform/runtime_identity.hpp"
#include "plugin_control.hpp"
#include <QDebug>
#include <kwin/plugin.h>

namespace
{
class PlasmaWinPointerPlugin final : public KWin::Plugin
{
public:
	PlasmaWinPointerPlugin() : control(runtime)
	{
	}

private:
	winpointer::PointerRuntime runtime;
	winpointer::PluginControl control;
};
} // namespace

class PlasmaWinPointerFactory final : public KWin::PluginFactory
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID PluginFactory_iid FILE "kwin_plugin.json")
	Q_INTERFACES(KWin::PluginFactory)
public:
	std::unique_ptr<KWin::Plugin> create() const override
	{
		QString error;
		auto expected = winpointer::buildInfo();
#ifdef PW_TEST_RUNTIME_MISMATCH
		expected["kwin_build_id"] = "0000000000000000000000000000000000000000";
#endif
		if (!winpointer::runtimeCompatible(expected, &error))
		{
			qWarning().noquote() << "Plasma WinPointer:" << error;
			return {};
		}
		return std::make_unique<PlasmaWinPointerPlugin>();
	}
};

#include "plugin.moc"
