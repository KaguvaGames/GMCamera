/// Every camera at once (up to 4), each with its own state. Phones open one, some front and back.
cams = [];
var _list = device_camera_get_devices();
for (var _i = 0; _i < array_length(_list) && array_length(cams) < 4; _i++)
{
    // the autotest never turns a real camera on: it runs on machines with people in front of them
    if (GMCAM_AUTOTEST && string_pos("test:", _list[_i].id) != 1) continue;
    var _slot = { handle: 0, title: _list[_i].name, note: "" };
    var _o = new DeviceCameraOptions();
    _o.width = 640;
    _o.height = 480;
    _slot.handle = device_camera_open(_list[_i].id, _o, method(_slot, function(_e)
    {
        if (_e.type == DeviceCameraEventType.Failed || _e.type == DeviceCameraEventType.Disconnected) note = dc_error_name(_e.error) + ": " + _e.message;
    }));
    array_push(cams, _slot);
}
