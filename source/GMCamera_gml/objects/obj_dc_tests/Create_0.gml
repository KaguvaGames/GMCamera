/// The autotest: runs by itself in the Autotest configuration, needs no camera (it uses GMCamera's test cameras).
/// The log goes to gmcamera_autotest_log.txt in the save folder and to the console ("GMCAM: ...").
///
/// Each step starts something and then waits until its condition holds (or its time is up).
log_lines = [];
passed = 0;
failed = 0;
events = {};          // camera handle -> array of DeviceCameraEvent
watched = [];
cam = 0;
cam_b = 0;
cam_c = 0;
scan = undefined;
scans = 0;
photo = undefined;
perm = undefined;
real_ok = false;
preview_cam = -1;
game_steps = 0;
mark = 0;
buf = -1;
web = os_browser != browser_not_a_browser;
real_wanted = false;  // opens the default camera too, so only when asked: HTML5 ?real=1 (a made-up one, see tools/web),
                      // elsewhere the environment variable GMCAM_REAL=1 (Linux: the kernel's made-up camera, see tools/linux)
if (!web && environment_get_variable("GMCAM_REAL") == "1") real_wanted = true;
for (var _i = 0; _i <= parameter_count(); _i++)
{
    if (string_pos("real=1", string(parameter_string(_i))) > 0) real_wanted = true;
}

say = function(_s)
{
    show_debug_message("GMCAM: " + _s);
    array_push(log_lines, _s);
};
check = function(_ok, _what)
{
    if (_ok) { passed++; say("ok    " + _what); }
    else { failed++; say("FAIL  " + _what + "   [last error: " + string(device_camera_last_error()) + "]"); }
};
near = function(_colour, _r, _g, _b, _tol = 12)
{
    return abs(colour_get_red(_colour) - _r) <= _tol && abs(colour_get_green(_colour) - _g) <= _tol && abs(colour_get_blue(_colour) - _b) <= _tol;
};
/// The colour at a place (0-1) of a surface
at = function(_surf, _u, _v)
{
    return surface_getpixel_ext(_surf, floor(_u * surface_get_width(_surf)), floor(_v * surface_get_height(_surf))) & $FFFFFF;
};
rgb = function(_c) { return string(colour_get_red(_c)) + "," + string(colour_get_green(_c)) + "," + string(colour_get_blue(_c)); };
/// Checks the 8 bars, the grey strip and the codes' white areas: the right way up, not flipped (or flipped)
check_picture = function(_surf, _flipped, _what)
{
    static _bars = [[255, 255, 255], [255, 255, 0], [0, 255, 255], [0, 255, 0], [255, 0, 255], [255, 0, 0], [0, 0, 255], [0, 0, 0]];
    if (!surface_exists(_surf)) { check(false, _what + ": no surface"); return; }
    var _bad = "";
    for (var _i = 0; _i < 8; _i++)
    {
        var _u = (_i + 0.5) / 8, _c = at(_surf, _flipped ? 1 - _u : _u, 0.12), _b = _bars[_i];
        if (!near(_c, _b[0], _b[1], _b[2])) _bad += " bar" + string(_i) + "=" + rgb(_c);
    }
    var _s = at(_surf, _flipped ? 0.95 : 0.05, 0.28);
    if (!near(_s, 64, 64, 64)) _bad += " strip=" + rgb(_s);
    var _q = at(_surf, _flipped ? 0.995 : 0.005, 0.993);   // the QR code's white border, bottom left
    if (!near(_q, 255, 255, 255)) _bad += " qr=" + rgb(_q);
    check(_bad == "", _what + _bad);
};
on_event = function(_e)
{
    var _k = string(_e.camera);
    if (is_undefined(events[$ _k])) events[$ _k] = [];
    array_push(events[$ _k], _e);
    if (_e.message != "") say("      event " + string(_e.type) + " camera " + _k + ": " + _e.message);
};
event_of = function(_cam, _type)
{
    var _list = events[$ string(_cam)];
    if (is_undefined(_list)) return undefined;
    for (var _i = 0; _i < array_length(_list); _i++) if (_list[_i].type == _type) return _list[_i];
    return undefined;
};
code_of = function(_scan, _format)
{
    for (var _i = 0; _i < array_length(_scan.codes); _i++) if (_scan.codes[_i].format == _format) return _scan.codes[_i];
    return undefined;
};
options = function(_w, _h, _fps)
{
    var _o = new DeviceCameraOptions();
    _o.width = _w; _o.height = _h; _o.fps = _fps;
    return _o;
};
watched_has = function(_type, _id)
{
    for (var _i = 0; _i < array_length(watched); _i++) if (watched[_i].type == _type && watched[_i].device.id == _id) return true;
    return false;
};

