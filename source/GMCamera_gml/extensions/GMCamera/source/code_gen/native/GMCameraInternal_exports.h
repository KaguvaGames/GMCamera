// ##### extgen :: Auto-generated file do not edit!! #####

#pragma once
#include "core/GMExtUtils.h"

// Internal function used for fetching dispatched function calls to GML
GMEXPORT double __EXT_NATIVE__GMCamera_invocation_handler(char* __ret_buffer, double __ret_buffer_length);

// Internal function used for queueing buffers to native code
GMEXPORT double __EXT_NATIVE__GMCamera_queue_buffer(char* __arg_buffer, double __arg_buffer_length);

GMEXPORT char* __EXT_NATIVE__device_camera_get_version();
GMEXPORT char* __EXT_NATIVE__device_camera_last_error();
GMEXPORT double __EXT_NATIVE__device_camera_is_supported();
GMEXPORT double __EXT_NATIVE__device_camera_shutdown();
GMEXPORT double __EXT_NATIVE__device_camera_get_open_count();
GMEXPORT double __EXT_NATIVE__device_camera_set_test_devices(double count);
GMEXPORT double __EXT_NATIVE__device_camera_test_set_plugged(double index, double plugged);
GMEXPORT double __EXT_NATIVE__device_camera_get_permission();
GMEXPORT double __EXT_NATIVE__device_camera_request_permission(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__device_camera_get_devices(char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__device_camera_watch(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__device_camera_unwatch();
GMEXPORT double __EXT_NATIVE__device_camera_open(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__device_camera_close(double camera);
GMEXPORT double __EXT_NATIVE__device_camera_get_state(double camera);
GMEXPORT double __EXT_NATIVE__device_camera_get_device(double camera, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__device_camera_set_paused(double camera, double paused);
GMEXPORT double __EXT_NATIVE__device_camera_get_stats(double camera, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__device_camera_get_frame_id(double camera);
GMEXPORT double __EXT_NATIVE__device_camera_get_width(double camera);
GMEXPORT double __EXT_NATIVE__device_camera_get_height(double camera);
GMEXPORT double __EXT_NATIVE__device_camera_set_mirror(double camera, double mode);
GMEXPORT double __EXT_NATIVE__device_camera_is_mirrored(double camera);
GMEXPORT double __EXT_NATIVE__device_camera_set_rotation(double camera, double degrees);
GMEXPORT double __EXT_NATIVE__device_camera_read_rgba(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE____device_camera_fetch(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE____device_camera_web(double camera, double what);
GMEXPORT double __EXT_NATIVE__device_camera_get_controls(double camera, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__device_camera_set_torch(double camera, double on);
GMEXPORT double __EXT_NATIVE__device_camera_set_zoom(double camera, double zoom);
GMEXPORT double __EXT_NATIVE__device_camera_set_exposure(double camera, double ev);
GMEXPORT double __EXT_NATIVE__device_camera_set_focus_point(double camera, double x, double y);
GMEXPORT double __EXT_NATIVE__device_camera_set_focus_mode(double camera, double mode);
GMEXPORT double __EXT_NATIVE____device_camera_take_photo(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE____device_camera_photo_read(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__device_camera_scan_start(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__device_camera_scan_stop(double camera);
GMEXPORT double __EXT_NATIVE__device_camera_scan_buffer(char* __arg_buffer, double __arg_buffer_length);

