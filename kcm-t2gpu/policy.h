// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cmath>
#include <sstream>
#include <string_view>

inline int preferred(std::string_view profile)
{
    if (profile == "power-saver") return 1;
    if (profile == "performance" || profile == "balanced") return 0;
    return -1;
}

inline bool allowBoot(const std::string &args)
{
    std::istringstream cmd(args);
    bool amd = false, intel = false;
    for (std::string word; cmd >> word;) {
        if (word == "apple_gmux.force_dis=1") amd = true;
        if (word == "i915.disable_display=1") intel = true;
    }
    return amd && intel;
}

inline double batteryWatts(double microvolts, double microamps)
{
    if (microvolts <= 0) return -1;
    return microvolts * std::abs(microamps) / 1e12;
}