steps = [];
/// start: runs once; done: asked every step, true = go on; timeout: seconds
step = function(_name, _start, _done = undefined, _timeout = 15)
{
    array_push(steps, { name: _name, start: _start, done: _done, timeout: _timeout });
};
step_i = 0;
step_started = false;
step_time = 0;

if (GMCAM_PHONE_REAL) real_wanted = true;   // a phone build for a person with the phone (tools/android/build_android.ps1 -Real)
// ---------------------------------------------------------------------------------------------------------------------
step("start", function()
{
    var _version = device_camera_get_version();
    say("start " + string(_version) + ", os " + string(os_type) + (web ? " browser" : ""));
    check(is_string(_version) && string_pos("GMCamera 1.", _version) == 1, "version");
    say("INFO  supported " + string(device_camera_is_supported()) + ", permission " + string(device_camera_get_permission())
        + ", r8 " + string(surface_format_is_supported(surface_r8unorm)) + ", rg8 " + string(surface_format_is_supported(surface_rg8unorm)));
    check(device_camera_get_open_count() == 0, "no camera is open");
    check(device_camera_set_test_devices(9) == DeviceCameraError.InvalidArgument, "set_test_devices checks its number");
    check(device_camera_set_test_devices(4) == DeviceCameraError.Ok, "4 test cameras");
    var _list = device_camera_get_devices(), _tests = [];
    for (var _i = 0; _i < array_length(_list); _i++)
    {
        var _d = _list[_i];
        if (string_pos("test:", _d.id) == 1) array_push(_tests, _d);
        else say("INFO  camera \"" + _d.name + "\" facing " + string(_d.facing) + ", " + string(array_length(_d.formats)) + " formats");
    }
    check(array_length(_tests) == 4, "the list has them");
    if (array_length(_tests) == 4)
    {
        check(_tests[0].id == "test:0" && _tests[0].facing == DeviceCameraFacing.Front && _tests[0].has_torch, "test:0 is a front camera with a torch");
        check(array_length(_tests[0].formats) == 1 && _tests[0].formats[0].width == 1280 && _tests[0].formats[0].height == 720, "its format");
        check(_tests[2].facing == DeviceCameraFacing.External && _tests[2].name != "" && !_tests[2].has_torch, "test:2 is an external one");
    }
    check(device_camera_watch(function(_e) { array_push(watched, _e); }) == DeviceCameraError.Ok, "watch");
}, function() { return !web || array_length(device_camera_get_devices()) > 4; });   // a browser lists its cameras a moment later

step("wrong calls", function()
{
    check(device_camera_open("no such camera", undefined, on_event) == DeviceCameraError.NotFound, "an unknown id is NotFound");
    check(string_pos("no such camera", device_camera_last_error()) > 0, "last_error names it");
    check(device_camera_open("test:0", options(1, 1, 30), on_event) == DeviceCameraError.InvalidArgument, "a bad size is InvalidArgument");
    check(device_camera_open("test:0", options(640, 480, 0), on_event) == DeviceCameraError.InvalidArgument, "a bad rate is InvalidArgument");
    check(device_camera_close(12345) == DeviceCameraError.InvalidHandle, "closing nothing");
    check(device_camera_get_state(12345) == DeviceCameraState.Closed, "its state is Closed");
    check(is_undefined(device_camera_get_device(12345)) && is_undefined(device_camera_get_stats(12345)) && is_undefined(device_camera_get_controls(12345)), "its structs are undefined");
    check(device_camera_set_zoom(12345, 1) == DeviceCameraError.InvalidHandle, "its controls say InvalidHandle");
    check(!device_camera_update(12345) && !device_camera_draw(12345, 0, 0, 10, 10) && device_camera_get_surface(12345) == -1, "its picture is nothing");
    mark = 0;
}, function() { return array_length(events[$ "0"] ?? []) >= 3; });

