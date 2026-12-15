// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
#include "../rhmiapp/crash_relaunch.hpp"
#include <assert.h>
#include <stdio.h>
using namespace nbt::crashrelaunch;

int main() {
    Budget b;
    // Three crashes in a row are relaunched, the fourth inside the window is not.
    assert(b.take(100) && b.take(110) && b.take(120));
    assert(!b.take(130));
    assert(b.used() == kMax);
    // Once the first one ages out, one more is allowed.
    assert(!b.take(100 + kWindowS - 1));
    assert(b.take(100 + kWindowS));
    assert(!b.take(100 + kWindowS + 1));
    // A crash an hour apart is always relaunched.
    Budget c;
    for (long t = 0; t < 10 * 3600; t += 3600) assert(c.take(t));
    // Start pressed: fresh budget.
    b.reset();
    assert(b.used() == 0 && b.take(5000));
    printf("[PASS] crash relaunch budget\n");
    return 0;
}
