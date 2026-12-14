/// The demo's persistent controller (first instance of the first room)
global.dc_message = device_camera_get_version() ?? "GMCamera is not loaded on this platform";
global.dc_test_cameras = 0;
global.dc_device = "";      // the camera the live page opens
display_set_gui_size(1280, 720);
started = false;
tour = -1;                  // the autotest's walk through the pages after the checks (screenshots)
tour_time = 0;
