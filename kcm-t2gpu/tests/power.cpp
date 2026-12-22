#include "power.h"
#include <initializer_list>
#include <cassert>
int main() {
    PowerState p{true, true, true, true, true, true, true, true};
    assert(p.canOff() && !p.canOn());
    for (auto f : {&PowerState::hybrid, &PowerState::intelPanel, &PowerState::intelDesktop,
                   &PowerState::awake, &PowerState::audioIdle, &PowerState::outputsIdle,
                   &PowerState::manual, &PowerState::ready}) {
        auto bad=p;
        bad.*f=false;
        assert(!bad.canOff());
    }
    p.awake=false;
    assert(p.canOn());
    p.hybrid=false;
    assert(!p.canOn());
}
