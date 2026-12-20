#include "KartChecker.hh"

#include "game/OnlineInfo.hh"
#include "game/SequenceInfo.hh"

u32 KartChecker::lapCount() const {
    return m_lapCount;
}

RaceTime &KartChecker::lapTime(u32 lap) const {
    return m_lapTimes[lap];
}

RaceTime &KartChecker::lapTotalTime(u32 lap) const {
    return m_lapTotalTimes[lap];
}

bool KartChecker::lapRenewal() const {
    return m_lapRenewal;
}

bool KartChecker::raceEnd() const {
    return m_raceEnd;
}

s32 KartChecker::lap() const {
    return m_lap;
}

const RaceTime &KartChecker::totalTime() const {
    return m_totalTime;
}

RaceTime &KartChecker::totalTime() {
    return m_totalTime;
}

s32 KartChecker::rank() const {
    return m_rank;
}

u16 KartChecker::balloonCount() const {
    return m_balloonCount;
}

const RaceTime &KartChecker::deathTime() const {
    return m_deathTime;
}

RaceTime &KartChecker::deathTime() {
    return m_deathTime;
}

void KartChecker::setColor(const KartInfo &kartInfo) {
    if (!SequenceInfo::Instance().m_isOnline) {
        REPLACED(setColor)(kartInfo);
        return;
    }

    m_color = OnlineInfo::Instance().colorIndex(m_kartIndex);
}

void KartChecker::checkKart() {
    const SequenceInfo &sequenceInfo = SequenceInfo::Instance();
    if (sequenceInfo.m_isOnline && m_checkBalloons && !m_deathTime.isAvailable() && m_isDead) {
        m_deathTime.setFrame(m_frame);
    }

    REPLACED(checkKart)();
}

void KartChecker::checkLap(bool raceEnd) {
    REPLACED(checkLap)(raceEnd);

    if (!SequenceInfo::Instance().m_isOnline) {
        return;
    }

    if (m_checkLap && raceEnd && !m_raceEnd) {
        forceRaceEnd();
    }
}
