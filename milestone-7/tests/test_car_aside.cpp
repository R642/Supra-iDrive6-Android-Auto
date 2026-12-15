// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
// Host test for rhmiapp/car_aside.hpp: car step-aside vs the driving-mode display, and the way back to state 13.
#include "../rhmiapp/car_aside.hpp"
#include <assert.h>
#include <stdio.h>

using nbt::CarAsideReturn;

int main() {
    // 1. Step-aside rule: driver input, reverse / park assist and a recent driving-mode / DSC change all prevent it.
    {
        assert(nbt::carAsideAllowed(false, false, false));
        assert(!nbt::carAsideAllowed(true, false, false));
        assert(!nbt::carAsideAllowed(false, true, false));
        assert(!nbt::carAsideAllowed(false, false, true));   // the driving-mode display outlasting the 5 s input window
        printf("step-aside rule OK\n");
    }
    // 2. Way back: state 13 refocused after the step-aside, held 2 s, Android Auto down and connected.
    {
        CarAsideReturn r;
        assert(!r.due(10000, true, 5000, true, false));     // never stepped aside
        r.stepAside(6000);
        assert(r.active());
        assert(!r.due(9000, true, 5000, true, false));      // focus from before the step-aside: not a return
        assert(!r.due(9000, true, 8000, true, false));      // 1 s on state 13: not yet
        assert(r.due(10000, true, 8000, true, false));      // 2 s: come back
        assert(!r.due(10000, false, 8000, true, false));    // not visible + focused
        assert(!r.due(10000, true, 8000, false, false));    // Android Auto already up / not connected
        assert(!r.due(10000, true, 8000, true, true));      // reverse / park assist / camera / call
        r.clear();
        assert(!r.active() && !r.due(10000, true, 8000, true, false));
        printf("way back OK\n");
    }
    // 3. Clock wrap: monotonic ms past 2^32.
    {
        CarAsideReturn r;
        r.stepAside(0xFFFFF000u);
        assert(!r.due(0xFFFFFF00u, true, 0xFFFFF800u, true, false));   // focus 1.8 s ago
        assert(r.due(0x00000100u, true, 0xFFFFF800u, true, false));    // 2.3 s, across the wrap
        printf("clock wrap OK\n");
    }
    printf("[PASS] test_car_aside\n");
    return 0;
}
