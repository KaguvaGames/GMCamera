dc_fit_gui();
if (!started)
{
    started = true;
    if (GMCAM_AUTOTEST) room_goto(rm_dc_tests);
}
if (tour < 0 || current_time < tour_time) exit;
switch (tour)
{
    case 0:
        global.dc_test_cameras = 3;
        device_camera_set_test_devices(3);
        global.dc_device = "test:0";
        room_goto(rm_dc_camera);
        break;
    case 1:
        if (instance_exists(obj_dc_camera)) obj_dc_camera.set_scanning(true);
        break;
    case 2: show_debug_message("GMCAM: SHOT live"); if (os_browser == browser_not_a_browser) screen_save("gmcamera_autotest_live.png"); break;
    case 3: room_goto(rm_dc_grid); break;
    case 4: show_debug_message("GMCAM: SHOT grid"); if (os_browser == browser_not_a_browser) screen_save("gmcamera_autotest_grid.png"); break;
    case 5: if (os_browser == browser_not_a_browser) game_end(0); tour = -2; break;
}
tour++;
tour_time = current_time + 1500;
