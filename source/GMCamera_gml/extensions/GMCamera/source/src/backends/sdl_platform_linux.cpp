// Linux: V4L2 device files. There is no permission to ask for; the player's user must be allowed to read /dev/video*.
#include "../core/cam_core.h"
#include "sdl_platform.h"
#include <cstdio>
#include <unistd.h>

namespace gmcam {

void sdl_platform_thread_begin() {}
void sdl_platform_thread_end() {}

// The start of V4L2DeviceHandle in SDL_camera_v4l2.c
struct V4L2Handle { char* bus_info; char* path; };

std::string sdl_platform_device_id(void* handle) {
    const auto* h = static_cast<const V4L2Handle*>(handle);
    return h && h->path ? h->path : "";
}
bool sdl_platform_present(const std::string& id) { return id.empty() || id[0] != '/' || access(id.c_str(), F_OK) == 0; }

int sdl_platform_facing(const std::string& id) {
    // "fixed" = soldered in: a laptop's camera looks at its user
    const size_t slash = id.rfind('/');
    if (slash == std::string::npos) return kExternal;
    const std::string path = "/sys/class/video4linux" + id.substr(slash) + "/device/../removable";
    int facing = kExternal;
    if (FILE* f = std::fopen(path.c_str(), "r")) {
        char word[16] = {};
        if (std::fscanf(f, "%15s", word) == 1 && std::string(word) == "fixed") facing = kFront;
        std::fclose(f);
    }
    return facing;
}

bool sdl_platform_watch(std::function<void()>) { return false; } // the engine looks every 1.5 s
void sdl_platform_unwatch() {}

int platform_permission() { return kGranted; }
void platform_request_permission(std::function<void(int, std::string)> cb) { cb(kGranted, ""); }

} // namespace gmcam
