#pragma once

#include <portable/Types.hh>

class RaceTime {
public:
    bool isAvailable() const;
    void get(s32 &minutes, s32 &seconds, s32 &milliseconds) const;
    void setFrame(u32 frame);

    u32 m_time;
};