step("the refused ones called back", function()
{
    var _l = events[$ "0"] ?? [];
    check(array_length(_l) == 3 && _l[0].type == DeviceCameraEventType.Failed && _l[0].error == DeviceCameraError.NotFound && _l[1].error == DeviceCameraError.InvalidArgument,
        "each refused open got one Failed event");
});

// ---------------------------------------------------------------------------------------------------------------------
step("open the front one", function()
{
    cam = device_camera_open("test:0", options(1280, 720, 30), on_event);
    check(cam > 0, "open gives a handle");
    check(device_camera_get_state(cam) == DeviceCameraState.Opening, "it is opening");
    check(device_camera_open("test:0", undefined, on_event) == DeviceCameraError.InUse, "the same camera twice is InUse");
}, function() { return !is_undefined(event_of(cam, DeviceCameraEventType.Opened)) && device_camera_update(cam); });

step("the front one's picture", function()
{
    var _e = event_of(cam, DeviceCameraEventType.Opened);
    check(!is_undefined(_e) && _e.width == 1280 && _e.height == 720 && _e.error == DeviceCameraError.Ok, "Opened says 1280 x 720");
    check(!is_undefined(_e) && !is_undefined(_e.device) && _e.device.id == "test:0", "and which camera");
    check(device_camera_get_state(cam) == DeviceCameraState.Running && device_camera_get_open_count() == 1, "it runs");
    check(device_camera_get_width(cam) == 1280 && device_camera_get_height(cam) == 720, "its size");
    check(bool(device_camera_is_mirrored(cam)), "a front camera is mirrored by itself");
    var _s = device_camera_get_surface(cam);
    check(surface_exists(_s) && surface_get_width(_s) == 1280 && surface_get_height(_s) == 720, "get_surface has its size");
    check_picture(_s, true, "its colours, mirrored");
    check(device_camera_get_surface(cam) == _s, "the surface is kept");
    if (!web) say("INFO  the picture goes to the graphics card as " + (__device_camera_view(cam).nv12 ? "NV12" : "RGBA"));
    else say("INFO  direct upload " + string(__device_camera_view(cam).web));

    device_camera_set_mirror(cam, DeviceCameraMirror.Off);
    check(device_camera_update(cam), "changing the mirror is a new picture");
    check(!bool(device_camera_is_mirrored(cam)), "not mirrored now");
    check_picture(device_camera_get_surface(cam), false, "its colours, not mirrored");
    check(device_camera_set_mirror(cam, 7) == DeviceCameraError.InvalidArgument, "a bad mirror mode");
});

step("drawing", function()
{
    var _s = surface_create(400, 400);
    surface_set_target(_s);
    draw_clear(c_fuchsia);
    var _ok = device_camera_draw(cam, 0, 0, 400, 400);
    surface_reset_target();
    check(_ok, "draw");
    check(near(at(_s, 0.5, 0.05), 255, 0, 255) && near(at(_s, 0.5, 0.95), 255, 0, 255), "Contain leaves borders above and below");
    check(near(at(_s, 0.05, 0.3), 255, 255, 255) && near(at(_s, 0.18, 0.3), 255, 255, 0), "and shows all of it");
    check(abs(device_camera_point_x(cam, 0.5) - 200) < 0.01 && abs(device_camera_point_y(cam, 0) - 87.5) < 0.01 && abs(device_camera_point_y(cam, 1) - 312.5) < 0.01, "point_x / point_y follow");
    surface_set_target(_s);
    draw_clear(c_fuchsia);
    device_camera_draw(cam, 0, 0, 400, 400, DeviceCameraFit.Cover);
    surface_reset_target();
    check(near(at(_s, 0.02, 0.1), 255, 255, 0) && near(at(_s, 0.98, 0.1), 0, 0, 255), "Cover cuts the sides off");   // 21.9 % is gone on each side
    surface_set_target(_s);
    draw_clear(c_fuchsia);
    device_camera_draw(cam, 0, 0, 400, 400, DeviceCameraFit.Stretch);
    surface_reset_target();
    check_picture(_s, false, "Stretch");
    surface_free(_s);
});

step("numbers and speed", function() { mark = device_camera_get_frame_id(cam); },
    function() { device_camera_update(cam); return device_camera_get_frame_id(cam) >= mark + 30; });
