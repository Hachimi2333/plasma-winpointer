#pragma once
#include "input/report.hpp"
#include <QString>

namespace winpointer::capture
{
bool install(const QString& library, QString* error);
bool uninstall(QString* error);
void arm(bool enabled);
std::size_t drain(PwReport* destination, std::size_t capacity, bool* overflow);
#ifdef PW_TESTING
void appendForTest(const PwReport& report);
#endif
} // namespace winpointer::capture
