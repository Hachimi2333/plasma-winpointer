#include "startup.hpp"
#include "startup_facts.hpp"

namespace winpointer
{
QJsonObject startupStatus()
{
	return evaluateStartup(collectStartupFacts()).toJson();
}
} // namespace winpointer
