#include "KartBody.hh"

KartCrash *KartBody::getCrash() const {
    return m_crash;
}

KartGame *KartBody::getGame() const {
    return m_game;
}

bool KartBody::isChange() const {
    return m_isChange;
}

u32 KartBody::getGameStatus() const {
    return m_gameStatus;
}

u8 KartBody::getDriver() const {
    return m_driver;
}

u8 KartBody::getIndex() const {
    return m_index;
}
