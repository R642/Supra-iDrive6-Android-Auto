// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
//
// Relaunch after a crash: pure rate limit (host-tested in tests/test_crash_relaunch.cpp).
//
// When nbt-aad dies without a clean exit (it leaves /dev/shmem/nbt-aad-state behind), the iDrive app restores the
// screen and, with this budget, starts it again, so Android Auto comes back on its own mid-drive. A daemon that keeps
// crashing is started at most kMax times within kWindowS; after that it stays down until Start is pressed.
// NBT_CRASH_RELAUNCH=0 in nbt-aad.env turns it off.
#ifndef NBT_AAD_CRASH_RELAUNCH_HPP
#define NBT_AAD_CRASH_RELAUNCH_HPP

namespace nbt {
namespace crashrelaunch {

const int kMax = 3;
const long kWindowS = 10 * 60;

class Budget {
public:
    Budget() : n_(0) {}
    // now: monotonic seconds. true = a relaunch is allowed now, and it is counted.
    bool take(long now) {
        int k = 0;
        for (int i = 0; i < n_; ++i)
            if (now - t_[i] < kWindowS) t_[k++] = t_[i];
        n_ = k;
        if (n_ >= kMax) return false;
        t_[n_++] = now;
        return true;
    }
    void reset() { n_ = 0; }   // the driver pressed Start: a fresh budget
    int used() const { return n_; }

private:
    long t_[kMax];
    int n_;
};

} // namespace crashrelaunch
} // namespace nbt

#endif
