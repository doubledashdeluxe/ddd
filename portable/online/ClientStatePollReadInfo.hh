#pragma once

#include "portable/Array.hh"
#include "portable/Optional.hh"
#include "portable/Ring.hh"

#include <formats/Online.hh>

struct ClientStatePollReadInfo {
    struct Kart {
        u8 startIndex;
        Array<u8, KartCharacterCount> characterIDs;
        u8 kartID;
        bool swapped;
        u8 courseIndex;
    };

    struct Ready {
        u8 kartCount;
        Array<Kart, MaxRoomKartCount> karts;
        u8 kartIndex;
    };

    bool ok;
    Optional<u8> matchIndex;
    Ring<u8, MaxRoomKartCount> kartIndices;
    Optional<Ready> ready;
};
