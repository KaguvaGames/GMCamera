/// The live page: one camera with everything it can do
codes = [];
scanning = false;
controls = undefined;
photo_sprite = -1;
failed = "";
fit = DeviceCameraFit.Contain;
mirror = DeviceCameraMirror.Auto;
mirror_names = ["auto", "off", "on"];
fit_names = ["contain", "cover", "stretch"];

var _o = new DeviceCameraOptions();
_o.width = 1280;
_o.height = 720;
cam = device_camera_open(global.dc_device, _o, function(_e)
{
    switch (_e.type)
    {
        case DeviceCameraEventType.Opened:
            global.dc_message = _e.device.name + ": " + string(_e.width) + " x " + string(_e.height) + ", " + string(_e.fps) + " fps";
            controls = device_camera_get_controls(cam);
            break;
        case DeviceCameraEventType.Failed:
        case DeviceCameraEventType.Disconnected:
            failed = dc_error_name(_e.error) + ": " + _e.message;
            break;
        case DeviceCameraEventType.Interrupted: global.dc_message = "the system took the camera for a moment"; break;
        case DeviceCameraEventType.Resumed: global.dc_message = "the camera is back"; break;
    }
});

set_scanning = function(_on)
{
    scanning = _on;
    codes = [];
    if (!_on) { device_camera_scan_stop(cam); return; }
    var _s = new DeviceCameraScanOptions();
    _s.follow = true;   // call back after every look: the frames drawn around the codes move with them
    device_camera_scan_start(cam, _s, function(_r) { codes = _r.codes; });
};

take_photo = function()
{
    var _r = device_camera_take_photo(cam, "gmcamera_photo.jpg", undefined, function(_p)
    {
        if (!_p.success) { global.dc_message = "photo: " + dc_error_name(_p.error) + " " + _p.message; return; }
        global.dc_message = "photo " + string(_p.width) + " x " + string(_p.height) + ", " + string(_p.size div 1024) + " KB: " + _p.path;
        if (os_browser != browser_not_a_browser) return;
        if (sprite_exists(photo_sprite)) sprite_delete(photo_sprite);
        photo_sprite = sprite_add(_p.path, 1, false, false, 0, 0);
    });
    if (_r == DeviceCameraError.Ok) global.dc_message = "taking a photo...";
};
