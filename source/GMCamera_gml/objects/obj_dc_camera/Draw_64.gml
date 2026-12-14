var _gw = display_get_gui_width(), _gh = display_get_gui_height();
draw_set_colour(DC_COL_BG);
draw_rectangle(0, 0, _gw, _gh, false);

// the picture, between the top bar and two rows of buttons
var _px = 0, _py = 56, _pw = _gw, _ph = _gh - 56 - 150;
if (!device_camera_draw(cam, _px, _py, _pw, _ph, fit) || failed != "")
{
    draw_set_halign(fa_center);
    draw_set_colour(failed == "" ? DC_COL_DIM : DC_COL_BAD);
    draw_text(_gw / 2, _py + _ph / 2, failed == "" ? dc_state_name(device_camera_get_state(cam)) + "..." : failed);
    draw_set_halign(fa_left);
}

// a frame around every code
for (var _i = 0; _i < array_length(codes); _i++)
{
    var _c = codes[_i].corners, _tx = _gw, _ty = 0;
    draw_set_colour(DC_COL_ACCENT);
    for (var _k = 0; _k < 4; _k++)
    {
        var _n = (_k + 1) mod 4;
        var _x1 = device_camera_point_x(cam, _c[_k * 2]), _y1 = device_camera_point_y(cam, _c[_k * 2 + 1]);
        draw_line_width(_x1, _y1, device_camera_point_x(cam, _c[_n * 2]), device_camera_point_y(cam, _c[_n * 2 + 1]), 4);
        _tx = min(_tx, _x1);
        _ty = max(_ty, _y1);
    }
    var _label = dc_code_name(codes[_i].format) + "  " + codes[_i].text;
    _tx = clamp(_tx, 4, max(4, _gw - string_width(_label) - 12));
    _ty = min(_ty + 6, _py + _ph - 26);
    draw_set_colour(DC_COL_BG);
    draw_rectangle(_tx - 4, _ty - 2, _tx + string_width(_label) + 6, _ty + 22, false);
    draw_set_colour(DC_COL_ACCENT);
    draw_text(_tx, _ty, _label);
}
if (sprite_exists(photo_sprite))
{
    var _k2 = 180 / sprite_get_width(photo_sprite);
    draw_sprite_ext(photo_sprite, 0, _gw - 190, _py + 10, _k2, _k2, 0, c_white, 1);
}

// a tap on the picture focuses there
if (!is_undefined(controls) && controls.has_focus_point && device_mouse_check_button_pressed(0, mb_left))
{
    var _u = (dc_mx() - device_camera_point_x(cam, 0)) / max(1, device_camera_point_x(cam, 1) - device_camera_point_x(cam, 0));
    var _v = (dc_my() - device_camera_point_y(cam, 0)) / max(1, device_camera_point_y(cam, 1) - device_camera_point_y(cam, 0));
    if (point_in_rectangle(dc_mx(), dc_my(), _px, _py, _px + _pw, _py + _ph) && _u >= 0 && _u <= 1 && _v >= 0 && _v <= 1)
    {
        if (device_camera_set_focus_point(cam, _u, _v) == DeviceCameraError.Ok) global.dc_message = "focus at " + string(_u) + ", " + string(_v);
    }
}

var _stats = device_camera_get_stats(cam), _title = "Live";
if (!is_undefined(_stats)) _title += "   " + string(round(_stats.fps)) + " fps";
if (dc_header(_title)) { room_goto(rm_dc_menu); exit; }

// buttons
var _bw = (_gw - 20 - 5 * 8) / 6, _y = _gh - 142, _ready = device_camera_get_frame_id(cam) > 0 && failed == "";
if (dc_button(10, _y, _bw, 46, "Photo", false, _ready)) take_photo();
if (dc_button(10 + (_bw + 8), _y, _bw, 46, "Scan codes", scanning, _ready)) set_scanning(!scanning);
if (dc_button(10 + (_bw + 8) * 2, _y, _bw, 46, "Mirror: " + mirror_names[mirror], false, _ready))
{
    mirror = (mirror + 1) mod 3;
    device_camera_set_mirror(cam, mirror);
}
if (dc_button(10 + (_bw + 8) * 3, _y, _bw, 46, "Fit: " + fit_names[fit])) fit = (fit + 1) mod 3;
var _paused = device_camera_get_state(cam) == DeviceCameraState.Paused;
if (dc_button(10 + (_bw + 8) * 4, _y, _bw, 46, "Pause", _paused, _ready)) device_camera_set_paused(cam, !_paused);
var _torch = !is_undefined(controls) && controls.has_torch;
if (dc_button(10 + (_bw + 8) * 5, _y, _bw, 46, "Torch", _torch && controls.torch, _torch && _ready))
{
    device_camera_set_torch(cam, !controls.torch);
    controls = device_camera_get_controls(cam);
}

_y += 54;
var _zoom = !is_undefined(controls) && controls.zoom_max > controls.zoom_min;
var _ev = !is_undefined(controls) && controls.exposure_max > controls.exposure_min;
if (dc_button(10, _y, _bw, 42, "Zoom -", false, _zoom)) { device_camera_set_zoom(cam, controls.zoom / 1.25); controls = device_camera_get_controls(cam); }
if (dc_button(10 + (_bw + 8), _y, _bw, 42, "Zoom +", false, _zoom)) { device_camera_set_zoom(cam, controls.zoom * 1.25); controls = device_camera_get_controls(cam); }
if (dc_button(10 + (_bw + 8) * 2, _y, _bw, 42, "Darker", false, _ev)) { device_camera_set_exposure(cam, controls.exposure - 0.5); controls = device_camera_get_controls(cam); }
if (dc_button(10 + (_bw + 8) * 3, _y, _bw, 42, "Brighter", false, _ev)) { device_camera_set_exposure(cam, controls.exposure + 0.5); controls = device_camera_get_controls(cam); }
draw_set_colour(DC_COL_DIM);
if (_zoom) draw_text(10 + (_bw + 8) * 4, _y + 12, "zoom " + string(controls.zoom) + "   exposure " + string(controls.exposure));
dc_footer();
