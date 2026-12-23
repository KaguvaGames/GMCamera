var _gw = display_get_gui_width(), _gh = display_get_gui_height();
draw_set_colour(DC_COL_BG);
draw_rectangle(0, 0, _gw, _gh, false);
if (preview_cam > 0) device_camera_draw(preview_cam, 0, 60, _gw, _gh - 60, DeviceCameraFit.Contain);   // so the person can aim it
if (dc_header("Checks: " + string(passed) + " passed, " + string(failed) + " failed")) { room_goto(rm_dc_menu); exit; }
var _rows = (_gh - 80) div 20, _from = max(0, array_length(log_lines) - _rows);
for (var _i = _from; _i < array_length(log_lines); _i++)
{
    var _l = log_lines[_i];
    draw_set_colour(string_pos("FAIL", _l) == 1 ? DC_COL_BAD : (string_pos("ok", _l) == 1 ? DC_COL_TEXT : DC_COL_DIM));
    draw_text(16, 66 + (_i - _from) * 20, _l);
}
