// No real cameras: the core test runs anywhere
#include "../src/core/cam_core.h"
namespace gmcam {
std::unique_ptr<Backend> make_platform_backend() { return nullptr; }
const char* platform_backend_name() { return "no cameras, test"; }
bool platform_supported() { return true; }
int platform_permission() { return kGranted; }
void platform_request_permission(std::function<void(int, std::string)> cb) { cb(kGranted, ""); }
}
