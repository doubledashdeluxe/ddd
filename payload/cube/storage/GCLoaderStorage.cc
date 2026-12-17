#include <cube/storage/GCLoaderStorage.hh>

#include <cube/Clock.hh>

extern "C" {
#include <dolphin/OSInterrupt.h>
}

extern "C" volatile u32 disr;
extern "C" volatile u32 dicr;

bool GCLoaderStorage::enter() {
    s64 deadline = Clock::GetMonotonicTicks() + Clock::MillisecondsToTicks(250);
    do {
        m_interruptState = OSDisableInterrupts();
        u32 control = dicr;
        u32 status = disr;
        u32 pending = status & Status::Causes & ((status & Status::Masks) << 1);
        if (!(control & Register::Start) && !(status & Status::BreakSignal) && !pending) {
            m_masks = status & Status::Masks;
            return true;
        }
        OSRestoreInterrupts(m_interruptState);
        if (!m_interruptState) {
            return false;
        }
        Clock::WaitMilliseconds(1);
    } while (Clock::GetMonotonicTicks() < deadline);

    return false;
}

void GCLoaderStorage::leave(bool completed) {
    if (completed) {
        disr = Status::Causes;
        disr = m_masks;
    }

    OSRestoreInterrupts(m_interruptState);
}
