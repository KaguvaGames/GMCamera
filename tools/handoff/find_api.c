/* A stand-in for another extension: loads the built GMCamera library the way GameMaker does, finds its frame interface
 * with nothing but gmcamera_frame.h, and publishes a frame.   find_api <full path of the library> */
#include <stdio.h>
#include <string.h>
#if defined(_WIN32)
#include <windows.h>
#endif
#include "../../source/GMCamera_gml/extensions/GMCamera/source/include/gmcamera_frame.h"
int main(int argc, char** argv) {
    if (argc < 2) return 2;
    printf("before loading: %s\n", gmcamera_find_frame_api() ? "found (wrong)" : "not there (right)");
#if defined(_WIN32)
    if (!LoadLibraryA(argv[1])) { printf("can't load it: %lu\n", GetLastError()); return 1; }
#else
    if (!dlopen(argv[1], RTLD_LAZY | RTLD_LOCAL)) { printf("can't load it: %s\n", dlerror()); return 1; }
#endif
    const GMCameraFrameAPI* api = gmcamera_find_frame_api();
    if (!api) { printf("FAILED: no interface\n"); return 1; }
    GMCameraFrame f; memset(&f, 0, sizeof f); f.struct_size = sizeof f;
    int r = api->acquire_latest(1, 0, &f);
    printf("version %u, acquire_latest without a camera: %d\n", api->version, r);
    printf("%s\n", r == GMCAMERA_INVALID_CAMERA && api->version == GMCAMERA_FRAME_API_VERSION ? "PASSED" : "FAILED");
    return 0;
}
