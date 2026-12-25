// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
#ifndef AUDIO_SOURCE_WATCH_HPP
#define AUDIO_SOURCE_WATCH_HPP

// Where the car's sound comes from, and whether Android Auto's own connection is still part of it. Log only: nothing
// acts on it yet. Header-only and host-tested (tests/test_source_watch.cpp).
//
// The car's ConnectionMaster reports its active connections on MOST (fblock 0x03, fkt 0xC03 Status, the message the
// radio tile already follows): 2 bytes, then one entry of 3 bytes per connection, (connection id high, low, state).
// The ids are the ConnIds of `audioconn -l`: 0x68 DAB, 0x01 FM, 0xc7 Bluetooth audio, 0xb8 the browser source, 0x58
// the nav prompt, 0x1c1 the telephone reference that is always there (captures in tests/test_most_tuner.cpp, read
// there as zone + source: the "zone" is the id's high byte). State 0x00 = playing; anything else (0x04 seen under an
// interrupting source) = built but held.
//
// Why: nbt-aad asks for its connection (0x1d0 Entertainment, or 0xb8) and is told when it is granted, but never when
// the driver picks another source in iDrive. Its route state stays "granted" and the phone plays on unheard. A table
// without our connection after a grant is that moment. One "[Source]" line per change of the table shows it in the
// log, so the next step (pause the phone when the car leaves, like any other source) can be built on car data.

#include <algorithm>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string>
#include <vector>

namespace nbt {

class SourceWatch {
public:
    enum Standing {
        UNKNOWN = -1,   // no table seen yet
        ABSENT = 0,     // our connection is not in the table: the car plays something else (or nothing)
        PLAYING = 1,    // in the table, state 0
        HELD = 2        // in the table, another state (interrupted, muted)
    };

    SourceWatch() : conn_(0), standing_(UNKNOWN) {}

    // The connection to look for (0 = none: every table reads ABSENT).
    void setConn(uint32_t conn) { conn_ = conn; }
    uint32_t conn() const { return conn_; }
    Standing standing() const { return standing_; }

    static const char* standingName(Standing s) {
        return s == PLAYING ? "playing" : (s == HELD ? "held" : (s == ABSENT ? "not there" : "unknown"));
    }

    static bool tableValid(const uint8_t* p, size_t n) { return p && n >= 2 && (n - 2) % 3 == 0; }

    // Our connection's standing in one table. *state = its state byte when it is there.
    static Standing find(const uint8_t* p, size_t n, uint32_t conn, uint8_t* state) {
        if (!tableValid(p, n)) return UNKNOWN;
        for (size_t i = 2; i + 3 <= n; i += 3) {
            if (conn && ((uint32_t)p[i] << 8 | p[i + 1]) == conn) {
                if (state) *state = p[i + 2];
                return p[i + 2] == 0x00 ? PLAYING : HELD;
            }
        }
        return ABSENT;
    }

    // One table from the car. True = it differs from the last one (the first one always does): `line` is then the
    // text to log, without tag or newline. *left = our connection was in the last table and is not in this one.
    bool apply(const uint8_t* p, size_t n, std::string& line, bool* left) {
        if (left) *left = false;
        if (!tableValid(p, n)) return false;
        if (standing_ != UNKNOWN && last_.size() == n && std::equal(last_.begin(), last_.end(), p)) return false;
        last_.assign(p, p + n);
        uint8_t state = 0;
        const Standing now = find(p, n, conn_, &state);
        const bool gone = (standing_ == PLAYING || standing_ == HELD) && now == ABSENT;
        if (left) *left = gone;
        standing_ = now;

        char buf[48];
        line = "car audio connections:";
        size_t shown = 0;
        for (size_t i = 2; i + 3 <= n; i += 3) {
            if (shown == kMaxShown) { line += " ..."; break; }
            const unsigned id = (unsigned)p[i] << 8 | p[i + 1];
            if (p[i + 2] == 0x00) snprintf(buf, sizeof(buf), " 0x%x", id);
            else snprintf(buf, sizeof(buf), " 0x%x(state %u)", id, (unsigned)p[i + 2]);
            line += buf;
            ++shown;
        }
        if (n == 2) line += " none";
        if (conn_) {
            snprintf(buf, sizeof(buf), "; Android Auto's 0x%x: ", (unsigned)conn_);
            line += buf;
            if (now == HELD) {
                snprintf(buf, sizeof(buf), "held (state %u)", (unsigned)state);
                line += buf;
            } else {
                line += standingName(now);
            }
            if (gone) line += " any more (the car moved to another source)";
        }
        return true;
    }

private:
    enum { kMaxShown = 12 };

    uint32_t conn_;
    Standing standing_;
    std::vector<uint8_t> last_;
};

} // namespace nbt

#endif // AUDIO_SOURCE_WATCH_HPP
