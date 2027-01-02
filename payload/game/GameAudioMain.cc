#include "GameAudioMain.hh"

namespace GameAudio {

Main *GameAudio::Main::Instance() {
    return s_instance;
}

// This method only exists in the debug version, it's added back here.
// The debug version also sets the sound type if volume is 0; that's omitted here.
void GameAudio::Main::setBgmVolume(f32 newBgmVolume) {
    if (newBgmVolume != m_bgmVolume) {
        m_bgmVolume = newBgmVolume;
        updateBgmVolume(0);
    }
}

} // namespace GameAudio
