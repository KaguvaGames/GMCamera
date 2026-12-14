var _gw = display_get_gui_width(), _gh = display_get_gui_height();
draw_set_colour(DC_COL_BG);
draw_rectangle(0, 0, _gw, _gh, false);
dc_header("GMCamera", false);

var _x = 20, _w = min(_gw - 40, 700), _y = 72;
draw_set_colour(DC_COL_TEXT);
draw_text(_x, _y, "Permission: " + dc_permission_name(device_camera_get_permission()) + (device_camera_is_supported() ? "" : "   (cameras can't work here)"));
if (dc_button(_x + _w - 180, _y - 8, 180, 36, "Ask for it"))
{
    device_camera_request_permission(function(_r)
    {
        global.dc_message = "permission: " + dc_permission_name(_r.permission) + " " + _r.message;
        if (instance_exists(obj_dc_menu)) obj_dc_menu.devices = device_camera_get_devices();
    });
}
_y += 48;

// one row per camera: opens the live page with it
var _n = array_length(devices);
if (_n == 0)
{
    draw_set_colour(DC_COL_DIM);
    draw_text(_x, _y + 8, "No camera found. Switch the test cameras on below.");
    _y += 48;
}
for (var _i = 0; _i < min(_n, 7); _i++)
{
    var _d = devices[_i];
    var _label = (_d.name == "" ? "camera " + string(_i + 1) : _d.name) + (_d.facing == DeviceCameraFacing.Unknown ? "" : "   (" + dc_facing_name(_d.facing) + ")");
    if (array_length(_d.formats) > 0) _label += "   " + string(_d.formats[0].width) + " x " + string(_d.formats[0].height);
    if (dc_button(_x, _y, _w, 42, _label))
    {
        global.dc_device = _d.id;
        room_goto(rm_dc_camera);
    }
    _y += 50;
}

_y = max(_y + 10, 430);
var _bw = (_w - 20) / 3;
if (dc_button(_x, _y, _bw, 48, "Test cameras: " + (global.dc_test_cameras > 0 ? "on" : "off"), global.dc_test_cameras > 0))
{
    global.dc_test_cameras = global.dc_test_cameras > 0 ? 0 : 4;
    device_camera_set_test_devices(global.dc_test_cameras);
    devices = device_camera_get_devices();
}
if (dc_button(_x + _bw + 10, _y, _bw, 48, "All at once", false, _n > 0)) room_goto(rm_dc_grid);
if (dc_button(_x + (_bw + 10) * 2, _y, _bw, 48, "Run the checks")) room_goto(rm_dc_tests);
dc_footer();
