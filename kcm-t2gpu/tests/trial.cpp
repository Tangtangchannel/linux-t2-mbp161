// SPDX-License-Identifier: GPL-2.0-or-later
#include "trial.h"
#include <cassert>
int main()
{
    Trial t;
    // Never enable switching with a missing device, unknown renderer or wrong boot.
    assert(!t.canStart(0, 1, true, false));
    assert(!t.canStart(-1, 1, true, true));
    assert(!t.canStart(0, 0, true, true));
    assert(!t.canStart(1, 0, false, true));
    assert(!t.canStart(1, 2, true, true));
    assert(t.canStart(1, 0, true, true));
    t.started(1, 0, 1000);
    assert(!t.canStart(0, 1, true, true));
    assert(t.seconds(1000) == 15);
    assert(t.seconds(2001) == 14);
    assert(t.canConfirm(0, 15999));
    assert(!t.canConfirm(1, 1500));
    assert(!t.canConfirm(0, 16000));
    assert(t.seconds(17000)==0);
    assert(t.outcome(1, 16500)==Outcome::Reverted);
    assert(t.outcome(0, 17500)==Outcome::Waiting);
    assert(t.outcome(0, 19500)==Outcome::CheckFailed);
    t.clear();
    assert(!t.canConfirm(0, 1500));
    assert(t.canStart(0, 1, true, true));
}
