# SDL 3 for its camera subsystem (Windows, macOS, Linux). ZXing-C++ is compiled by ../src/CMakeLists.txt.
add_library(ext_third_party INTERFACE)

if(ANDROID OR CMAKE_OSX_SYSROOT MATCHES "iphone")
  return()
endif()

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_STATIC_PIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
set(SDL_UNINSTALL OFF CACHE BOOL "" FORCE)
set(SDL_CCACHE OFF CACHE BOOL "" FORCE)
# only the camera (which needs SDL's video code for pixel formats, but no window)
foreach(off AUDIO GPU RENDER JOYSTICK HAPTIC HIDAPI POWER SENSOR DIALOG TRAY OPENGL OPENGLES VULKAN METAL OFFSCREEN
            DUMMYCAMERA COCOA PIPEWIRE LIBUDEV DBUS IBUS LIBURING X11 WAYLAND KMSDRM RPI ROCKCHIP VIVANTE OPENVR FRIBIDI LIBTHAI)
  set(SDL_${off} OFF CACHE BOOL "" FORCE)
endforeach()
if(UNIX AND NOT APPLE)
  set(SDL_UNIX_CONSOLE_BUILD ON CACHE BOOL "" FORCE)
endif()
set(SDL_CAMERA ON CACHE BOOL "" FORCE)
set(SDL_VIDEO ON CACHE BOOL "" FORCE)
set(SDL_DUMMYVIDEO ON CACHE BOOL "" FORCE)

add_subdirectory(SDL EXCLUDE_FROM_ALL)
# nothing of SDL is visible outside: another extension, or the game, may carry its own copy
set_target_properties(SDL3-static PROPERTIES C_VISIBILITY_PRESET hidden CXX_VISIBILITY_PRESET hidden OBJC_VISIBILITY_PRESET hidden)
target_compile_definitions(SDL3-static PUBLIC SDL_DECLSPEC=)
target_link_libraries(ext_third_party INTERFACE SDL3::SDL3-static)
