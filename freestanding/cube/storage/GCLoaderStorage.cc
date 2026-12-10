#include <cube/storage/GCLoaderStorage.hh>

extern "C" volatile u32 disr;
extern "C" volatile u32 dicr;

bool GCLoaderStorage::enter() {
    return !(dicr & Register::Start);
}

void GCLoaderStorage::leave(bool completed) {
    if (completed) {
        disr = Status::Causes;
    }
}
