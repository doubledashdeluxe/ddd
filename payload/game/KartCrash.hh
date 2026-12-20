#pragma once

#include <payload/Replace.hh>
#include <portable/Types.hh>

class KartCrash {
public:
    void REPLACED(doDecBalloon)();
    REPLACE void doDecBalloon();

private:
    class KartBody *m_body;
    u8 _04[0x14 - 0x04];
};
size_assert(KartCrash, 0x14);
