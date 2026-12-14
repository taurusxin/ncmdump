#pragma once
#ifdef _WIN32
#define NCMDUMP_CALL __cdecl
#if defined(NCMDUMP_EXPORTS)
#define NCMDUMP_API __declspec(dllexport)
#else
#define NCMDUMP_API __declspec(dllimport)
#endif
#else
#define NCMDUMP_CALL
#define NCMDUMP_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
typedef struct NeteaseCrypt NeteaseCrypt;
// UTF-8 paths. Creation returns NULL on failure. An empty output path selects the input directory.
NCMDUMP_API NeteaseCrypt* NCMDUMP_CALL CreateNeteaseCrypt(const char* path);
NCMDUMP_API int NCMDUMP_CALL Dump(NeteaseCrypt* handle, const char* outputPath);
NCMDUMP_API void NCMDUMP_CALL FixMetadata(NeteaseCrypt* handle);
NCMDUMP_API void NCMDUMP_CALL DestroyNeteaseCrypt(NeteaseCrypt* handle);
#ifdef __cplusplus
}
#endif