step("statistics", function()
{
    var _s = device_camera_get_stats(cam);
    check(!is_undefined(_s) && _s.captured >= 30 && _s.delivered > 0 && _s.delivered <= _s.captured, "captured " + string(_s.captured) + ", delivered " + string(_s.delivered) + ", skipped " + string(_s.skipped));
    check(_s.fps > 10 && _s.fps < 40, "frame rate " + string(_s.fps));
});

step("a lost surface", function()
{
    device_camera_set_paused(cam, true);
    mark = current_time;
}, function() { return current_time > mark + 300; });
step("paused", function()
{
    device_camera_update(cam);
    check(device_camera_get_state(cam) == DeviceCameraState.Paused, "it is paused");
    mark = device_camera_get_frame_id(cam);
    surface_free(__device_camera_view(cam).pixels);
    check(device_camera_update(cam), "a lost surface is loaded again, also while paused");
    check_picture(device_camera_get_surface(cam), false, "with the same picture");
    step_mark = current_time;
}, function() { return current_time > step_mark + 400; });
step("still paused", function()
{
    check(device_camera_get_frame_id(cam) == mark && !device_camera_update(cam), "no new frames while paused");
    check(device_camera_set_paused(cam, false) == DeviceCameraError.Ok, "go on");
}, function() { return device_camera_get_frame_id(cam) > mark; });

// ---------------------------------------------------------------------------------------------------------------------
step("reading pixels", function()
{
    check(device_camera_get_state(cam) == DeviceCameraState.Running, "it runs again");
    buf = buffer_create(1280 * 720 * 4 + 16, buffer_fixed, 1);
    buffer_fill(buf, 0, buffer_u8, 0, 1280 * 720 * 4 + 16);
    var _id = device_camera_read_rgba(cam, buf, 16, false);
    check(_id > mark, "read_rgba gives the frame's number");
    var _p = 16 + (100 * 1280 + 240) * 4;   // in the yellow bar
    check(abs(buffer_peek(buf, _p, buffer_u8) - 255) < 6 && abs(buffer_peek(buf, _p + 1, buffer_u8) - 255) < 6 && buffer_peek(buf, _p + 2, buffer_u8) < 6, "and its colours");
    check(device_camera_read_rgba(cam, buf, 64, false) == DeviceCameraError.InvalidArgument, "a buffer that is too small");
    scan = undefined;
    check(device_camera_scan_buffer(buf, 16, 1280, 720, DeviceCameraCode.Any, function(_r) { scan = _r; scans++; }) == DeviceCameraError.Ok, "scan_buffer");
}, function() { return !is_undefined(scan); }, 40);

step("codes in a buffer", function()
{
    check(!is_undefined(scan) && scan.success && array_length(scan.codes) == 2, "it finds two codes" + (is_undefined(scan) ? "" : ": " + scan.message));
    if (!is_undefined(scan))
    {
        var _q = code_of(scan, DeviceCameraCode.QR), _e = code_of(scan, DeviceCameraCode.EAN13);
        check(!is_undefined(_q) && _q.text == "https://example.com/gmcamera", "the QR code's text");
        check(!is_undefined(_e) && _e.text == "4006381333931", "the EAN-13's text");
        check(!is_undefined(_q) && array_length(_q.corners) == 8 && _q.corners[0] < 0.3 && _q.corners[1] > 0.5, "the QR code is bottom left");
    }
    buffer_delete(buf);
    buf = -1;
    scan = undefined;
    scans = 0;
    device_camera_set_mirror(cam, DeviceCameraMirror.Auto);
    check(device_camera_scan_start(cam, undefined, function(_r) { scan = _r; scans++; }) == DeviceCameraError.Ok, "scan_start");
}, function() { return !is_undefined(scan) && array_length(scan.codes) == 2; }, 30);

