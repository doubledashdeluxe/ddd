#pragma once

#include "game/SoundID.hh"

#include <portable/Types.hh>

namespace GameAudio {

class Main {
public:
    bool isActive();
    void framework();
    bool isWaveLoaded(s32 id);
    void startSequenceBgm(u32 soundID);
    u32 getPlayingSequenceID();
    void startSystemSe(u32 soundID);
    void setMasterVolume(s8 masterVolume);

private:
    void updateBgmVolume(u32 unknown);

public:
    void fadeOutAll(u32 duration);
    void setOutputMode(u32 outputMode);

    void setBgmVolume(f32 bgmVolume); // Added
    static Main *Instance();

private:
    Main();

    u8 _00[0x9c - 0x00];
    f32 m_bgmVolume;
    u8 _a0[0xa8 - 0xa0];

    static Main *s_instance;
};
size_assert(Main, 0xa8);

} // namespace GameAudio
