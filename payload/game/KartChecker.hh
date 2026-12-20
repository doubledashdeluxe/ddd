#pragma once

#include "game/KartInfo.hh"
#include "game/RaceTime.hh"

#include <payload/Replace.hh>

class KartChecker {
public:
    u32 lapCount() const;
    RaceTime &lapTime(u32 lap) const;
    RaceTime &lapTotalTime(u32 lap) const;
    bool lapRenewal() const;
    bool raceEnd() const;
    s32 lap() const;
    const RaceTime &totalTime() const;
    RaceTime &totalTime();
    s32 rank() const;
    u16 balloonCount() const;
    const RaceTime &deathTime() const;
    RaceTime &deathTime();
    void REPLACED(checkKart)();
    REPLACE void checkKart();
    void REPLACED(checkLap)(bool raceEnd);
    REPLACE void checkLap(bool raceEnd);

private:
    void REPLACED(setColor)(const KartInfo &kartInfo);
    REPLACE void setColor(const KartInfo &kartInfo);
    void forceRaceEnd();

    u16 : 14;
    bool m_checkBalloons : 1;
    bool m_checkLap : 1;
    u16 m_kartIndex;
    u8 _04[0x0c - 0x04];
    u32 m_lapCount;
    u8 _10[0x14 - 0x10];
    RaceTime *m_lapTimes;
    RaceTime *m_lapTotalTimes;
    u32 m_color;
    u8 _20[0x28 - 0x20];
    bool m_lapRenewal;
    bool m_raceEnd;
    u8 _2a[0x2c - 0x2a];
    s32 m_lap;
    u8 _30[0x7c - 0x30];
    s32 m_frame;
    u8 _80[0x84 - 0x80];
    RaceTime m_totalTime;
    s32 m_rank;
    u16 : 13;
    bool m_isDead : 1;
    u16 : 2;

public:
    u16 m_balloonCooldown;

private:
    u16 m_balloonCount;
    u8 _92[0x94 - 0x92];
    RaceTime m_deathTime;
    u8 _98[0xc0 - 0x98];
};
size_assert(KartChecker, 0xc0);
