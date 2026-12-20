#include "RaceTime.hh"

#include <formats/Online.hh>
#include <portable/Algorithm.hh>

bool RaceTime::isAvailable() const {
    return m_time != MaxTime;
}

void RaceTime::setFrame(u32 frame) {
    m_time = Min(frame * 1000 / 60, MaxTime);
}
