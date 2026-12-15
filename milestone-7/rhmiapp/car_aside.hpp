// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
#ifndef NBT_RHMIAPP_CAR_ASIDE_HPP
#define NBT_RHMIAPP_CAR_ASIDE_HPP

// "iDrive screens opened by the car" (NBT_AA_CAR_ASIDE, used while "Show iDrive warnings" is off): when Android Auto
// steps aside for a car screen, and when it comes back. Pure logic, no I/O: times are monotonic ms from the caller,
// unit test tests/test_car_aside.cpp.
//
// Driving-mode / DSC display: the daemon steps aside for it for NBT_DRIVEMODE_SHOW_MS (3.5 s) and comes back by
// itself, but iDrive's display stays up 2.6-8 s (car logs). With Android Auto back on screen and the display still
// holding iDrive's focus, the 5 s driver-input window from the mode change ran out before the two-poll confirmation,
// so the display was taken for a car screen: "hide car", and Android Auto stayed down until the entry was chosen. When
// the display closed, iDrive was left on the blank Android Auto page. The "Show iDrive warnings" path already skipped
// this case for 15 s after a change; the car path now does too.
//
// Way back: if state 13 is visible and has held iDrive's focus for 2 s after a car step-aside, the car screen is
// gone and iDrive is showing our blank page: bring Android Auto back, as onAaVisible() does when state 13 turns visible
// again. Without this, a screen that only took the focus (state 13 stayed visible) left the blank page up for good.

#include <stdint.h>

namespace nbt {

// May the screen holding iDrive now be stepped aside for as the car's own? input: driver input in this episode.
// blocked: reverse / park assist. driveModeRecent: a driving-mode or DSC/DTC change in the last 15 s.
inline bool carAsideAllowed(bool input, bool blocked, bool driveModeRecent) {
    return !input && !blocked && !driveModeRecent;
}

class CarAsideReturn {
public:
    CarAsideReturn() : set_(false), asideMs_(0) {}

    void stepAside(uint32_t now) { set_ = true; asideMs_ = now; }
    void clear() { set_ = false; }
    bool active() const { return set_; }

    // onState: state 13 visible and focused. focusSince: when it last got the focus. aaDown: Android Auto is not on
    // screen and the phone is connected. blocked: reverse / park assist / camera / a call.
    bool due(uint32_t now, bool onState, uint32_t focusSince, bool aaDown, bool blocked) const {
        if (!set_ || !onState || !aaDown || blocked) return false;
        if ((int32_t)(focusSince - asideMs_) <= 0) return false;   // the focus is from before the step-aside
        return (uint32_t)(now - focusSince) >= kBackMs;
    }

    static const uint32_t kBackMs = 2000;

private:
    bool set_;
    uint32_t asideMs_;
};

} // namespace nbt

#endif // NBT_RHMIAPP_CAR_ASIDE_HPP
