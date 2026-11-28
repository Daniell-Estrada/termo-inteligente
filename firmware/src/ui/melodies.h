#pragma once

#include "sound.h"

namespace ui::melodies {

namespace note {
constexpr uint16_t REST = 0;
constexpr uint16_t C5 = 523;
constexpr uint16_t D5 = 587;
constexpr uint16_t E5 = 659;
constexpr uint16_t F5 = 698;
constexpr uint16_t G5 = 784;
constexpr uint16_t A5 = 880;
constexpr uint16_t B5 = 988;
constexpr uint16_t C6 = 1047;
constexpr uint16_t E6 = 1319;
constexpr uint16_t G6 = 1568;
constexpr uint16_t C7 = 2093;
constexpr uint16_t LOW_BUZZ = 220;
constexpr uint16_t MID_BUZZ = 330;
}

using thermo::Note;

constexpr Note BOOT_NOTES[] = {{note::C5, 90}, {note::E5, 90}, {note::G5, 90}, {note::C6, 160}, {note::REST, 60},
                               {note::G5, 80}, {note::C6, 260}};
constexpr Note SELF_TEST_TICK_NOTES[] = {{note::C7, 15}};
constexpr Note SELF_TEST_FAIL_NOTES[] = {{note::E5, 150}, {note::REST, 40}, {note::C5, 300}};
constexpr Note ACCESS_GRANTED_NOTES[] = {{note::E5, 70}, {note::G5, 70}, {note::C6, 140}};
constexpr Note ACCESS_DENIED_NOTES[] = {{note::MID_BUZZ, 160}, {note::REST, 60}, {note::LOW_BUZZ, 380}};
constexpr Note REMOTE_UNLOCK_NOTES[] = {{note::C6, 60}, {note::E6, 60}, {note::G6, 60}, {note::C7, 120}};
constexpr Note LOCKED_NOTES[] = {{note::G5, 50}, {note::REST, 30}, {note::C5, 90}};
constexpr Note DOOR_OPENED_NOTES[] = {{note::A5, 40}};
constexpr Note SAFE_RANGE_NOTES[] = {{note::C5, 110}, {note::E5, 110}, {note::G5, 110}, {note::E5, 110},
                                     {note::G5, 110}, {note::C6, 320}};
constexpr Note ALARM_CLEARED_NOTES[] = {{note::G5, 90}, {note::B5, 90}, {note::D5, 60}, {note::G5, 200}};
constexpr Note CAPACITY_HIGH_NOTES[] = {{note::F5, 120}, {note::REST, 80}, {note::F5, 120}};
constexpr Note ITEM_REMOVED_NOTES[] = {{note::G5, 90}, {note::D5, 140}};
constexpr Note ITEM_ADDED_NOTES[] = {{note::D5, 90}, {note::G5, 140}};
constexpr Note SILENCED_NOTES[] = {{note::C5, 200}};

constexpr thermo::Melody BOOT = thermo::melodyOf(BOOT_NOTES);
constexpr thermo::Melody SELF_TEST_TICK = thermo::melodyOf(SELF_TEST_TICK_NOTES);
constexpr thermo::Melody SELF_TEST_FAIL = thermo::melodyOf(SELF_TEST_FAIL_NOTES);
constexpr thermo::Melody ACCESS_GRANTED = thermo::melodyOf(ACCESS_GRANTED_NOTES);
constexpr thermo::Melody ACCESS_DENIED = thermo::melodyOf(ACCESS_DENIED_NOTES);
constexpr thermo::Melody REMOTE_UNLOCK = thermo::melodyOf(REMOTE_UNLOCK_NOTES);
constexpr thermo::Melody LOCKED = thermo::melodyOf(LOCKED_NOTES);
constexpr thermo::Melody DOOR_OPENED = thermo::melodyOf(DOOR_OPENED_NOTES);
constexpr thermo::Melody SAFE_RANGE = thermo::melodyOf(SAFE_RANGE_NOTES);
constexpr thermo::Melody ALARM_CLEARED = thermo::melodyOf(ALARM_CLEARED_NOTES);
constexpr thermo::Melody CAPACITY_HIGH = thermo::melodyOf(CAPACITY_HIGH_NOTES);
constexpr thermo::Melody ITEM_REMOVED = thermo::melodyOf(ITEM_REMOVED_NOTES);
constexpr thermo::Melody ITEM_ADDED = thermo::melodyOf(ITEM_ADDED_NOTES);
constexpr thermo::Melody SILENCED = thermo::melodyOf(SILENCED_NOTES);

}
