/// The menu: permission, the list of cameras (kept up to date by device_camera_watch) and the pages
devices = device_camera_get_devices();
device_camera_watch(function(_e)
{
    var _name = is_undefined(_e.device) ? "" : _e.device.name;
    global.dc_message = (_e.type == DeviceCameraEventType.DeviceAdded ? "plugged in: " : "gone: ") + _name;
    devices = device_camera_get_devices();
});
