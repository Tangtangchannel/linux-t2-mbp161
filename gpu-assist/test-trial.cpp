#include "gputrial.h"
#include <cassert>
#include <chrono>
#include <string>
using namespace std::chrono_literals;
int main()
{
    KWin::GpuTrial<std::string> t;
    auto now = std::chrono::steady_clock::now();
    assert(!t.begin("amd", "amd", now));
    assert(t.begin("amd", "intel", now));
    assert(!t.begin("intel", "amd", now));
    assert(!t.confirm("intel", "amd", now));
    assert(!t.confirm("amd", "intel", now));
    assert(!t.confirm("intel", "intel", now + 16s));
    assert(t.expire("intel") == "amd");
    assert(t.expire("intel").empty());
    assert(t.begin("amd", "intel", now));
    assert(t.confirm("intel", "intel", now + 5s));
    assert(t.expire("intel").empty());
    assert(t.begin("intel", "amd", now));
    assert(t.expire("unplugged").empty());
    assert(t.begin("intel", "amd", now));
    assert(t.expire("amd") == "intel");
}
