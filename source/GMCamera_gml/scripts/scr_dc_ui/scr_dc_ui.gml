// GMCamera demo: a small immediate-mode UI (Draw GUI only) and the demo's shared helpers.

#macro DC_COL_BG       make_colour_rgb(22, 24, 30)
#macro DC_COL_PANEL    make_colour_rgb(34, 38, 48)
#macro DC_COL_BTN      make_colour_rgb(52, 58, 74)
#macro DC_COL_BTN_HOT  make_colour_rgb(72, 82, 104)
#macro DC_COL_BTN_ON   make_colour_rgb(46, 120, 100)
#macro DC_COL_ACCENT   make_colour_rgb(90, 200, 160)
#macro DC_COL_TEXT     make_colour_rgb(230, 232, 238)
#macro DC_COL_DIM      make_colour_rgb(140, 146, 160)
#macro DC_COL_OK       make_colour_rgb(110, 220, 120)
#macro DC_COL_WARN     make_colour_rgb(250, 200, 90)
#macro DC_COL_BAD      make_colour_rgb(255, 100, 90)

// The Autotest configuration (Igor --config=Autotest) runs the checks at start-up
#macro GMCAM_AUTOTEST false
#macro Autotest:GMCAM_AUTOTEST true
// true only in a phone build for a person holding the phone: the autotest then starts with the real camera
#macro GMCAM_PHONE_REAL false

/// Sizes the GUI layer to the window so the short side is at most 720 units (phones in portrait or landscape,
/// desktop windows, browsers). Call once per step from the app object.
function dc_fit_gui()
{
    var _w = window_get_width(), _h = window_get_height();
    if (os_browser != browser_not_a_browser) { _w = browser_width; _h = browser_height; }
    if (_w <= 0 || _h <= 0) return;
    var _k = max(1, min(_w, _h) / 720);
    var _gw = round(_w / _k), _gh = round(_h / _k);
    if (display_get_gui_width() != _gw || display_get_gui_height() != _gh) display_set_gui_size(_gw, _gh);
    if (os_browser != browser_not_a_browser && (window_get_width() != _w || window_get_height() != _h))
    {
        window_set_size(_w, _h);
        surface_resize(application_surface, _w, _h);
    }
}

/// Mouse / first finger in GUI coordinates
function dc_mx() { return device_mouse_x_to_gui(0); }
function dc_my() { return device_mouse_y_to_gui(0); }

/// A button; returns true on the frame it is released over it
function dc_button(_x, _y, _w, _h, _label, _on = false, _enabled = true)
{
    var _hot = _enabled && point_in_rectangle(dc_mx(), dc_my(), _x, _y, _x + _w, _y + _h);
    var _col = _on ? DC_COL_BTN_ON : (_hot && device_mouse_check_button(0, mb_left) ? DC_COL_BTN_HOT : DC_COL_BTN);
    draw_set_alpha(_enabled ? 1 : 0.4);
    draw_set_colour(_col);
    draw_roundrect_ext(_x, _y, _x + _w, _y + _h, 10, 10, false);
    draw_set_colour(DC_COL_TEXT);
    draw_set_halign(fa_center); draw_set_valign(fa_middle);
    draw_text(_x + _w / 2, _y + _h / 2, _label);
    draw_set_halign(fa_left); draw_set_valign(fa_top);
    draw_set_alpha(1);
    return _hot && device_mouse_check_button_released(0, mb_left);
}

/// The top bar: title on the left, a Back button on the right (except in the menu). Returns true when Back is used
/// (button, Android back key, Escape).
function dc_header(_title, _back = true)
{
    var _gw = display_get_gui_width();
    draw_set_colour(DC_COL_PANEL);
    draw_rectangle(0, 0, _gw, 56, false);
    draw_set_colour(DC_COL_ACCENT);
    draw_set_valign(fa_middle);
    draw_text_transformed(20, 28, _title, 1.4, 1.4, 0);
    draw_set_valign(fa_top);
    if (!_back) return false;
    var _pressed = dc_button(_gw - 130, 8, 120, 40, "Back");
    return _pressed || keyboard_check_released(vk_escape) || keyboard_check_released(vk_backspace);
}

/// The platform's name
function dc_platform()
{
    if (os_browser != browser_not_a_browser) return "HTML5";
    switch (os_type)
    {
        case os_android: return "Android";
        case os_ios: return "iOS";
        case os_windows: return "Windows";
        case os_macosx: return "macOS";
        case os_linux: return "Linux";
    }
    return "other";
}

/// The footer line (last message)
function dc_footer()
{
    var _gh = display_get_gui_height();
    draw_set_colour(DC_COL_DIM);
    draw_text(20, _gh - 30, global.dc_message);
}

function dc_error_name(_e)
{
    static _names = ["Ok", "InvalidHandle", "InvalidArgument", "NotFound", "PermissionDenied", "InUse", "OpenFailed",
                     "Disconnected", "Unsupported", "Busy", "NotReady", "IoFailed", "Cancelled", "Failed"];
    return (_e <= 0 && -_e < array_length(_names)) ? _names[-_e] : string(_e);
}
function dc_state_name(_s)
{
    static _names = ["closed", "opening", "running", "paused", "interrupted", "failed"];
    return _names[clamp(_s, 0, 5)];
}
function dc_facing_name(_f)
{
    static _names = ["", "front", "back", "external"];
    return _names[clamp(_f, 0, 3)];
}
function dc_permission_name(_p)
{
    static _names = ["not asked yet", "denied", "restricted", "granted"];
    return _names[clamp(_p, 0, 3)];
}
function dc_code_name(_f)
{
    switch (_f)
    {
        case DeviceCameraCode.QR: return "QR";
        case DeviceCameraCode.MicroQR: return "Micro QR";
        case DeviceCameraCode.DataMatrix: return "Data Matrix";
        case DeviceCameraCode.Aztec: return "Aztec";
        case DeviceCameraCode.PDF417: return "PDF417";
        case DeviceCameraCode.EAN13: return "EAN-13";
        case DeviceCameraCode.EAN8: return "EAN-8";
        case DeviceCameraCode.UPCA: return "UPC-A";
        case DeviceCameraCode.UPCE: return "UPC-E";
        case DeviceCameraCode.Code128: return "Code 128";
        case DeviceCameraCode.Code39: return "Code 39";
        case DeviceCameraCode.Code93: return "Code 93";
        case DeviceCameraCode.Codabar: return "Codabar";
        case DeviceCameraCode.ITF: return "ITF";
    }
    return "code";
}
