var _gw = display_get_gui_width(), _gh = display_get_gui_height();
draw_set_colour(DC_COL_BG);
draw_rectangle(0, 0, _gw, _gh, false);
if (dc_header("All cameras")) { room_goto(rm_dc_menu); exit; }
var _w = (_gw - 30) / 2, _h = (_gh - 56 - 40 - 30) / 2;
for (var _i = 0; _i < array_length(cams); _i++)
{
    var _c = cams[_i], _x = 10 + (_i mod 2) * (_w + 10), _y = 66 + (_i div 2) * (_h + 10);
    draw_set_colour(DC_COL_PANEL);
    draw_rectangle(_x, _y, _x + _w, _y + _h, false);
    device_camera_draw(_c.handle, _x, _y, _w, _h);
    draw_set_colour(_c.note == "" ? DC_COL_TEXT : DC_COL_BAD);
    draw_text(_x + 8, _y + 6, _c.title);
    draw_text(_x + 8, _y + 26, _c.note == "" ? string(device_camera_get_width(_c.handle)) + " x " + string(device_camera_get_height(_c.handle)) : _c.note);
}
dc_footer();