step("codes in the live picture", function()
{
    check(!is_undefined(scan) && scan.success && scan.camera == cam, "the camera's scan answers");
    var _q = is_undefined(scan) ? undefined : code_of(scan, DeviceCameraCode.QR);
    check(!is_undefined(_q) && _q.text == "https://example.com/gmcamera", "the QR code");
    check(!is_undefined(_q) && min(_q.corners[0], _q.corners[2]) > 0.7 && _q.corners[1] > 0.5, "bottom right in the mirrored picture");
    mark = scans;
    step_mark = current_time;
}, function() { return current_time > step_mark + 1000; });
step("a still picture", function()
{
    check(scans <= mark + 1, "no more calls while the codes stay (" + string(scans) + ")");
    var _o = new DeviceCameraScanOptions();
    _o.formats = DeviceCameraCode.EAN13;
    _o.follow = true;
    _o.interval_ms = 60;
    scans = 0;
    check(device_camera_scan_start(cam, _o, function(_r) { scan = _r; scans++; }) == DeviceCameraError.Ok, "scan_start again with follow");
}, function() { return scans >= 3; }, 30);
step("follow", function()
{
    check(scans >= 3 && array_length(scan.codes) == 1 && scan.codes[0].format == DeviceCameraCode.EAN13, "follow calls every look, only for EAN-13");
    var _o = new DeviceCameraScanOptions();
    _o.region_x = 0.5; _o.region_w = 0.8;
    check(device_camera_scan_start(cam, _o, function(_r) { }) == DeviceCameraError.InvalidArgument, "a region outside the picture");
    check(device_camera_scan_stop(cam) == DeviceCameraError.Ok, "scan_stop");
});

// ---------------------------------------------------------------------------------------------------------------------
step("controls", function()
{
    var _c = device_camera_get_controls(cam);
    check(!is_undefined(_c) && _c.has_torch && !_c.torch && _c.zoom_max == 4 && _c.exposure_min == -2 && _c.has_focus_point, "what it can do");
    check(device_camera_set_torch(cam, true) == DeviceCameraError.Ok && device_camera_get_controls(cam).torch, "torch");
    check(device_camera_set_zoom(cam, 99) == DeviceCameraError.Ok && device_camera_get_controls(cam).zoom == 4, "zoom is kept in its range");
    check(device_camera_set_exposure(cam, -1) == DeviceCameraError.Ok && device_camera_get_controls(cam).exposure == -1, "exposure");
    check(device_camera_set_focus_point(cam, 0.2, 0.8) == DeviceCameraError.Ok, "focus point");
    check(device_camera_set_focus_point(cam, 2, 0.8) == DeviceCameraError.InvalidArgument, "outside the picture");
    check(device_camera_set_focus_mode(cam, DeviceCameraFocusMode.Locked) == DeviceCameraError.Ok && device_camera_get_controls(cam).focus_mode == DeviceCameraFocusMode.Locked, "focus lock");
});

step("turning by hand", function()
{
    device_camera_set_mirror(cam, DeviceCameraMirror.Off);
    check(device_camera_set_rotation(cam, 45) == DeviceCameraError.InvalidArgument, "45 degrees is refused");
    check(device_camera_set_rotation(cam, 90) == DeviceCameraError.Ok && device_camera_get_width(cam) == 720 && device_camera_get_height(cam) == 1280, "90 degrees swaps the sides");
    device_camera_update(cam);
    var _s = device_camera_get_surface(cam);
    // clockwise: the bars run from top to bottom, and the picture's top is on the right
    check(surface_get_width(_s) == 720 && near(at(_s, 0.88, 0.06), 255, 255, 255) && near(at(_s, 0.88, 0.19), 255, 255, 0) && near(at(_s, 0.88, 0.81), 0, 0, 255), "clockwise");
    device_camera_set_rotation(cam, -1);
    device_camera_update(cam);
    check_picture(device_camera_get_surface(cam), false, "-1 is upright again");
});

