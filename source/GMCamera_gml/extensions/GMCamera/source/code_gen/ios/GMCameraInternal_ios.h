// ##### extgen :: Auto-generated file do not edit!! #####

#import <Foundation/Foundation.h>

@interface GMCameraInternal : NSObject
- (char*)__EXT_NATIVE__device_camera_get_version;
- (char*)__EXT_NATIVE__device_camera_last_error;
- (double)__EXT_NATIVE__device_camera_is_supported;
- (double)__EXT_NATIVE__device_camera_shutdown;
- (double)__EXT_NATIVE__device_camera_get_open_count;
- (double)__EXT_NATIVE__device_camera_set_test_devices:(double)count;
- (double)__EXT_NATIVE__device_camera_test_set_plugged:(double)index arg1:(double)plugged;
- (double)__EXT_NATIVE__device_camera_get_permission;
- (double)__EXT_NATIVE__device_camera_request_permission:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__device_camera_get_devices:(char*)__ret_buffer arg1:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__device_camera_watch:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__device_camera_unwatch;
- (double)__EXT_NATIVE__device_camera_open:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__device_camera_close:(double)camera;
- (double)__EXT_NATIVE__device_camera_get_state:(double)camera;
- (double)__EXT_NATIVE__device_camera_get_device:(double)camera arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__device_camera_set_paused:(double)camera arg1:(double)paused;
- (double)__EXT_NATIVE__device_camera_get_stats:(double)camera arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__device_camera_get_frame_id:(double)camera;
- (double)__EXT_NATIVE__device_camera_get_width:(double)camera;
- (double)__EXT_NATIVE__device_camera_get_height:(double)camera;
- (double)__EXT_NATIVE__device_camera_set_mirror:(double)camera arg1:(double)mode;
- (double)__EXT_NATIVE__device_camera_is_mirrored:(double)camera;
- (double)__EXT_NATIVE__device_camera_set_rotation:(double)camera arg1:(double)degrees;
- (double)__EXT_NATIVE__device_camera_read_rgba:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE____device_camera_fetch:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE____device_camera_web:(double)camera arg1:(double)what;
- (double)__EXT_NATIVE__device_camera_get_controls:(double)camera arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__device_camera_set_torch:(double)camera arg1:(double)on;
- (double)__EXT_NATIVE__device_camera_set_zoom:(double)camera arg1:(double)zoom;
- (double)__EXT_NATIVE__device_camera_set_exposure:(double)camera arg1:(double)ev;
- (double)__EXT_NATIVE__device_camera_set_focus_point:(double)camera arg1:(double)x arg2:(double)y;
- (double)__EXT_NATIVE__device_camera_set_focus_mode:(double)camera arg1:(double)mode;
- (double)__EXT_NATIVE____device_camera_take_photo:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE____device_camera_photo_read:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__device_camera_scan_start:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__device_camera_scan_stop:(double)camera;
- (double)__EXT_NATIVE__device_camera_scan_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__GMCamera_invocation_handler:(char*)__ret_buffer arg1:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__GMCamera_queue_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
@end

