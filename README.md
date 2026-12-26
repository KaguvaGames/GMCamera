# GMCamera

Real-time camera capture for GameMaker: the live picture on a surface or drawn directly, several cameras, photos, QR
codes and barcodes, torch, zoom, exposure and focus. One API on Windows, macOS, Linux, Android, iOS and HTML5.

Functions start with **`device_camera_`**: GameMaker's own `camera_*` functions are its view cameras.

| Platform | Camera | State |
|---|---|---|
| Windows x64 | SDL 3 (Media Foundation) | autotest **110 of 110** (test cameras) |
| macOS (arm64 + x86_64) | SDL 3 (AVFoundation) | autotest **110 of 110** (test cameras) |
| HTML5 | getUserMedia | autotest **117 of 117** in headless Edge (test cameras, and Edge's made-up camera through `getUserMedia`). Not tried in Chrome, Safari or Firefox, or on a phone |
| iOS | AVFoundation | **real iPhone 13:** autotest 118/0 with its real camera (2026-12-13); a person looked at the live picture: right |
| Android 6+ (arm64, armv7, x86_64) | CameraX 1.5.3 | **real Pixel 9** (2026-12-22): the person allowed the camera; back camera 640 x 480 at about 24-30 fps, 4080 x 3072 photo, then the test-camera checks (121 passed; the one failure was the test's own optional QR wait, fixed since). No QR code was held up, so reading a code with a real camera is untried. Never run on an emulator or older Android |
| Linux x64 | SDL 3 (V4L2) | autotest **119 of 119** on Ubuntu 24.04 (test cameras, and the kernel's made-up V4L2 webcam, `vivid`). Built on Ubuntu 22.04 |

[TESTING.md](TESTING.md) says what each check covers and what still needs a person with a camera.

## When to use it

**A good choice for:**

- The live camera picture inside your game, for selfies, photo games or a background, on six platforms.
- Scanning QR codes and barcodes, though no code has been read with a real phone camera in our tests yet.

**Better with something else:**

- Showing a QR code instead of reading one: use GMQRCode, which needs no camera and no permission.
- Only the phone's light: use GMTorch, which opens no camera picture and asks no permission on iPhone or Android.
- Torch, zoom, exposure or focus on a computer: they work only on phones and in some browsers.

## Quick start

```gml
// Create
cam = device_camera_open("", undefined, function(_e)      // "" = the first camera (phones: the back one)
{
    if (_e.type == DeviceCameraEventType.Failed) show_debug_message("no camera: " + _e.message);
});

// Step: uploads the newest frame to the graphics card, only when there is a new one
device_camera_update(cam);

// Draw: upright, and mirrored for a front camera
device_camera_draw(cam, 0, 0, room_width, room_height, DeviceCameraFit.Cover);

// Clean Up
device_camera_free(cam);
```

The player is asked for permission by `device_camera_open`. To ask at a better moment, call
`device_camera_request_permission(callback)` first. Nothing to test with? `device_camera_set_test_devices(3)` adds
made-up cameras `"test:0"` ... with a moving test picture, on every platform.

Scanning a QR code:

```gml
var _o = new DeviceCameraScanOptions();
_o.formats = DeviceCameraCode.QR;
device_camera_scan_start(cam, _o, function(_scan)
{
    if (array_length(_scan.codes) > 0) show_debug_message(_scan.codes[0].text);
});
```

A photo:

```gml
device_camera_take_photo(cam, "photos/me.jpg", undefined, function(_p)
{
    if (_p.success) spr = sprite_add(_p.path, 1, false, false, 0, 0);
    else show_debug_message(_p.message);
});
```

## How it works

- The camera runs on its own thread and **only the newest frame is kept**. A slow game skips frames; it never lags
  behind the camera.
- Events (opened, failed, unplugged, interrupted, codes, photos) come through callbacks on the game's thread at the
  start of a later frame. **There is never a callback per frame**: `device_camera_update` returns true when the picture
  changed.
- The camera's own YUV goes to the graphics card as it is and `shd_device_camera` turns it into RGB while drawing: a
  720p frame is 1.4 MB instead of 3.7 MB. Where that isn't possible it is RGBA, by itself.
- Photos and codes are handled on other threads.

## API

### Picture (`scripts/GMCamera_tools`)

| Function | What it does |
|---|---|
| `device_camera_update(cam)` | takes the newest frame; true when the picture changed. Once a step |
| `device_camera_draw(cam, x, y, w, h, [fit])` | draws it upright. `DeviceCameraFit`: `Contain` (default), `Cover`, `Stretch`. Uses `draw_get_alpha()`. false: no picture yet |
| `device_camera_get_surface(cam)` | the picture as a normal upright RGBA surface, for your own shaders. Don't free it; ask again every time |
| `device_camera_point_x(cam, u)`, `device_camera_point_y(cam, v)` | where a point of the picture (0-1) was drawn last: for `corners` |
| `device_camera_free(cam)` | closes the camera and frees its surfaces and buffer |
| `device_camera_get_width(cam)`, `_get_height(cam)` | the upright picture's size |
| `device_camera_get_frame_id(cam)` | the newest frame's number |
| `device_camera_read_rgba(cam, buffer, offset, mirrored)` | the newest frame as RGBA bytes, for code that reads pixels |
| `device_camera_set_mirror(cam, mode)`, `_is_mirrored(cam)` | `DeviceCameraMirror`: `Auto` (front cameras only), `Off`, `On` |
| `device_camera_set_rotation(cam, degrees)` | turns it by hand: 0, 90, 180, 270 clockwise; -1 = by itself |

### Cameras

| Function | What it does |
|---|---|
| `device_camera_get_devices()` | array of `DeviceCameraInfo`: `id`, `name`, `facing`, `formats` (`width`, `height`, `fps_min`, `fps_max`, `pixel`), `has_torch` |
| `device_camera_open(id, options, callback)` | a handle > 0, or a negative `DeviceCameraError`. `options` (`DeviceCameraOptions` or undefined): `width`, `height`, `fps`, `facing`, `mirror`, `rgba` |
| `device_camera_close(cam)` | use `device_camera_free` when you used the picture functions |
| `device_camera_get_state(cam)` | `DeviceCameraState`: `Closed`, `Opening`, `Running`, `Paused`, `Interrupted`, `Failed` |
| `device_camera_get_device(cam)`, `_get_stats(cam)` | which camera it is; frames captured, delivered, skipped, and the frame rate |
| `device_camera_set_paused(cam, paused)` | the last picture stays |
| `device_camera_watch(callback)`, `_unwatch()` | `DeviceAdded` / `DeviceRemoved` when a camera is plugged in or out |
| `device_camera_get_permission()`, `_request_permission(callback)` | `DeviceCameraPermission`: `NotDetermined`, `Denied`, `Restricted`, `Granted` |

`DeviceCameraEvent`: `type` (`Opened`, `Failed`, `Disconnected`, `Interrupted`, `Resumed`, `DeviceAdded`,
`DeviceRemoved`), `camera`, `error`, `message`, `width`, `height`, `fps`, `device`.

### Controls, photos, codes

| Function | What it does |
|---|---|
| `device_camera_get_controls(cam)` | `DeviceCameraControls`: what it can do and its values now |
| `device_camera_set_torch(cam, on)`, `_set_zoom(cam, zoom)`, `_set_exposure(cam, ev)` | zoom and exposure are kept in the camera's range |
| `device_camera_set_focus_point(cam, x, y)`, `_set_focus_mode(cam, mode)` | x, y: 0-1 in the picture as shown |
| `device_camera_take_photo(cam, path, options, callback)` | .jpg or .png. `DeviceCameraPhotoOptions`: `quality`, `flash`, `from_video`, `mirrored`. The callback gets one `DeviceCameraPhoto` |
| `device_camera_scan_start(cam, options, callback)`, `_scan_stop(cam)` | `DeviceCameraScanOptions`: `formats`, `interval_ms`, `region_x/y/w/h`, `thorough`, `follow`. The callback gets a `DeviceCameraScan` when the codes in the picture change (`follow`: on every look) |
| `device_camera_scan_buffer(buffer, offset, width, height, formats, callback)` | codes in an RGBA picture |

Codes: QR, Micro QR, Data Matrix, Aztec, PDF417, EAN-13, EAN-8, UPC-A, UPC-E, Code 128, Code 39, Code 93, Codabar, ITF.

### General

`device_camera_get_version()`, `device_camera_last_error()` (why the last call failed), `device_camera_is_supported()`,
`device_camera_shutdown()` (also runs at game end), `device_camera_get_open_count()`,
`device_camera_set_test_devices(count)`, `device_camera_test_set_plugged(index, plugged)`.

`DeviceCameraError`: `Ok` 0, `InvalidHandle`, `InvalidArgument`, `NotFound`, `PermissionDenied`, `InUse`, `OpenFailed`,
`Disconnected`, `Unsupported`, `Busy`, `NotReady`, `IoFailed`, `Cancelled`, `Failed` (-1 to -13).

The comments in [spec.gmidl](source/GMCamera_gml/extensions/GMCamera/source/spec.gmidl) describe every function and field.

## Platform notes

| | Windows, macOS, Linux | Android | iOS | HTML5 |
|---|---|---|---|---|
| Torch, zoom, exposure, focus | no (`Unsupported`) | what the camera has | what the camera has | what the browser gives (Chrome on Android: most; others: little) |
| Photo | the live picture | the camera's full size; the live picture while two cameras are open | full size | full size where the browser has `ImageCapture` |
| Cameras at once | as many as the USB bus carries | 1; 2 where the phone allows front and back | 1; 2 or more where `AVCaptureMultiCam` works | what the browser allows |
| Codes | ZXing-C++ | ZXing-C++ | ZXing-C++ | the browser's `BarcodeDetector`, else ZXing as WebAssembly |

- **Windows:** "Let desktop apps access your camera" in the privacy settings must be on.
- **macOS:** the game's Info.plist needs `NSCameraUsageDescription`, and a sandboxed or hardened game the camera
  entitlement. GameMaker's own runner (games started from the IDE with VM) has no such text, so macOS would stop it:
  GMCamera answers `Restricted` there. Use the test cameras in the IDE, or a packaged game with the text added.
  That runner also has no one and two byte surfaces, so frames go up as RGBA there (0.8 ms for a 720p frame on the test Mac; the Windows PC took 0.3 to 1.0 ms the normal way).
- **Linux:** V4L2 cameras (`/dev/video*`); there is nothing to ask the player. The person at the desktop may normally read
  them; elsewhere the user must be in the `video` group.
- **iOS:** the extension's options hold the text iOS shows the player (`iOS: camera text`). Change it: App Review reads it.
- **Android:** the extension adds the permission and CameraX. The game needs a minimum SDK of 23 or more.
- **HTML5:** only on https pages and localhost. In an iframe the page around it must say `allow="camera"`. Names and the
  full list come after permission. Photos go to the browser's storage for the page (about 5 MB in all).
  `gmcamera_zxing_reader.js` and `.wasm` (included files, HTML5 only, 1 MB) are fetched only when the browser has no
  `BarcodeDetector` for the codes you ask for. Remove them if you don't scan.
- USB webcams on computers count as `External` when the system doesn't say they face the player, so they are not
  mirrored by themselves. For a selfie view pass `mirror = DeviceCameraMirror.On`.

## For other extensions

[docs/FRAME_HANDOFF.md](docs/FRAME_HANDOFF.md): a small C interface (and `window.GMCameraFrames` in browsers) to read the
newest frame without a copy, from any thread, and to publish frames as a camera of your own.

## Demo

`source/GMCamera_gml/GMCamera.yyp`: the list of cameras, a live page with every control, codes framed in the picture,
photos, all cameras at once, and the checks. "Test cameras" adds the made-up ones.

## Building

Generated with [extgen](https://github.com/YoYoGames/GM-ExtensionGenerator) from `spec.gmidl`
(`tools/mac/extgen.sh`, which then runs `tools/sync_yy.py`: extension options, injections, the HTML5 file and the fixes
extgen's HTML5 output needs). Hand written: `src/core` (frames, threads, colours, scanning, photos), `src/backends`,
`AndroidSource/Java/GMCameraX.java`, `GMCamera.js`, `scripts/GMCamera_tools`, `shaders/shd_device_camera`.

| Target | Script |
|---|---|
| Windows | `tools/windows/build_windows.sh` (or `cmake --preset win-x64-release` in `extensions/GMCamera/source`) |
| macOS | `tools/mac/build_mac.sh` (`macos-release`) |
| iOS | `tools/mac/build_ios.sh` |
| Android | `tools/windows/build_android_libs.sh`; an APK: `tools/android/build_android.ps1` |
| Linux | `tools/linux/build_linux.sh`: preset `linux-clang-x64-release` with GCC as the compiler (`-DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++`): clang 14, Ubuntu 22.04's, can't compile ZXing |

`tools/gen_demo_yy.py` writes the demo project's `.yy` files and `GMCamera.yyp`.

## Support

GMCamera is free, also in games that you sell (see the licence). If it helps your game, you can support Kaguva Games
on Ko-fi: https://ko-fi.com/kaguva. Tips pay for new extensions and test devices. They are never required.

## Licence

GMCamera: free to use, also in games you sell. Your game's credits must say "Uses GMCamera by Kaguva Games". See [LICENSE](LICENSE).
Inside: SDL 3 (zlib), ZXing-C++ (Apache 2.0) with zueci (BSD 3-clause), stb_image_write (public
domain), and for browsers zxing-wasm (MIT). Their texts are in [third_party_licenses](third_party_licenses). A game that
ships GMCamera should carry the ZXing and zxing-wasm notices in its credits or licence screen.
