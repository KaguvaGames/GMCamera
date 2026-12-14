if (step_i >= array_length(steps)) exit;
var _s = steps[step_i];
if (!step_started)
{
    step_started = true;
    step_time = current_time;
    say("-- " + _s.name);
    _s.start();
    if (!is_undefined(_s.done)) exit;   // look from the next step on
}
else if (!is_undefined(_s.done) && !_s.done())
{
    if (current_time - step_time < _s.timeout * 1000) exit;
    check(false, "\"" + _s.name + "\" did not finish in " + string(_s.timeout) + " s");
}
step_i++;
step_started = false;
if (step_i < array_length(steps)) exit;

say("RESULT " + (failed == 0 ? "PASSED" : "FAILED") + " passed=" + string(passed) + " failed=" + string(failed));
var _f = file_text_open_write("gmcamera_autotest_log.txt");
for (var _i = 0; _i < array_length(log_lines); _i++) { file_text_write_string(_f, log_lines[_i]); file_text_writeln(_f); }
file_text_close(_f);
if (GMCAM_AUTOTEST) { obj_dc_app.tour = 0; obj_dc_app.tour_time = current_time + 1000; }   // then the pages, for screenshots