// ---------------------------------------------------------------------------------------------------------------------
step("a photo", function()
{
    if (file_exists("gmcamera_autotest_photo.jpg")) file_delete("gmcamera_autotest_photo.jpg");
    photo = undefined;
    check(device_camera_take_photo(cam, "gmcamera_autotest_photo.jpg", undefined, function(_p) { photo = _p; }) == DeviceCameraError.Ok, "take_photo");
    var _second = { photo: undefined };
    check(device_camera_take_photo(cam, "gmcamera_autotest_photo2.jpg", undefined, method(_second, function(_p) { photo = _p; })) == DeviceCameraError.Busy, "a second one at once is Busy");
}, function() { return !is_undefined(photo); });
step("the photo's file", function()
{
    check(!is_undefined(photo) && photo.success && photo.width == 1280 && photo.height == 720 && photo.path == "gmcamera_autotest_photo.jpg" && photo.camera == cam,
        "1280 x 720" + (is_undefined(photo) ? "" : ", " + string(photo.size) + " bytes " + photo.message));
    check(file_exists("gmcamera_autotest_photo.jpg"), "the file is there");
    if (file_exists("gmcamera_autotest_photo.jpg"))
    {
        var _b = buffer_load("gmcamera_autotest_photo.jpg");
        check(buffer_get_size(_b) == photo.size && buffer_peek(_b, 0, buffer_u8) == $FF && buffer_peek(_b, 1, buffer_u8) == $D8, "it is a JPEG");
        buffer_delete(_b);
        if (!web)
        {
            var _spr = sprite_add("gmcamera_autotest_photo.jpg", 1, false, false, 0, 0);
            check(_spr >= 0 && sprite_get_width(_spr) == 1280, "sprite_add loads it");
            var _s = surface_create(1280, 720);
            surface_set_target(_s); draw_clear(c_black); draw_sprite(_spr, 0, 0, 0); surface_reset_target();
            check_picture(_s, false, "its colours");
            surface_free(_s);
            sprite_delete(_spr);
        }
    }
    var _o = new DeviceCameraPhotoOptions();
    _o.from_video = true;
    photo = undefined;
    device_camera_take_photo(cam, "gmcamera_autotest/shot.png", _o, function(_p) { photo = _p; });
}, function() { return !is_undefined(photo); });
step("a PNG in a folder", function()
{
    check(!is_undefined(photo) && photo.success && file_exists("gmcamera_autotest/shot.png"), "saved" + (is_undefined(photo) ? "" : " " + photo.message));
    photo = undefined;
    check(device_camera_take_photo(cam, "shot.bmp", undefined, function(_p) { photo = _p; }) == DeviceCameraError.InvalidArgument, "only .jpg and .png");
}, function() { return !is_undefined(photo); });

// ---------------------------------------------------------------------------------------------------------------------
step("more cameras at once", function()
{
    check(!is_undefined(photo) && !photo.success && photo.error == DeviceCameraError.InvalidArgument, "the refused photo called back");
    cam_b = device_camera_open("test:1", options(640, 480, 30), on_event);
    var _o = options(320, 240, 60);
    _o.rgba = true;
    _o.mirror = DeviceCameraMirror.On;
    cam_c = device_camera_open("test:2", _o, on_event);
    check(cam_b > 0 && cam_c > 0 && device_camera_get_open_count() == 3, "three are open");
    var _d = device_camera_open("test:3", undefined, on_event);
    mark = _d;
}, function()
{
    device_camera_update(cam);
    return device_camera_update(cam_b) && device_camera_update(cam_c) && !is_undefined(event_of(mark, DeviceCameraEventType.Failed));
});
step("their pictures", function()
{
    check(device_camera_get_width(cam_b) == 480 && device_camera_get_height(cam_b) == 640, "the back one stands upright: 480 x 640");
    check(!bool(device_camera_is_mirrored(cam_b)), "and is not mirrored");
    check_picture(device_camera_get_surface(cam_b), false, "the back one's colours");
    check_picture(device_camera_get_surface(cam_c), true, "the external one's colours, mirrored by the options");
    var _e = event_of(mark, DeviceCameraEventType.Failed);
    check(!is_undefined(_e) && _e.error == DeviceCameraError.InUse && device_camera_get_state(mark) == DeviceCameraState.Failed, "a camera another program has is InUse");
    check(device_camera_free(mark) == DeviceCameraError.Ok, "and can be closed");
    check(device_camera_set_torch(cam_c, true) == DeviceCameraError.Unsupported && device_camera_set_zoom(cam_c, 2) == DeviceCameraError.Unsupported, "controls it doesn't have");
    watched = [];
    check(device_camera_test_set_plugged(2, false) == DeviceCameraError.Ok, "pull the external one out");
}, function() { return !is_undefined(event_of(cam_c, DeviceCameraEventType.Disconnected)) && watched_has(DeviceCameraEventType.DeviceRemoved, "test:2"); });

