// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
#include <cstdint>

enum class Outcome { Waiting, Reverted, CheckFailed };
struct Trial {
    int original = -1;
    int target = -1;
    std::int64_t deadline = 0;

    bool pending() const { return target >= 0; }
    bool canStart(int current, int next, bool dual, bool correctBoot) const {
        return !pending() && dual && correctBoot && current >= 0 && current < 2 && next == 1 - current;
    }
    void started(int from, int to, std::int64_t now) {
        original = from;
        target = to;
        deadline = now + 15000;
    }
    int seconds(std::int64_t now) const {
        return pending() ? int(std::max<std::int64_t>(0, deadline - now + 999) / 1000) : 0;
    }
    bool canConfirm(int current, std::int64_t now) const {
        return pending() && current == target && now < deadline;
    }
    Outcome outcome(int current, std::int64_t now) const {
        if (current == original) return Outcome::Reverted;
        return now >= deadline + 3000 ? Outcome::CheckFailed : Outcome::Waiting;
    }
    void clear() { *this = Trial{}; }
};
