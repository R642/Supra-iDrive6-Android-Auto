// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
// Host test: Android Auto's audio connection in the car's connection table (audio/source_watch.hpp).
#include "audio/source_watch.hpp"
#include <stdio.h>
#include <string.h>
#include <string>

using namespace nbt;

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++fails; } } while (0)
#define ARR(a) a, sizeof(a)

// Tables as the car sends them (the captures of tests/test_most_tuner.cpp, plus 0x1d0 in the same layout).
static const uint8_t kEnt[]       = {0x00, 0x00, 0x01, 0xd0, 0x00, 0x01, 0xc1, 0x00};                    // our music
static const uint8_t kEntPrompt[] = {0x00, 0x00, 0x00, 0x58, 0x00, 0x01, 0xd0, 0x04, 0x01, 0xc1, 0x00};  // under a prompt
static const uint8_t kDab[]       = {0x00, 0x00, 0x00, 0x68, 0x00, 0x01, 0xc1, 0x00};                    // DAB picked
static const uint8_t kBrowser[]   = {0x00, 0x00, 0x00, 0x68, 0x04, 0x00, 0xb8, 0x00, 0x01, 0xc1, 0x00};  // 0xb8 over DAB
static const uint8_t kEmpty[]     = {0x00, 0x00};
static const uint8_t kTrunc[]     = {0x00, 0x00, 0x01, 0xd0};

int main() {
    // 1. find: the id is two bytes, so 0x1d0 is not 0xd0 and 0x1c1 is not 0xc1.
    {
        uint8_t st = 0xff;
        CHECK(SourceWatch::find(ARR(kEnt), 0x1d0, &st) == SourceWatch::PLAYING && st == 0x00);
        CHECK(SourceWatch::find(ARR(kEnt), 0xd0, NULL) == SourceWatch::ABSENT);
        CHECK(SourceWatch::find(ARR(kEnt), 0xc1, NULL) == SourceWatch::ABSENT);
        CHECK(SourceWatch::find(ARR(kEnt), 0x1c1, NULL) == SourceWatch::PLAYING);
        CHECK(SourceWatch::find(ARR(kEntPrompt), 0x1d0, &st) == SourceWatch::HELD && st == 0x04);
        CHECK(SourceWatch::find(ARR(kDab), 0x1d0, NULL) == SourceWatch::ABSENT);
        CHECK(SourceWatch::find(ARR(kBrowser), 0xb8, NULL) == SourceWatch::PLAYING);
        CHECK(SourceWatch::find(ARR(kBrowser), 0x68, &st) == SourceWatch::HELD && st == 0x04);
        CHECK(SourceWatch::find(ARR(kEmpty), 0x1d0, NULL) == SourceWatch::ABSENT);
        CHECK(SourceWatch::find(ARR(kDab), 0, NULL) == SourceWatch::ABSENT);        // no connection to look for
        CHECK(SourceWatch::find(ARR(kTrunc), 0x1d0, NULL) == SourceWatch::UNKNOWN);
        CHECK(SourceWatch::find(NULL, 0, 0x1d0, NULL) == SourceWatch::UNKNOWN);
        CHECK(SourceWatch::find(kTrunc, 1, 0x1d0, NULL) == SourceWatch::UNKNOWN);
    }

    // 2. The driver picks DAB while Android Auto's music plays, then picks Android Auto again.
    {
        SourceWatch w;
        w.setConn(0x1d0);
        CHECK(w.standing() == SourceWatch::UNKNOWN);
        std::string line;
        bool left = true;
        CHECK(w.apply(ARR(kEnt), line, &left));                       // the first table is always logged
        CHECK(!left && w.standing() == SourceWatch::PLAYING);
        CHECK(line == "car audio connections: 0x1d0 0x1c1; Android Auto's 0x1d0: playing");
        CHECK(!w.apply(ARR(kEnt), line, &left) && !left);             // a repeat: nothing to log
        CHECK(w.apply(ARR(kEntPrompt), line, &left) && !left);        // a prompt holds it: still ours
        CHECK(w.standing() == SourceWatch::HELD);
        CHECK(line == "car audio connections: 0x58 0x1d0(state 4) 0x1c1; Android Auto's 0x1d0: held (state 4)");
        CHECK(w.apply(ARR(kEnt), line, &left) && !left);
        CHECK(w.apply(ARR(kDab), line, &left));
        CHECK(left && w.standing() == SourceWatch::ABSENT);           // the moment the car left us
        CHECK(line == "car audio connections: 0x68 0x1c1; Android Auto's 0x1d0: not there any more (the car moved to "
                      "another source)");
        CHECK(!w.apply(ARR(kDab), line, &left) && !left);
        CHECK(w.apply(ARR(kEmpty), line, &left) && !left);            // gone before: not "left" again
        CHECK(line == "car audio connections: none; Android Auto's 0x1d0: not there");
        CHECK(w.apply(ARR(kEnt), line, &left) && !left && w.standing() == SourceWatch::PLAYING);
    }

    // 3. A broken table changes nothing; a first table without our connection is not "left".
    {
        SourceWatch w;
        w.setConn(0xb8);
        std::string line = "kept";
        bool left = true;
        CHECK(!w.apply(ARR(kTrunc), line, &left) && !left && line == "kept");
        CHECK(w.standing() == SourceWatch::UNKNOWN);
        CHECK(w.apply(ARR(kDab), line, &left) && !left && w.standing() == SourceWatch::ABSENT);
        CHECK(w.apply(ARR(kBrowser), line, NULL) && w.standing() == SourceWatch::PLAYING);
        CHECK(line == "car audio connections: 0x68(state 4) 0xb8 0x1c1; Android Auto's 0xb8: playing");
    }

    // 4. No connection set: the table is still logged, with nothing said about ours. Long tables are cut.
    {
        SourceWatch w;
        std::string line;
        CHECK(w.apply(ARR(kDab), line, NULL));
        CHECK(line == "car audio connections: 0x68 0x1c1");
        uint8_t big[2 + 3 * 20];
        memset(big, 0, sizeof(big));
        for (int i = 0; i < 20; ++i) big[2 + 3 * i + 1] = (uint8_t)(i + 1);
        CHECK(w.apply(ARR(big), line, NULL));
        CHECK(line.size() < 200 && line.find(" 0xc ...") != std::string::npos && line.find("0xd") == std::string::npos);
    }

    CHECK(strcmp(SourceWatch::standingName(SourceWatch::UNKNOWN), "unknown") == 0);

    if (fails) { printf("test_source_watch: %d failure(s)\n", fails); return 1; }
    printf("test_source_watch OK\n");
    return 0;
}
