#pragma once

#include "cube/storage/FATStorage.hh"

class GCLoaderStorage : private FATStorage {
public:
    enum {
        BufferSize = 4096,
        BufferAlignment = 32,
    };

    GCLoaderStorage(class Mutex *mutex, void *buffer);
    ~GCLoaderStorage();

    bool mount();
    bool hasTimedOut() const;

private:
    enum {
        SectorSize = 512,
        SectorsPerBuffer = BufferSize / SectorSize,
        TimeoutSeconds = 1,
    };

    class Command {
    public:
        enum {
            Inquiry = 0x12000000,
            Read = 0xB2000000,
            WriteBuffer = 0xB9000000,
            Write = 0xBA000000,
        };

    private:
        Command();
    };

    class Register {
    public:
        enum {
            Start = 1 << 0,
            Dma = 1 << 1,
            Mode = 1 << 2,
        };

    private:
        Register();
    };

    class Status {
    public:
        enum {
            BreakSignal = 1 << 0,
            Error = 1 << 2,
            Complete = 1 << 4,
            Break = 1 << 6,
            Causes = Error | Complete | Break,
            Masks = 1 << 1 | 1 << 3 | 1 << 5,
        };

    private:
        Status();
    };

    class Inquiry {
    public:
        enum {
            SignatureOffset = 4,
            Signature = 0x20196c64,
            CapabilityOffset = 9,
            WriteCapability = 'w',
        };

    private:
        Inquiry();
    };

    void poll() override;
    u32 priority() override;
    const char *prefix() override;

    u32 sectorSize() override;
    bool read(u32 firstSector, u32 sectorCount, void *buffer) override;
    bool write(u32 firstSector, u32 sectorCount, const void *buffer) override;
    bool erase(u32 firstSector, u32 sectorCount) override;
    bool sync() override;

    bool isWriteProtected() const override;

    bool enter();
    void leave(bool completed);
    bool transfer(u32 command, u32 argument1, u32 argument2, u32 size);
    bool runCommand(u32 command, u32 argument1, u32 argument2, u32 size, bool isWrite = false);

    void *m_buffer;
    bool m_isWriteCapable;
    bool m_isFaulted;
    u32 m_interruptState;
    u32 m_masks;
};
