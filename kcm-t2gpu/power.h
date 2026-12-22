// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
struct PowerState {
    bool hybrid, intelPanel, intelDesktop, awake, audioIdle, outputsIdle, manual, ready;
    bool canOff() const {
        return hybrid && intelPanel && intelDesktop && awake && audioIdle && outputsIdle && manual && ready;
    }
    bool canOn() const {
        return hybrid && intelPanel && !awake && ready;
    }
};
