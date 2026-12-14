#include <ncmdump/libncmdump.h>
#include "core/converter.hpp"
#include "io/utf8.hpp"

struct NeteaseCrypt {
    ncm::Track track;
    ncm::fs::path output;
};

NeteaseCrypt* NCMDUMP_CALL CreateNeteaseCrypt(const char* path) {
    if (!path)
        return nullptr;
    try {
        return new NeteaseCrypt{ncm::readTrack(ncm::fromUtf8(path)), {}};
    } catch (...) {
        return nullptr;
    }
}
int NCMDUMP_CALL Dump(NeteaseCrypt* handle, const char* folder) {
    if (!handle)
        return 1;
    handle->output.clear();
    if (!folder)
        return 1;
    try {
        handle->output = ncm::dump(handle->track, ncm::fromUtf8(folder), ncm::Output::audioOnly);
        return 0;
    } catch (...) {
        return 1;
    }
}
void NCMDUMP_CALL FixMetadata(NeteaseCrypt* handle) {
    if (!handle || handle->output.empty())
        return;
    try {
        ncm::fixMetadata(handle->track, handle->output);
    } catch (...) { /* The legacy void ABI cannot report errors. Preserve the completed Dump. */
    }
}
void NCMDUMP_CALL DestroyNeteaseCrypt(NeteaseCrypt* handle) {
    delete handle;
}
