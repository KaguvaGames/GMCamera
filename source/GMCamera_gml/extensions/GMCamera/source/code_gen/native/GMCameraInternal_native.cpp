// ##### extgen :: Auto-generated file do not edit!! #####

#include "GMCameraInternal_native.h"
#include "GMCameraInternal_exports.h"

using namespace gm_structs;
using namespace gm::wire::codec;

static gm::runtime::DispatchQueue __dispatch_queue;

// Internal function used for fetching dispatched function calls to GML
GMEXPORT double __EXT_NATIVE__GMCamera_invocation_handler(char* __ret_buffer, double __ret_buffer_length)
{
    gm::byteio::BufferWriter __bw{ __ret_buffer, static_cast<size_t>(__ret_buffer_length) };
    return __dispatch_queue.fetch(__bw);
}

static std::queue<gm::wire::GMBuffer> __buffer_queue;

// Internal function used for queueing buffers to native code
GMEXPORT double __EXT_NATIVE__GMCamera_queue_buffer(char* __arg_buffer, double __arg_buffer_length)
{
    gm::wire::GMBuffer __buff{__arg_buffer, static_cast<uint64_t>(__arg_buffer_length)};
    __buffer_queue.push(__buff);

    return 1.0;
}

GMEXPORT char* __EXT_NATIVE__device_camera_get_version()
{
    static std::string __result;
    __result = device_camera_get_version();
    return (char*)__result.c_str();
}

