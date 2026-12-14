// ##### extgen :: Auto-generated file do not edit!! #####

#import "GMCameraInternal_ios.h"
#import "native/GMCameraInternal_exports.h"
#import <objc/runtime.h>


extern "C" const char* extOptGetString(char* _ext, char* _opt);

// Adapter: matches const signature expected by the C++ API
static const char* ExtOptGetString(const char* ext, const char* opt)
{
    return extOptGetString(const_cast<char*>(ext), const_cast<char*>(opt));
}

static BOOL GMIsSubclassOf(Class cls, Class base)
{
    for (Class c = cls; c != Nil; c = class_getSuperclass(c)) {
        if (c == base) return YES;
    }
    return NO;
}

static void GMInjectSelectorsIntoSubclass(Class subclass, Class base)
{
    // Build set of methods already defined on subclass
    unsigned subCount = 0;
    Method *subList = class_copyMethodList(subclass, &subCount);

    CFMutableSetRef owned = CFSetCreateMutable(kCFAllocatorDefault, 0, NULL);
    for (unsigned i = 0; i < subCount; ++i) {
        CFSetAddValue(owned, method_getName(subList[i]));
    }

    // Walk base class methods
    unsigned baseCount = 0;
    Method *baseList = class_copyMethodList(base, &baseCount);

    for (unsigned i = 0; i < baseCount; ++i) {
        SEL sel = method_getName(baseList[i]);
        const char *name = sel_getName(sel);

        // Only inject extension selectors (methods prefixed with __EXT_NATIVE__)
        if (!name || strncmp(name, "__EXT_NATIVE__", 13) != 0) continue;

        // Add only if subclass doesn't already have it
        if (!CFSetContainsValue(owned, sel)) {
            IMP imp = method_getImplementation(baseList[i]);
            const char *types = method_getTypeEncoding(baseList[i]);
            if (class_addMethod(subclass, sel, imp, types)) {
                CFSetAddValue(owned, sel);
            }
        }
    }

    if (subList) free(subList);
    if (baseList) free(baseList);
    if (owned) CFRelease(owned);
}

@implementation GMCameraInternal

+ (void)load
{
    // Find all loaded classes
    int num = objc_getClassList(NULL, 0);
    if (num <= 0) return;

    Class *classes = (Class *)malloc(sizeof(Class) * (unsigned)num);
    num = objc_getClassList(classes, num);

    Class base = [GMCameraInternal class];

    for (int i = 0; i < num; ++i) {
        Class cls = classes[i];
        if (cls == base) continue;

        // We only care about direct or indirect subclasses
        if (GMIsSubclassOf(cls, base)) {
            GMInjectSelectorsIntoSubclass(cls, base);
        }
    }

    free(classes);

    gm::details::GMRTRunnerInterface ri{};
    ri.ExtOptGetString = &ExtOptGetString;
    GMExtensionInitialise(&ri, sizeof(ri));
}

