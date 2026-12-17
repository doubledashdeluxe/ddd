#include "GCLoaderStorage.hh"

#include "cube/Clock.hh"
#include "cube/DCache.hh"
#include "cube/Memory.hh"

#include <portable/Algorithm.hh>
#include <portable/Bytes.hh>
#include <portable/Log.hh>

extern "C" {
#include <string.h>
}

extern "C" volatile u32 disr;
extern "C" volatile u32 dicmdbuf0;
extern "C" volatile u32 dicmdbuf1;
extern "C" volatile u32 dicmdbuf2;
extern "C" volatile u32 dimar;
extern "C" volatile u32 dilength;
extern "C" volatile u32 dicr;
extern "C" volatile u32 diimmbuf;

GCLoaderStorage::GCLoaderStorage(Mutex *mutex, void *buffer)
    : FATStorage(mutex)
    , m_buffer(buffer)
    , m_isWriteCapable(false)
    , m_isFaulted(false)
    , m_interruptState(0)
    , m_masks(0) {}

GCLoaderStorage::~GCLoaderStorage() {
    if (isContained()) {
        remove();
    }
}

bool GCLoaderStorage::mount() {
    if (isContained()) {
        return true;
    }

    if (m_isFaulted || !m_buffer) {
        return false;
    }

    if (!Memory::IsMEM1(m_buffer) || !Memory::IsAligned(m_buffer, BufferAlignment)) {
        DEBUG("Invalid GC Loader storage buffer");
        return false;
    }

    if (!transfer(Command::Inquiry, 0x0, 0x0, 0x20)) {
        return false;
    }

    const u8 *inquiry = static_cast<const u8 *>(m_buffer);
    if (Bytes::ReadBE<u32>(inquiry, Inquiry::SignatureOffset) != Inquiry::Signature) {
        return false;
    }

    m_isWriteCapable = inquiry[Inquiry::CapabilityOffset] == Inquiry::WriteCapability;

    return add();
}

bool GCLoaderStorage::hasTimedOut() const {
    return m_isFaulted;
}

void GCLoaderStorage::poll() {}

u32 GCLoaderStorage::priority() {
    return 2;
}

const char *GCLoaderStorage::prefix() {
    return "gcloader:";
}

u32 GCLoaderStorage::sectorSize() {
    return SectorSize;
}

bool GCLoaderStorage::read(u32 firstSector, u32 sectorCount, void *buffer) {
    if (m_isFaulted) {
        return false;
    }

    u8 *dst = static_cast<u8 *>(buffer);
    while (sectorCount > 0) {
        u32 count = Min<u32>(sectorCount, SectorsPerBuffer);
        u32 size = count * SectorSize;

        if (!transfer(Command::Read, firstSector, size, size)) {
            return false;
        }

        memcpy(dst, m_buffer, size);

        dst += size;
        firstSector += count;
        sectorCount -= count;
    }

    return true;
}

bool GCLoaderStorage::write(u32 firstSector, u32 sectorCount, const void *buffer) {
    if (!m_isWriteCapable || m_isFaulted) {
        return false;
    }

    const u8 *src = static_cast<const u8 *>(buffer);
    while (sectorCount > 0) {
        memcpy(m_buffer, src, SectorSize);

        if (!enter()) {
            return false;
        }
        bool ok = runCommand(Command::WriteBuffer, 0x0, 0x0, SectorSize, true) &&
                runCommand(Command::Write, firstSector, 0x0, 0x0) && diimmbuf == 0;
        leave(!m_isFaulted);
        if (!ok) {
            return false;
        }

        src += SectorSize;
        firstSector++;
        sectorCount--;
    }

    return true;
}

bool GCLoaderStorage::erase(u32, u32) {
    return true;
}

bool GCLoaderStorage::sync() {
    return true;
}

bool GCLoaderStorage::isWriteProtected() const {
    return !m_isWriteCapable;
}

bool GCLoaderStorage::transfer(u32 command, u32 argument1, u32 argument2, u32 size) {
    if (m_isFaulted) {
        return false;
    }

    if (!enter()) {
        return false;
    }

    bool ok = runCommand(command, argument1, argument2, size);
    leave(!m_isFaulted);
    return ok;
}

bool GCLoaderStorage::runCommand(u32 command, u32 argument1, u32 argument2, u32 size,
        bool isWrite) {
    disr = Status::Causes;

    dicmdbuf0 = command;
    dicmdbuf1 = argument1;
    dicmdbuf2 = argument2;
    if (size) {
        if (isWrite) {
            DCache::Flush(m_buffer, size);
        } else {
            DCache::Invalidate(m_buffer, size);
        }
        dimar = Memory::CachedToPhysical(m_buffer);
        dilength = size;
    } else {
        dimar = 0x0;
        dilength = 0x0;
    }

    u32 control = Register::Start;
    if (size) {
        control |= Register::Dma;
    }
    if (isWrite) {
        control |= Register::Mode;
    }
    dicr = control;

    bool completed = false;
    s64 deadline = Clock::GetMonotonicTicks() + Clock::SecondsToTicks(TimeoutSeconds);
    while (Clock::GetMonotonicTicks() < deadline) {
        if (!(dicr & Register::Start)) {
            completed = true;
            break;
        }
    }

    bool ok = false;
    if (completed) {
        u32 status = disr;
        ok = (status & Status::Complete) && !(status & (Status::Error | Status::Break));
        if (size && !isWrite) {
            DCache::Invalidate(m_buffer, size);
        }
    }

    if (!completed) {
        DEBUG("GC Loader command %08x timed out", command);
        m_isFaulted = true;
    }

    return ok;
}
