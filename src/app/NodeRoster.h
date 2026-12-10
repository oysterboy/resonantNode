#pragma once

#include <stddef.h>
#include <stdint.h>

/*
NodeRoster

The bench / trial boards by their eFuse MAC (ESP.getEfuseMac(), the value the
Node prints as `RB node_id=0x...`), with a name for the logs and the base
bin each one's hop train starts on (the third column; the Node takes it
modulo the bases a train fits under, 0..3 on the 8-bin band). Four bases serve
five boards: E5 takes 1, shared
with E2, the Analyzer, so the bench Nodes E4 and E5 stay apart.
A board not in the table falls back to the MAC and prints name=unknown.
A stored output.hop_rotation wins over this table (PAR-010). A swapped ESP32
gets a new MAC: add its line here (and note it in the bench session).
*/
namespace roster {

struct Entry {
    uint64_t efuseMac;
    const char* name;
    uint8_t hopRotation;
};

constexpr Entry kNodes[] = {
    {0xE84C4BC3DC24ULL, "E2", 1},  // 24:dc:c3:4b:4c:e8
    {0x38B749C3DC24ULL, "E3", 2},  // 24:dc:c3:49:b7:38
    {0xECEF4AC3DC24ULL, "E4", 3},  // 24:dc:c3:4a:ef:ec
    {0x38FE4AC3DC24ULL, "E5", 1},  // 24:dc:c3:4a:fe:38
    {0x0CBDC0182EC8ULL, "R1", 2},  // c8:2e:18:c0:bd:0c (PCB RC2, lochraster_v1 image; base 2 shared with E3)
    {0x3889070D5020ULL, "R2", 3},  // 20:50:0d:07:89:38 (PCB RC2, lochraster_v2 image; base 3 shared with E4)
    {0xF0332B1AD6B8ULL, "R3", 0},  // b8:d6:1a:2b:33:f0 (PCB RC2, lochraster_v2 image)
    {0x1453141AD6B8ULL, "R4", 1},  // b8:d6:1a:14:53:14 (PCB RC2, lochraster_v2 image; base 1 shared with E2 and E5)
    {0xFC3D9C1C5210ULL, "R5", 2},  // 10:52:1c:9c:3d:fc (PCB RC2, lochraster_v2 image; base 2 shared with E3 and R1)
    {0xD87E2B1AD6B8ULL, "R6", 3},  // b8:d6:1a:2b:7e:d8 (PCB RC2, lochraster_v2 image; base 3 shared with E4 and R2)
    {0x747D4BC3DC24ULL, "R7", 0},  // 24:dc:c3:4b:7d:74 (PCB RC2, lochraster_v2 image; base 0 shared with R3)
    {0x58EF4AC3DC24ULL, "R8", 1},  // 24:dc:c3:4a:ef:58 (PCB RC2, lochraster_v2 image; base 1 shared with E2, E5 and R4)
    {0xFCF84AC3DC24ULL, "R9", 2},  // 24:dc:c3:4a:f8:fc (PCB RC2, lochraster_v2 image; base 2 shared with E3, R1 and R5)
    {0x904C4BC3DC24ULL, "R10",
     3},  // 24:dc:c3:4b:4c:90 (PCB RC2, lochraster_v2 image; base 3 shared with E4, R2 and R6)
    {0x5882070D5020ULL, "R11", 0},  // 20:50:0d:07:82:58 (PCB RC2, lochraster_v2 image; base 0 shared with R3 and R7)
    {0x50B04AC3DC24ULL, "R12",
     1},  // 24:dc:c3:4a:b0:50 (PCB RC2, lochraster_v2 image; E1 in older logs; base 1 shared with E2, E5, R4, R8)
    {0x809071F4E9D4ULL, "E0", 0},  // d4:e9:f4:71:90:80 (CH340 board, the radio gateway: no mic, no amp)
};

inline const Entry* find(uint64_t efuseMac) {
    for (size_t i = 0; i < sizeof(kNodes) / sizeof(kNodes[0]); ++i) {
        if (kNodes[i].efuseMac == efuseMac) {
            return &kNodes[i];
        }
    }
    return nullptr;
}

}  // namespace roster
