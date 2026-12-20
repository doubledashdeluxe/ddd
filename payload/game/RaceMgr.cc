#include "RaceMgr.hh"

#include "game/ItemObjMgr.hh"
#include "game/J2DManager.hh"
#include "game/MotorManager.hh"
#include "game/OnlineInfo.hh"
#include "game/RaceClient.hh"
#include "game/SequenceInfo.hh"

void RaceMgr::setup() {
    if (SequenceInfo::Instance().isOnlineTA()) {
        m_hasAreaLight = true;
    }
    m_raceDrawer->setup();
}

RaceDirector *RaceMgr::raceDirector() const {
    return m_raceDirector;
}

RaceDrawer *RaceMgr::raceDrawer() const {
    return m_raceDrawer;
}

u8 RaceMgr::loopFrame() const {
    return m_loopFrame;
}

u32 RaceMgr::frame() const {
    return m_frame;
}

bool RaceMgr::isReplay() const {
    return m_isReplay;
}

bool RaceMgr::isItemBoxValid() const {
    if (SequenceInfo::Instance().m_isOnline) {
        return m_raceInfo->m_itemSlotType != 1;
    }

    return REPLACED(isItemBoxValid)();
}

RaceMgr::Console &RaceMgr::console(u32 index) const {
    return m_consoles[index];
}

KartChecker *RaceMgr::kartChecker(u32 index) const {
    return m_kartCheckers[index];
}

KartLoader *RaceMgr::kartLoader(u32 index) const {
    return m_kartLoaders[index];
}

void RaceMgr::calcRace(s32 adjustment) {
    m_raceDirector->calc(adjustment);
    if (adjustment <= 0) {
        MotorManager::Instance()->exec();
        J2DManager::Instance()->calc();
        ItemObjMgr::Instance()->clearKartItemUseTriggerList();
        if (m_award2D) {
            m_award2D->calc();
        }
        if (m_staffRoll2D) {
            m_staffRoll2D->calc();
        }
    }
    if (adjustment >= 0) {
        framework();
        m_frame++;
    }
    checkRank();
    if (adjustment <= 0) {
        m_loopFrame++;
    }
}

bool RaceMgr::robRivalOfBalloon(u32 dst, u32 src) {
    RaceClient *raceClient = RaceClient::Instance();
    if (!raceClient) {
        return REPLACED(robRivalOfBalloon)(dst, src);
    }

    if (OnlineInfo::Instance().m_karts[src].local && m_kartCheckers[src]->m_balloonCooldown == 0) {
        raceClient->pushBattleState(src, dst);
        m_kartCheckers[src]->m_balloonCooldown = 180;
    }
    return false;
}

RaceMgr *RaceMgr::Instance() {
    return s_instance;
}
