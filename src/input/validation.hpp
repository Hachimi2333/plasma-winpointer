#pragma once
#include "core/pointer_engine.hpp"
#include "report.hpp"
#include <optional>
#include <span>

namespace winpointer
{
std::optional<Motion> rawMotion(double x, double y);
bool batchMatches(std::span<const PwReport> reports,
    double dx,
    double dy,
    double rawX,
    double rawY,
    std::uint64_t time,
    const char* source);
} // namespace winpointer
