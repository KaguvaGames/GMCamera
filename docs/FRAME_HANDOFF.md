# GMCamera frame hand-off (for GMMediaPipe, GMAR and any other native extension)

Status: **interface version 1, fixed 2026-12-11.** New things are only added at the end of the structs
(`struct_size` says what the other side knows). The "Verified" section says where it has really run.

GMCamera lets another extension read the newest camera frame **natively**: no copy, no GML buffer, from any thread. It
also works the other way: an extension that owns the camera itself (ARKit, ARCore) can publish its frames, and the
game then uses them like any other camera.

- Native (Windows, macOS, Linux, Android, iOS): copy one file,
  [`gmcamera_frame.h`](../source/GMCamera_gml/extensions/GMCamera/source/include/gmcamera_frame.h). Plain C, no linking.
- HTML5: `window.GMCameraFrames` (below).

## Reading frames

```c
#include "gmcamera_frame.h"

const GMCameraFrameAPI* api = gmcamera_find_frame_api();   // NULL: GMCamera is not in the game

// on your worker thread; `camera` is the handle device_camera_open() returned (pass it from GML as a number)
uint64_t last_id = 0;
while (running) {
    GMCameraFrame f; f.struct_size = sizeof(f);
    int32_t r = api->wait_frame(camera, last_id, 100, &f);
    if (r == GMCAMERA_INVALID_CAMERA) break;               // closed
    if (r != GMCAMERA_OK) continue;                        // GMCAMERA_TIMEOUT: none in 100 ms
    last_id = f.id;
    run_model(f.planes, f.strides, f.width, f.height, f.format, f.rotation, f.timestamp_ns);
    api->release(&f);                                      // always, and soon
}
```

Without a worker thread, call `acquire_latest(camera, last_id, &f)` once a step. It answers `GMCAMERA_NO_NEW_FRAME`
when there is nothing new.

### Rules

1. **Only two formats**, whatever the camera delivers: `NV12` (normal) or `RGBA8` (RGB cameras, or the game opened the
   camera with `rgba = true`). Always use `strides`: rows can be padded.
2. **The pixels are as the sensor gives them.** `rotation` is how far to turn the picture clockwise so it stands
   upright. `mirrored` says the game *shows* it flipped (selfie view), applied after the rotation. The pixels
   themselves are never flipped. To draw your results over GMCamera's picture: rotate the points, then flip x if
   `mirrored`.
3. **Always newest first.** A slow reader skips frames, it never gets a queue. `id` counts up by one per captured
   frame, so `f.id - last_id - 1` is how many you skipped.
4. **Release soon.** One camera lends out at most 8 frames at a time (`GMCAMERA_MAX_HELD`, all readers together). More
   gives `GMCAMERA_TOO_MANY_HELD`. Holding frames never stops the camera or the game's picture.
5. Frames stay valid after the camera closes, until you release them.
6. **Frames are shared: read only.**
7. `timestamp_ns` is monotonic. Compare it only with other frames of the same camera.
8. `convert_rgba_upright` gives a ready upright RGBA copy for libraries that want one (it runs on your thread).

### Platform notes

- **iOS:** `native_buffer` is the `CVPixelBufferRef` (bi-planar 4:2:0, IOSurface backed): pass it to Vision, Core ML,
  Metal or MediaPipe without a copy. The test pattern and published sources have none (`NULL`), so always handle `NULL`.
  GMCamera and your extension are static libraries in the same app, so the header finds the symbol with `dlsym`. If your
  build strips it, `extern const GMCameraFrameAPI* gmcamera_get_frame_api(uint32_t);` links directly.
- **Android:** the symbol is in `libGMCamera.so`; use the header from your JNI library. A Java-only extension needs a
  small JNI file, or MediaPipe's C++ / `ByteBufferImageBuilder` fed from one.
- **macOS:** the game opens extensions by full path, so the header searches the loaded images for `libGMCamera.dylib`.
- **Load order:** call `gmcamera_find_frame_api()` when the game first starts your feature, not at library load.

## Publishing frames as a camera (GMAR)

ARKit and ARCore own the camera while they run, so GMCamera can't open it at the same time. Publish instead:

```c
int32_t src = api->source_create("ar", "AR camera", GMCAMERA_FACING_BACK, 1920, 1440, 60);   // device id "ext:ar"
...
GMCameraSourceFrame s = {0}; s.struct_size = sizeof(s);
s.width = w; s.height = h; s.format = GMCAMERA_FORMAT_NV12; s.rotation = 90; s.full_range = 1;
s.planes[0] = y; s.strides[0] = y_stride; s.planes[1] = uv; s.strides[1] = uv_stride;
api->source_push(src, &s);        // copied before it returns; does nothing while the game has not opened "ext:ar"
...
api->source_destroy(src);
```

The game opens it with `device_camera_open("ext:ar", ...)` and gets drawing, surfaces, photos and QR scanning, and
GMMediaPipe can run on it, all unchanged.

## HTML5

`GMCamera.js` sets `window.GMCameraFrames` (look it up when you need it, not at load):

```js
var f = window.GMCameraFrames && GMCameraFrames.latest(camera, lastId);   // null: nothing newer, or not open
if (f) {
    lastId = f.id;
    // f.source is a canvas or video element: give it to MediaPipe, texImage2D or drawImage as it is
    // f.width, f.height, f.rotation, f.mirrored, f.facing, f.timestamp (ms, performance.now() clock)
}
GMCameraFrames.version                                  // 1
GMCameraFrames.openCameras()                            // array of handles
var src = GMCameraFrames.createSource("xr", "XR camera", "back", width, height, fps);   // device id "ext:xr", > 0
GMCameraFrames.pushSource(src, canvasOrVideo, rotation);
GMCameraFrames.destroySource(src);
```

`f.source` is live: use it in the same task, don't keep it. There is nothing to release.

## Verified

2026-12-11:

- **Windows, macOS and Linux:** a separate C program loads the built library, finds the interface with nothing but
  `gmcamera_frame.h` and calls it (`tools/handoff/find_api.c`, `tools/windows/find_api.ps1`).
- **The engine's own test** (Linux and macOS; there also clean under the address and thread sanitizers) covers acquire, wait, release,
  the limit of 8, frames outliving their camera, upright RGBA, and a published source opened as a camera.
- **iOS:** the demo app links for device and simulator, and `gmcamera_get_frame_api` is in its export table, where
  `dlsym` looks. Not run.
- **Android:** the symbol is exported by `libGMCamera.so` for all three ABIs. Not run.
- **HTML5:** `latest`, `openCameras` and `createSource` / `pushSource` / `destroySource` called from the page of a running
  game in headless Edge: right size, flags and colours.
- **Not tried:** another GameMaker extension reading frames inside a running game, on any native platform;
  `native_buffer` with a real iOS camera.

**iOS trap:** an extension whose .yy does not list its own `<Name>.xcframework` in `iosThirdPartyFrameworkEntries` is
left out of the game without any error. `tools/sync_yy.py` writes GMCamera's entry.
