// What SDL's camera subsystem doesn't tell: the permission, a device's system id, where it is mounted, is it still there.
// One small file per desktop: sdl_platform_win.cpp, sdl_platform_mac.mm, sdl_platform_linux.cpp.
#pragma once
#include <functional>
#include <string>

namespace gmcam {

void sdl_platform_thread_begin(); // on the control thread, before SDL starts (COM on Windows)
void sdl_platform_thread_end();

std::string sdl_platform_device_id(void* sdl_handle); // stable while plugged in
bool sdl_platform_present(const std::string& id);
int sdl_platform_facing(const std::string& id);       // a Facing, kExternal when it can't be told
// Calls changed() (any thread) when the system says a camera came or went. False: there is no such event, look instead
bool sdl_platform_watch(std::function<void()> changed);
void sdl_platform_unwatch();

} // namespace gmcam
