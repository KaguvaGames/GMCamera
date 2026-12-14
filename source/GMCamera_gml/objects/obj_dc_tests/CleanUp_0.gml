if (cam > 0) device_camera_free(cam);
if (cam_b > 0) device_camera_free(cam_b);
if (cam_c > 0) device_camera_free(cam_c);
device_camera_unwatch();
device_camera_set_test_devices(global.dc_test_cameras);
if (buffer_exists(buf)) buffer_delete(buf);
