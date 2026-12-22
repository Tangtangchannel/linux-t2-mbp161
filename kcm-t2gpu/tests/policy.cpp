#include "policy.h"
#include <cassert>
int main() {
    assert(preferred("power-saver")==1);
    assert(preferred("balanced")==0);
    assert(preferred("performance")==0);
    assert(preferred("")==-1);
    assert(!allowBoot("apple_gmux.force_dis=1 module_blacklist=i915"));
    assert(!allowBoot("apple_gmux.force_dis=1 i915.disable_display=10"));
    assert(allowBoot("apple_gmux.force_dis=1 i915.disable_display=1"));
    assert(batteryWatts(12000000, -1250000)==15);
    assert(batteryWatts(12000000, 0)==0);
    assert(batteryWatts(0, 100)==-1);
}