step("unplugged", function()
{
    check(!is_undefined(event_of(cam_c, DeviceCameraEventType.Disconnected)), "the open camera got Disconnected");
    check(watched_has(DeviceCameraEventType.DeviceRemoved, "test:2"), "the watch got DeviceRemoved");
    check(device_camera_get_state(cam_c) == DeviceCameraState.Failed, "its state");
    check(surface_exists(device_camera_get_surface(cam_c)), "the last picture stays");
    device_camera_free(cam_c);
    device_camera_test_set_plugged(2, true);
}, function() { return watched_has(DeviceCameraEventType.DeviceAdded, "test:2"); });
step("plugged in", function()
{
    check(watched_has(DeviceCameraEventType.DeviceAdded, "test:2"), "the watch got DeviceAdded");
    cam_c = device_camera_open("test:2", undefined, on_event);
}, function() { return device_camera_update(cam_c); });
step("again", function()
{
    check(device_camera_get_frame_id(cam_c) > 0 && !bool(device_camera_is_mirrored(cam_c)), "it opens again");
    check(device_camera_free(cam_c) == DeviceCameraError.Ok && device_camera_free(cam_b) == DeviceCameraError.Ok, "free");
    check(device_camera_get_open_count() == 1, "one left");
});

// ---------------------------------------------------------------------------------------------------------------------
step("shutdown", function()
{
    photo = undefined;
    device_camera_take_photo(cam, "gmcamera_autotest_photo3.jpg", undefined, function(_p) { photo = _p; });
    device_camera_shutdown();
    check(device_camera_get_open_count() == 0 && device_camera_get_state(cam) == DeviceCameraState.Closed, "shutdown closes everything");
    device_camera_free(cam);
}, function() { return !is_undefined(photo); });
step("after the shutdown", function()
{
    check(!is_undefined(photo) && (photo.success || photo.error == DeviceCameraError.Cancelled), "the photo that was running still answered");
    cam = device_camera_open("test:0", options(1280, 720, 60), on_event);
    check(cam > 0, "it works again");
}, function() { return device_camera_update(cam); });
step("sixty a second", function() { mark = device_camera_get_frame_id(cam); step_mark = current_time; worst = 0; spent = 0; updates = 0; game_steps = 0; },
    function()
    {
        var _t = get_timer();
        game_steps++;
        if (device_camera_update(cam)) { updates++; _t = get_timer() - _t; spent += _t; worst = max(worst, _t); }
        return current_time > step_mark + 3000;
    });
step("its cost", function()
{
    var _s = device_camera_get_stats(cam);
    say("INFO  60 fps camera: " + string(_s.fps) + " fps, " + string(updates) + " updates in " + string(game_steps) + " game steps (3 s), " + string(spent / max(1, updates) / 1000) + " ms each, worst " + string(worst / 1000) + " ms");
    // Most steps get a new picture, however slow the machine draws. Not in a browser that draws in software: there the
    // game catches up with several steps at once, and no picture can arrive between them
    check(updates >= 5 && (web || updates > min(game_steps, 180) * 0.5), "new pictures keep coming");
    for (var _i = 0; _i < 10; _i++)
    {
        device_camera_free(cam);
        cam = device_camera_open("test:0", undefined, on_event);
    }
    check(cam > 0 && device_camera_get_open_count() == 1, "opened and closed ten times in a row");
}, function() { return device_camera_update(cam); });
step("close", function()
{
    check(device_camera_get_frame_id(cam) > 0, "the last one runs");
    device_camera_free(cam);
    device_camera_set_test_devices(0);
    check(device_camera_get_open_count() == 0 && variable_struct_names_count(__device_camera_views()) == 0, "nothing is left");
});