- (char*)__EXT_NATIVE__device_camera_get_version
{
    return __EXT_NATIVE__device_camera_get_version();
}
- (char*)__EXT_NATIVE__device_camera_last_error
{
    return __EXT_NATIVE__device_camera_last_error();
}
- (double)__EXT_NATIVE__device_camera_is_supported
{
    return __EXT_NATIVE__device_camera_is_supported();
}
- (double)__EXT_NATIVE__device_camera_shutdown
{
    return __EXT_NATIVE__device_camera_shutdown();
}
- (double)__EXT_NATIVE__device_camera_get_open_count
{
    return __EXT_NATIVE__device_camera_get_open_count();
}
- (double)__EXT_NATIVE__device_camera_set_test_devices:(double)count
{
    return __EXT_NATIVE__device_camera_set_test_devices(count);
}
- (double)__EXT_NATIVE__device_camera_test_set_plugged:(double)index arg1:(double)plugged
{
    return __EXT_NATIVE__device_camera_test_set_plugged(index, plugged);
}
- (double)__EXT_NATIVE__device_camera_get_permission
{
    return __EXT_NATIVE__device_camera_get_permission();
}
- (double)__EXT_NATIVE__device_camera_request_permission:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__device_camera_request_permission(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__device_camera_get_devices:(char*)__ret_buffer arg1:(double)__ret_buffer_length
{
    return __EXT_NATIVE__device_camera_get_devices(__ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__device_camera_watch:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__device_camera_watch(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__device_camera_unwatch
{
    return __EXT_NATIVE__device_camera_unwatch();
}
- (double)__EXT_NATIVE__device_camera_open:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__device_camera_open(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__device_camera_close:(double)camera
{
    return __EXT_NATIVE__device_camera_close(camera);
}
- (double)__EXT_NATIVE__device_camera_get_state:(double)camera
{
    return __EXT_NATIVE__device_camera_get_state(camera);
}
- (double)__EXT_NATIVE__device_camera_get_device:(double)camera arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length
{
    return __EXT_NATIVE__device_camera_get_device(camera, __ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__device_camera_set_paused:(double)camera arg1:(double)paused
{
    return __EXT_NATIVE__device_camera_set_paused(camera, paused);
}
- (double)__EXT_NATIVE__device_camera_get_stats:(double)camera arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length
{
    return __EXT_NATIVE__device_camera_get_stats(camera, __ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__device_camera_get_frame_id:(double)camera
{
    return __EXT_NATIVE__device_camera_get_frame_id(camera);
}
- (double)__EXT_NATIVE__device_camera_get_width:(double)camera
{
    return __EXT_NATIVE__device_camera_get_width(camera);
}
- (double)__EXT_NATIVE__device_camera_get_height:(double)camera
{
    return __EXT_NATIVE__device_camera_get_height(camera);
}
- (double)__EXT_NATIVE__device_camera_set_mirror:(double)camera arg1:(double)mode
{
    return __EXT_NATIVE__device_camera_set_mirror(camera, mode);
}
- (double)__EXT_NATIVE__device_camera_is_mirrored:(double)camera
{
    return __EXT_NATIVE__device_camera_is_mirrored(camera);
}
- (double)__EXT_NATIVE__device_camera_set_rotation:(double)camera arg1:(double)degrees
{
    return __EXT_NATIVE__device_camera_set_rotation(camera, degrees);
}
- (double)__EXT_NATIVE__device_camera_read_rgba:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__device_camera_read_rgba(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE____device_camera_fetch:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE____device_camera_fetch(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE____device_camera_web:(double)camera arg1:(double)what
{
    return __EXT_NATIVE____device_camera_web(camera, what);
}
- (double)__EXT_NATIVE__device_camera_get_controls:(double)camera arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length
{
    return __EXT_NATIVE__device_camera_get_controls(camera, __ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__device_camera_set_torch:(double)camera arg1:(double)on
{
    return __EXT_NATIVE__device_camera_set_torch(camera, on);
}
- (double)__EXT_NATIVE__device_camera_set_zoom:(double)camera arg1:(double)zoom
{
    return __EXT_NATIVE__device_camera_set_zoom(camera, zoom);
}
- (double)__EXT_NATIVE__device_camera_set_exposure:(double)camera arg1:(double)ev
{
    return __EXT_NATIVE__device_camera_set_exposure(camera, ev);
}
- (double)__EXT_NATIVE__device_camera_set_focus_point:(double)camera arg1:(double)x arg2:(double)y
{
    return __EXT_NATIVE__device_camera_set_focus_point(camera, x, y);
}
- (double)__EXT_NATIVE__device_camera_set_focus_mode:(double)camera arg1:(double)mode
{
    return __EXT_NATIVE__device_camera_set_focus_mode(camera, mode);
}
- (double)__EXT_NATIVE____device_camera_take_photo:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE____device_camera_take_photo(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE____device_camera_photo_read:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE____device_camera_photo_read(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__device_camera_scan_start:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__device_camera_scan_start(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__device_camera_scan_stop:(double)camera
{
    return __EXT_NATIVE__device_camera_scan_stop(camera);
}
- (double)__EXT_NATIVE__device_camera_scan_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__device_camera_scan_buffer(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__GMCamera_invocation_handler:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__GMCamera_invocation_handler(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__GMCamera_queue_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__GMCamera_queue_buffer(__arg_buffer, __arg_buffer_length);
}
@end

