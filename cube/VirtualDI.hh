#pragma once

#include "cube/storage/Storage.hh"

#include <portable/Array.hh>

class VirtualDI {
public:
    static void Init(const char *gamesPath = "main:/games");
    static bool IsInit();
    static bool Mount();
    static bool Mount(const char *gamesPath);
    static bool Read(void *dst, u32 size, u32 offset);

private:
    static bool Mount(Array<char, 256> &path, Storage::DirHandle &dir);
    static bool Mount(Array<char, 256> &path, Storage::FileHandle &file);
    static bool ReadDiscID(Storage::FileHandle &file);

    static const char *s_gamesPath;
    static Storage::FileHandle *s_file;
};
