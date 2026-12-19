// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <chrono>
#include <utility>
namespace KWin
{
template<typename Path>
class GpuTrial
{
    using Clock = std::chrono::steady_clock;
    Path original{};
    Path pending{};
    Clock::time_point deadline{};
public:
    bool begin(const Path &from, const Path &to, Clock::time_point now)
    {
        if (pending != Path{} || from == Path{} || to == Path{} || from == to) {
            return false;
        }
        original = from;
        pending = to;
        deadline = now + std::chrono::seconds(15);
        return true;
    }
    bool confirm(const Path &requested, const Path &current, Clock::time_point now)
    {
        if (pending == Path{} || pending != requested || current != pending || now >= deadline) {
            return false;
        }
        *this = {};
        return true;
    }
    Path expire(const Path &current)
    {
        const Path restore = current == pending ? original : Path{};
        *this = {};
        return restore;
    }
};
}