// ---------------------------------------------------------------------------------------------------------------------
// The default real camera. Only when asked (see real_wanted); on a phone build (GMCAM_PHONE_REAL) it comes first, so the
// person holding the phone answers the permission question right after the start. "Don't allow" fails these checks and
// the rest still runs. No picture leaves the device: the photo stays in the app's own files, codes are logged without
// their text.
add_real_steps = function()
{
    step("permission", function()
    {
        check(device_camera_request_permission(function(_r) { perm = _r; }) == DeviceCameraError.Ok, "ask for the camera");
    }, function() { return !is_undefined(perm); }, 120); // somebody has to answer
    step("open the default camera", function()
    {
        real_ok = !is_undefined(perm) && perm.success && perm.permission == DeviceCameraPermission.Granted;
        check(real_ok, "granted " + (is_undefined(perm) ? "" : perm.message));
        check(device_camera_get_permission() == DeviceCameraPermission.Granted, "get_permission says so");
        if (!real_ok) { cam = -1; return; }
        cam = device_camera_open("", options(640, 480, 30), on_event);
        check(cam > 0, "open the default camera");
        preview_cam = cam;
    }, function() { return !real_ok || (device_camera_update(cam) && device_camera_get_frame_id(cam) > 10); }, 20);
    step("its frames for 3 s", function() { mark = real_ok ? device_camera_get_frame_id(cam) : 0; step_mark = current_time; updates = 0; },
        function() { if (real_ok && device_camera_update(cam)) updates++; return current_time > step_mark + 3000; });
    step("the default camera", function()
    {
        if (!real_ok) { say("INFO  no camera: permission refused"); return; }
        var _d = device_camera_get_device(cam), _st = device_camera_get_stats(cam), _frames = device_camera_get_frame_id(cam) - mark;
        var _w = device_camera_get_width(cam), _h = device_camera_get_height(cam);
        say("INFO  \"" + (is_undefined(_d) ? "?" : _d.name) + "\" facing " + (is_undefined(_d) ? "?" : string(_d.facing)) + ", " + string(_w) + " x " + string(_h)
            + ", " + string(_frames) + " frames in 3 s, stats " + string(_st.fps) + " fps, " + string(updates) + " uploads");
        check(_frames >= 15, "frames keep coming (at least 5 a second)");
        var _phone = os_type == os_ios || os_type == os_android;
        check((_w == 640 && _h == 480) || (_phone && _w == 480 && _h == 640), "640 x 480, or upright on a phone");
        var _s = device_camera_get_surface(cam), _c = surface_exists(_s) ? at(_s, 0.5, 0.6) : 0;
        if (_phone && surface_exists(_s) && _c == 0) say("INFO  the picture is black: does the phone lie on its back camera?");
        else check(surface_exists(_s) && _c != 0, "a picture");   // its colour is not logged
        if (GMCAM_PHONE_REAL)
        {
            say("INFO  point the camera at a QR code for up to 45 s (not counted if none)");
            scan = undefined;
            check(device_camera_scan_start(cam, undefined, function(_r) { if (_r.success && array_length(_r.codes) > 0) scan = _r; }) == DeviceCameraError.Ok, "scan_start");
        }
    }, function() { if (real_ok) device_camera_update(cam); return !GMCAM_PHONE_REAL || !real_ok || !is_undefined(scan) || current_time - step_time > 45000; }, 50);   // the code is optional: the wait itself never fails
    step("a code, and a photo", function()
    {
        if (!real_ok) return;
        if (GMCAM_PHONE_REAL)
        {
            device_camera_scan_stop(cam);
            if (is_undefined(scan)) say("INFO  no code was seen (not counted)");
            else
            {
                var _q = scan.codes[0];
                say("INFO  read a code: format " + string(_q.format) + ", " + string(string_length(_q.text)) + " characters"
                    + (_q.text == "https://example.com/gmcamera" ? ", the demo's test code" : ""));
                check(string_length(_q.text) > 0, "the code has text");
            }
        }
        photo = undefined;
        device_camera_take_photo(cam, "gmcamera_autotest_real.jpg", undefined, function(_p) { photo = _p; });
    }, function() { return !real_ok || !is_undefined(photo); }, 30);
    step("its photo", function()
    {
        if (!real_ok) return;
        check(!is_undefined(photo) && photo.success && photo.size > 1000, "a photo " + (is_undefined(photo) ? "" : string(photo.width) + " x " + string(photo.height) + " " + photo.message));
        if (file_exists("gmcamera_autotest_real.jpg")) file_delete("gmcamera_autotest_real.jpg");   // nobody needs to see it
        var _list = device_camera_get_devices();
        check(array_length(_list) > 0 && _list[0].name != "", "the list has names now");
        preview_cam = -1;
        check(device_camera_free(cam) == DeviceCameraError.Ok, "close it");
    });
};
if (real_wanted)
{
    var _n = array_length(steps);
    add_real_steps();
    if (GMCAM_PHONE_REAL)   // first, while the person is still looking at the phone
    {
        var _real = [];
        array_copy(_real, 0, steps, _n, array_length(steps) - _n);
        array_delete(steps, _n, array_length(steps) - _n);
        steps = array_concat(_real, steps);
    }
}