GMEXPORT char* __EXT_NATIVE__device_camera_last_error()
{
    static std::string __result;
    __result = device_camera_last_error();
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__device_camera_is_supported()
{
    auto&& __result = device_camera_is_supported();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_shutdown()
{
    device_camera_shutdown();
    return 0;
}

GMEXPORT double __EXT_NATIVE__device_camera_get_open_count()
{
    auto&& __result = device_camera_get_open_count();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_set_test_devices(double count)
{
    auto&& __result = device_camera_set_test_devices(static_cast<std::int32_t>(count));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_test_set_plugged(double index, double plugged)
{
    auto&& __result = device_camera_test_set_plugged(static_cast<std::int32_t>(index), static_cast<bool>(plugged));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_get_permission()
{
    auto&& __result = device_camera_get_permission();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_request_permission(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = device_camera_request_permission(callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_get_devices(char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = device_camera_get_devices();
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: struct DeviceCameraInfo[]
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__device_camera_watch(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = device_camera_watch(callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_unwatch()
{
    auto&& __result = device_camera_unwatch();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_open(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: device_id, type: String
    std::string_view device_id = gm::wire::codec::readValue<std::string_view>(__br);

    // field: options, type: optional<struct DeviceCameraOptions>
    std::optional<gm_structs::DeviceCameraOptions> options = gm::wire::codec::readOptional<gm_structs::DeviceCameraOptions>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = device_camera_open(device_id, options, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_close(double camera)
{
    auto&& __result = device_camera_close(static_cast<std::int32_t>(camera));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_get_state(double camera)
{
    auto&& __result = device_camera_get_state(static_cast<std::int32_t>(camera));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_get_device(double camera, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = device_camera_get_device(static_cast<std::int32_t>(camera));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: optional<struct DeviceCameraInfo>
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__device_camera_set_paused(double camera, double paused)
{
    auto&& __result = device_camera_set_paused(static_cast<std::int32_t>(camera), static_cast<bool>(paused));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_get_stats(double camera, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = device_camera_get_stats(static_cast<std::int32_t>(camera));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: optional<struct DeviceCameraStats>
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__device_camera_get_frame_id(double camera)
{
    auto&& __result = device_camera_get_frame_id(static_cast<std::int32_t>(camera));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_get_width(double camera)
{
    auto&& __result = device_camera_get_width(static_cast<std::int32_t>(camera));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_get_height(double camera)
{
    auto&& __result = device_camera_get_height(static_cast<std::int32_t>(camera));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_set_mirror(double camera, double mode)
{
    auto&& __result = device_camera_set_mirror(static_cast<std::int32_t>(camera), static_cast<std::int32_t>(mode));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_is_mirrored(double camera)
{
    auto&& __result = device_camera_is_mirrored(static_cast<std::int32_t>(camera));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_set_rotation(double camera, double degrees)
{
    auto&& __result = device_camera_set_rotation(static_cast<std::int32_t>(camera), static_cast<std::int32_t>(degrees));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_read_rgba(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: camera, type: Int32
    std::int32_t camera = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Int32
    std::int32_t offset = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: mirrored, type: Bool
    bool mirrored = gm::wire::codec::readValue<bool>(__br);

    auto&& __result = device_camera_read_rgba(camera, buffer, offset, mirrored);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____device_camera_fetch(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: camera, type: Int32
    std::int32_t camera = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: after_id, type: Float64
    double after_id = gm::wire::codec::readValue<double>(__br);

    // field: as_rgba, type: Bool
    bool as_rgba = gm::wire::codec::readValue<bool>(__br);

    auto&& __result = __device_camera_fetch(camera, buffer, after_id, as_rgba);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____device_camera_web(double camera, double what)
{
    auto&& __result = __device_camera_web(static_cast<std::int32_t>(camera), static_cast<std::int32_t>(what));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_get_controls(double camera, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = device_camera_get_controls(static_cast<std::int32_t>(camera));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: optional<struct DeviceCameraControls>
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__device_camera_set_torch(double camera, double on)
{
    auto&& __result = device_camera_set_torch(static_cast<std::int32_t>(camera), static_cast<bool>(on));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_set_zoom(double camera, double zoom)
{
    auto&& __result = device_camera_set_zoom(static_cast<std::int32_t>(camera), static_cast<double>(zoom));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_set_exposure(double camera, double ev)
{
    auto&& __result = device_camera_set_exposure(static_cast<std::int32_t>(camera), static_cast<double>(ev));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_set_focus_point(double camera, double x, double y)
{
    auto&& __result = device_camera_set_focus_point(static_cast<std::int32_t>(camera), static_cast<double>(x), static_cast<double>(y));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_set_focus_mode(double camera, double mode)
{
    auto&& __result = device_camera_set_focus_mode(static_cast<std::int32_t>(camera), static_cast<std::int32_t>(mode));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____device_camera_take_photo(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: camera, type: Int32
    std::int32_t camera = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: name, type: String
    std::string_view name = gm::wire::codec::readValue<std::string_view>(__br);

    // field: full_path, type: String
    std::string_view full_path = gm::wire::codec::readValue<std::string_view>(__br);

    // field: options, type: optional<struct DeviceCameraPhotoOptions>
    std::optional<gm_structs::DeviceCameraPhotoOptions> options = gm::wire::codec::readOptional<gm_structs::DeviceCameraPhotoOptions>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = __device_camera_take_photo(camera, name, full_path, options, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE____device_camera_photo_read(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    auto&& __result = __device_camera_photo_read(buffer);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_scan_start(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: camera, type: Int32
    std::int32_t camera = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: options, type: optional<struct DeviceCameraScanOptions>
    std::optional<gm_structs::DeviceCameraScanOptions> options = gm::wire::codec::readOptional<gm_structs::DeviceCameraScanOptions>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = device_camera_scan_start(camera, options, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_scan_stop(double camera)
{
    auto&& __result = device_camera_scan_stop(static_cast<std::int32_t>(camera));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__device_camera_scan_buffer(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Int32
    std::int32_t offset = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: width, type: Int32
    std::int32_t width = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: height, type: Int32
    std::int32_t height = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: formats, type: Int32
    std::int32_t formats = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = device_camera_scan_buffer(buffer, offset, width, height, formats, callback);
    return static_cast<double>(__result);
}

