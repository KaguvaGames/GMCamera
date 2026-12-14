// ##### extgen :: Auto-generated file do not edit!! #####

#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
#include <array>
#include <optional>
#include "core/GMExtWire.h"

namespace gm_consts
{
}


namespace gm_enums
{
    enum class DeviceCameraError : std::int32_t
    {
        Ok = 0,
        InvalidHandle = -1,
        InvalidArgument = -2,
        NotFound = -3,
        PermissionDenied = -4,
        InUse = -5,
        OpenFailed = -6,
        Disconnected = -7,
        Unsupported = -8,
        Busy = -9,
        NotReady = -10,
        IoFailed = -11,
        Cancelled = -12,
        Failed = -13
    };

    enum class DeviceCameraPermission : std::int32_t
    {
        NotDetermined = 0,
        Denied = 1,
        Restricted = 2,
        Granted = 3
    };

    enum class DeviceCameraFacing : std::int32_t
    {
        Unknown = 0,
        Front = 1,
        Back = 2,
        External = 3
    };

    enum class DeviceCameraState : std::int32_t
    {
        Closed = 0,
        Opening = 1,
        Running = 2,
        Paused = 3,
        Interrupted = 4,
        Failed = 5
    };

    enum class DeviceCameraEventType : std::int32_t
    {
        Opened = 0,
        Failed = 1,
        Disconnected = 2,
        Interrupted = 3,
        Resumed = 4,
        DeviceAdded = 5,
        DeviceRemoved = 6
    };

    enum class DeviceCameraMirror : std::int32_t
    {
        Auto = 0,
        Off = 1,
        On = 2
    };

    enum class DeviceCameraFocusMode : std::int32_t
    {
        Continuous = 0,
        Locked = 1
    };

    enum class DeviceCameraFlash : std::int32_t
    {
        Off = 0,
        Auto = 1,
        On = 2
    };

    enum class DeviceCameraCode : std::int32_t
    {
        Any = 0,
        QR = 1,
        MicroQR = 2,
        DataMatrix = 4,
        Aztec = 8,
        PDF417 = 16,
        EAN13 = 32,
        EAN8 = 64,
        UPCA = 128,
        UPCE = 256,
        Code128 = 512,
        Code39 = 1024,
        Code93 = 2048,
        Codabar = 4096,
        ITF = 8192
    };

}


namespace gm_structs
{
    struct DeviceCameraFormat;
    struct DeviceCameraOptions;
    struct DeviceCameraControls;
    struct DeviceCameraStats;
    struct DeviceCameraPermissionResult;
    struct DeviceCameraPhotoOptions;
    struct DeviceCameraPhoto;
    struct DeviceCameraScanOptions;
    struct DeviceCameraCodeInfo;
    struct DeviceCameraInfo;
    struct DeviceCameraScan;
    struct DeviceCameraEvent;

    struct DeviceCameraFormat
    {
        std::int32_t width;
        std::int32_t height;
        double fps_min;
        double fps_max;
        std::string pixel;
    };

    struct DeviceCameraOptions
    {
        std::optional<std::int32_t> width;
        std::optional<std::int32_t> height;
        std::optional<double> fps;
        std::optional<gm_enums::DeviceCameraFacing> facing;
        std::optional<gm_enums::DeviceCameraMirror> mirror;
        std::optional<bool> rgba;
    };

    struct DeviceCameraControls
    {
        bool has_torch;
        bool torch;
        double zoom_min;
        double zoom_max;
        double zoom;
        double exposure_min;
        double exposure_max;
        double exposure;
        bool has_focus_point;
        bool has_focus_lock;
        gm_enums::DeviceCameraFocusMode focus_mode;
        bool has_flash;
    };

    struct DeviceCameraStats
    {
        double captured;
        double delivered;
        double skipped;
        double fps;
    };

    struct DeviceCameraPermissionResult
    {
        bool success;
        gm_enums::DeviceCameraPermission permission;
        std::int32_t error;
        std::string message;
    };

    struct DeviceCameraPhotoOptions
    {
        std::optional<std::int32_t> quality;
        std::optional<gm_enums::DeviceCameraFlash> flash;
        std::optional<bool> from_video;
        std::optional<bool> mirrored;
    };

    struct DeviceCameraPhoto
    {
        bool success;
        std::int32_t error;
        std::string message;
        std::int32_t camera;
        std::string path;
        std::int32_t width;
        std::int32_t height;
        std::int32_t size;
    };

    struct DeviceCameraScanOptions
    {
        std::optional<std::int32_t> formats;
        std::optional<std::int32_t> interval_ms;
        std::optional<double> region_x;
        std::optional<double> region_y;
        std::optional<double> region_w;
        std::optional<double> region_h;
        std::optional<bool> thorough;
        std::optional<bool> follow;
    };

    struct DeviceCameraCodeInfo
    {
        std::int32_t format;
        std::string text;
        std::vector<double> corners;
    };

    struct DeviceCameraInfo
    {
        std::string id;
        std::string name;
        gm_enums::DeviceCameraFacing facing;
        std::vector<gm_structs::DeviceCameraFormat> formats;
        bool has_torch;
    };

    struct DeviceCameraScan
    {
        bool success;
        std::int32_t error;
        std::string message;
        std::int32_t camera;
        std::vector<gm_structs::DeviceCameraCodeInfo> codes;
    };

    struct DeviceCameraEvent
    {
        gm_enums::DeviceCameraEventType type;
        std::int32_t camera;
        std::int32_t error;
        std::string message;
        std::int32_t width;
        std::int32_t height;
        double fps;
        std::optional<gm_structs::DeviceCameraInfo> device;
    };

}

namespace gm::wire::codec
{
    template<>
    inline void writeValue<gm_structs::DeviceCameraFormat>(gm::byteio::IByteWriter& _buf, const gm_structs::DeviceCameraFormat& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.width);
        gm::wire::codec::writeValue(_buf, obj.height);
        gm::wire::codec::writeValue(_buf, obj.fps_min);
        gm::wire::codec::writeValue(_buf, obj.fps_max);
        gm::wire::codec::writeValue(_buf, obj.pixel);
    }

    template<>
    inline gm_structs::DeviceCameraFormat readValue<gm_structs::DeviceCameraFormat>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::DeviceCameraFormat obj;
        obj.width = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.height = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.fps_min = gm::wire::codec::readValue<double>(_buf);
        obj.fps_max = gm::wire::codec::readValue<double>(_buf);
        obj.pixel = gm::wire::codec::readValue<std::string>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::DeviceCameraOptions>(gm::byteio::IByteWriter& _buf, const gm_structs::DeviceCameraOptions& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.width);
        gm::wire::codec::writeValue(_buf, obj.height);
        gm::wire::codec::writeValue(_buf, obj.fps);
        gm::wire::codec::writeValue(_buf, obj.facing);
        gm::wire::codec::writeValue(_buf, obj.mirror);
        gm::wire::codec::writeValue(_buf, obj.rgba);
    }

    template<>
    inline gm_structs::DeviceCameraOptions readValue<gm_structs::DeviceCameraOptions>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::DeviceCameraOptions obj;
        obj.width = gm::wire::codec::readOptional<std::int32_t>(_buf);
        obj.height = gm::wire::codec::readOptional<std::int32_t>(_buf);
        obj.fps = gm::wire::codec::readOptional<double>(_buf);
        obj.facing = gm::wire::codec::readOptional<gm_enums::DeviceCameraFacing>(_buf);
        obj.mirror = gm::wire::codec::readOptional<gm_enums::DeviceCameraMirror>(_buf);
        obj.rgba = gm::wire::codec::readOptional<bool>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::DeviceCameraControls>(gm::byteio::IByteWriter& _buf, const gm_structs::DeviceCameraControls& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.has_torch);
        gm::wire::codec::writeValue(_buf, obj.torch);
        gm::wire::codec::writeValue(_buf, obj.zoom_min);
        gm::wire::codec::writeValue(_buf, obj.zoom_max);
        gm::wire::codec::writeValue(_buf, obj.zoom);
        gm::wire::codec::writeValue(_buf, obj.exposure_min);
        gm::wire::codec::writeValue(_buf, obj.exposure_max);
        gm::wire::codec::writeValue(_buf, obj.exposure);
        gm::wire::codec::writeValue(_buf, obj.has_focus_point);
        gm::wire::codec::writeValue(_buf, obj.has_focus_lock);
        gm::wire::codec::writeValue(_buf, obj.focus_mode);
        gm::wire::codec::writeValue(_buf, obj.has_flash);
    }

    template<>
    inline gm_structs::DeviceCameraControls readValue<gm_structs::DeviceCameraControls>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::DeviceCameraControls obj;
        obj.has_torch = gm::wire::codec::readValue<bool>(_buf);
        obj.torch = gm::wire::codec::readValue<bool>(_buf);
        obj.zoom_min = gm::wire::codec::readValue<double>(_buf);
        obj.zoom_max = gm::wire::codec::readValue<double>(_buf);
        obj.zoom = gm::wire::codec::readValue<double>(_buf);
        obj.exposure_min = gm::wire::codec::readValue<double>(_buf);
        obj.exposure_max = gm::wire::codec::readValue<double>(_buf);
        obj.exposure = gm::wire::codec::readValue<double>(_buf);
        obj.has_focus_point = gm::wire::codec::readValue<bool>(_buf);
        obj.has_focus_lock = gm::wire::codec::readValue<bool>(_buf);
        obj.focus_mode = gm::wire::codec::readValue<gm_enums::DeviceCameraFocusMode>(_buf);
        obj.has_flash = gm::wire::codec::readValue<bool>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::DeviceCameraStats>(gm::byteio::IByteWriter& _buf, const gm_structs::DeviceCameraStats& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.captured);
        gm::wire::codec::writeValue(_buf, obj.delivered);
        gm::wire::codec::writeValue(_buf, obj.skipped);
        gm::wire::codec::writeValue(_buf, obj.fps);
    }

    template<>
    inline gm_structs::DeviceCameraStats readValue<gm_structs::DeviceCameraStats>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::DeviceCameraStats obj;
        obj.captured = gm::wire::codec::readValue<double>(_buf);
        obj.delivered = gm::wire::codec::readValue<double>(_buf);
        obj.skipped = gm::wire::codec::readValue<double>(_buf);
        obj.fps = gm::wire::codec::readValue<double>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::DeviceCameraPermissionResult>(gm::byteio::IByteWriter& _buf, const gm_structs::DeviceCameraPermissionResult& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.success);
        gm::wire::codec::writeValue(_buf, obj.permission);
        gm::wire::codec::writeValue(_buf, obj.error);
        gm::wire::codec::writeValue(_buf, obj.message);
    }

    template<>
    inline gm_structs::DeviceCameraPermissionResult readValue<gm_structs::DeviceCameraPermissionResult>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::DeviceCameraPermissionResult obj;
        obj.success = gm::wire::codec::readValue<bool>(_buf);
        obj.permission = gm::wire::codec::readValue<gm_enums::DeviceCameraPermission>(_buf);
        obj.error = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.message = gm::wire::codec::readValue<std::string>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::DeviceCameraPhotoOptions>(gm::byteio::IByteWriter& _buf, const gm_structs::DeviceCameraPhotoOptions& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.quality);
        gm::wire::codec::writeValue(_buf, obj.flash);
        gm::wire::codec::writeValue(_buf, obj.from_video);
        gm::wire::codec::writeValue(_buf, obj.mirrored);
    }

    template<>
    inline gm_structs::DeviceCameraPhotoOptions readValue<gm_structs::DeviceCameraPhotoOptions>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::DeviceCameraPhotoOptions obj;
        obj.quality = gm::wire::codec::readOptional<std::int32_t>(_buf);
        obj.flash = gm::wire::codec::readOptional<gm_enums::DeviceCameraFlash>(_buf);
        obj.from_video = gm::wire::codec::readOptional<bool>(_buf);
        obj.mirrored = gm::wire::codec::readOptional<bool>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::DeviceCameraPhoto>(gm::byteio::IByteWriter& _buf, const gm_structs::DeviceCameraPhoto& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.success);
        gm::wire::codec::writeValue(_buf, obj.error);
        gm::wire::codec::writeValue(_buf, obj.message);
        gm::wire::codec::writeValue(_buf, obj.camera);
        gm::wire::codec::writeValue(_buf, obj.path);
        gm::wire::codec::writeValue(_buf, obj.width);
        gm::wire::codec::writeValue(_buf, obj.height);
        gm::wire::codec::writeValue(_buf, obj.size);
    }

    template<>
    inline gm_structs::DeviceCameraPhoto readValue<gm_structs::DeviceCameraPhoto>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::DeviceCameraPhoto obj;
        obj.success = gm::wire::codec::readValue<bool>(_buf);
        obj.error = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.message = gm::wire::codec::readValue<std::string>(_buf);
        obj.camera = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.path = gm::wire::codec::readValue<std::string>(_buf);
        obj.width = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.height = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.size = gm::wire::codec::readValue<std::int32_t>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::DeviceCameraScanOptions>(gm::byteio::IByteWriter& _buf, const gm_structs::DeviceCameraScanOptions& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.formats);
        gm::wire::codec::writeValue(_buf, obj.interval_ms);
        gm::wire::codec::writeValue(_buf, obj.region_x);
        gm::wire::codec::writeValue(_buf, obj.region_y);
        gm::wire::codec::writeValue(_buf, obj.region_w);
        gm::wire::codec::writeValue(_buf, obj.region_h);
        gm::wire::codec::writeValue(_buf, obj.thorough);
        gm::wire::codec::writeValue(_buf, obj.follow);
    }

    template<>
    inline gm_structs::DeviceCameraScanOptions readValue<gm_structs::DeviceCameraScanOptions>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::DeviceCameraScanOptions obj;
        obj.formats = gm::wire::codec::readOptional<std::int32_t>(_buf);
        obj.interval_ms = gm::wire::codec::readOptional<std::int32_t>(_buf);
        obj.region_x = gm::wire::codec::readOptional<double>(_buf);
        obj.region_y = gm::wire::codec::readOptional<double>(_buf);
        obj.region_w = gm::wire::codec::readOptional<double>(_buf);
        obj.region_h = gm::wire::codec::readOptional<double>(_buf);
        obj.thorough = gm::wire::codec::readOptional<bool>(_buf);
        obj.follow = gm::wire::codec::readOptional<bool>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::DeviceCameraCodeInfo>(gm::byteio::IByteWriter& _buf, const gm_structs::DeviceCameraCodeInfo& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.format);
        gm::wire::codec::writeValue(_buf, obj.text);
        gm::wire::codec::writeValue(_buf, obj.corners);
    }

    template<>
    inline gm_structs::DeviceCameraCodeInfo readValue<gm_structs::DeviceCameraCodeInfo>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::DeviceCameraCodeInfo obj;
        obj.format = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.text = gm::wire::codec::readValue<std::string>(_buf);
        obj.corners = gm::wire::codec::readVector<double>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::DeviceCameraInfo>(gm::byteio::IByteWriter& _buf, const gm_structs::DeviceCameraInfo& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.id);
        gm::wire::codec::writeValue(_buf, obj.name);
        gm::wire::codec::writeValue(_buf, obj.facing);
        gm::wire::codec::writeValue(_buf, obj.formats);
        gm::wire::codec::writeValue(_buf, obj.has_torch);
    }

    template<>
    inline gm_structs::DeviceCameraInfo readValue<gm_structs::DeviceCameraInfo>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::DeviceCameraInfo obj;
        obj.id = gm::wire::codec::readValue<std::string>(_buf);
        obj.name = gm::wire::codec::readValue<std::string>(_buf);
        obj.facing = gm::wire::codec::readValue<gm_enums::DeviceCameraFacing>(_buf);
        obj.formats = gm::wire::codec::readVector<gm_structs::DeviceCameraFormat>(_buf);
        obj.has_torch = gm::wire::codec::readValue<bool>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::DeviceCameraScan>(gm::byteio::IByteWriter& _buf, const gm_structs::DeviceCameraScan& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.success);
        gm::wire::codec::writeValue(_buf, obj.error);
        gm::wire::codec::writeValue(_buf, obj.message);
        gm::wire::codec::writeValue(_buf, obj.camera);
        gm::wire::codec::writeValue(_buf, obj.codes);
    }

    template<>
    inline gm_structs::DeviceCameraScan readValue<gm_structs::DeviceCameraScan>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::DeviceCameraScan obj;
        obj.success = gm::wire::codec::readValue<bool>(_buf);
        obj.error = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.message = gm::wire::codec::readValue<std::string>(_buf);
        obj.camera = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.codes = gm::wire::codec::readVector<gm_structs::DeviceCameraCodeInfo>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::DeviceCameraEvent>(gm::byteio::IByteWriter& _buf, const gm_structs::DeviceCameraEvent& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.type);
        gm::wire::codec::writeValue(_buf, obj.camera);
        gm::wire::codec::writeValue(_buf, obj.error);
        gm::wire::codec::writeValue(_buf, obj.message);
        gm::wire::codec::writeValue(_buf, obj.width);
        gm::wire::codec::writeValue(_buf, obj.height);
        gm::wire::codec::writeValue(_buf, obj.fps);
        gm::wire::codec::writeValue(_buf, obj.device);
    }

    template<>
    inline gm_structs::DeviceCameraEvent readValue<gm_structs::DeviceCameraEvent>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::DeviceCameraEvent obj;
        obj.type = gm::wire::codec::readValue<gm_enums::DeviceCameraEventType>(_buf);
        obj.camera = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.error = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.message = gm::wire::codec::readValue<std::string>(_buf);
        obj.width = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.height = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.fps = gm::wire::codec::readValue<double>(_buf);
        obj.device = gm::wire::codec::readOptional<gm_structs::DeviceCameraInfo>(_buf);
        return obj;
    }

}

namespace gm::wire::details
{
    template<>
    struct gm_struct_traits<gm_structs::DeviceCameraFormat>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 0;
    };

    template<>
    struct gm_struct_traits<gm_structs::DeviceCameraOptions>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 1;
    };

    template<>
    struct gm_struct_traits<gm_structs::DeviceCameraControls>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 2;
    };

    template<>
    struct gm_struct_traits<gm_structs::DeviceCameraStats>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 3;
    };

    template<>
    struct gm_struct_traits<gm_structs::DeviceCameraPermissionResult>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 4;
    };

    template<>
    struct gm_struct_traits<gm_structs::DeviceCameraPhotoOptions>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 5;
    };

    template<>
    struct gm_struct_traits<gm_structs::DeviceCameraPhoto>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 6;
    };

    template<>
    struct gm_struct_traits<gm_structs::DeviceCameraScanOptions>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 7;
    };

    template<>
    struct gm_struct_traits<gm_structs::DeviceCameraCodeInfo>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 8;
    };

    template<>
    struct gm_struct_traits<gm_structs::DeviceCameraInfo>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 9;
    };

    template<>
    struct gm_struct_traits<gm_structs::DeviceCameraScan>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 10;
    };

    template<>
    struct gm_struct_traits<gm_structs::DeviceCameraEvent>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 11;
    };

}

std::string device_camera_get_version();
std::string device_camera_last_error();
bool device_camera_is_supported();
void device_camera_shutdown();
std::int32_t device_camera_get_open_count();
std::int32_t device_camera_set_test_devices(std::int32_t count);
std::int32_t device_camera_test_set_plugged(std::int32_t index, bool plugged);
std::int32_t device_camera_get_permission();
std::int32_t device_camera_request_permission(const gm::wire::GMFunction& callback);
std::vector<gm_structs::DeviceCameraInfo> device_camera_get_devices();
std::int32_t device_camera_watch(const gm::wire::GMFunction& callback);
std::int32_t device_camera_unwatch();
std::int32_t device_camera_open(std::string_view device_id, const std::optional<gm_structs::DeviceCameraOptions>& options, const gm::wire::GMFunction& callback);
std::int32_t device_camera_close(std::int32_t camera);
std::int32_t device_camera_get_state(std::int32_t camera);
std::optional<gm_structs::DeviceCameraInfo> device_camera_get_device(std::int32_t camera);
std::int32_t device_camera_set_paused(std::int32_t camera, bool paused);
std::optional<gm_structs::DeviceCameraStats> device_camera_get_stats(std::int32_t camera);
double device_camera_get_frame_id(std::int32_t camera);
std::int32_t device_camera_get_width(std::int32_t camera);
std::int32_t device_camera_get_height(std::int32_t camera);
std::int32_t device_camera_set_mirror(std::int32_t camera, std::int32_t mode);
bool device_camera_is_mirrored(std::int32_t camera);
std::int32_t device_camera_set_rotation(std::int32_t camera, std::int32_t degrees);
double device_camera_read_rgba(std::int32_t camera, gm::wire::GMBuffer buffer, std::int32_t offset, bool mirrored);
std::int32_t __device_camera_fetch(std::int32_t camera, gm::wire::GMBuffer buffer, double after_id, bool as_rgba);
double __device_camera_web(std::int32_t camera, std::int32_t what);
std::optional<gm_structs::DeviceCameraControls> device_camera_get_controls(std::int32_t camera);
std::int32_t device_camera_set_torch(std::int32_t camera, bool on);
std::int32_t device_camera_set_zoom(std::int32_t camera, double zoom);
std::int32_t device_camera_set_exposure(std::int32_t camera, double ev);
std::int32_t device_camera_set_focus_point(std::int32_t camera, double x, double y);
std::int32_t device_camera_set_focus_mode(std::int32_t camera, std::int32_t mode);
std::int32_t __device_camera_take_photo(std::int32_t camera, std::string_view name, std::string_view full_path, const std::optional<gm_structs::DeviceCameraPhotoOptions>& options, const gm::wire::GMFunction& callback);
std::int32_t __device_camera_photo_read(gm::wire::GMBuffer buffer);
std::int32_t device_camera_scan_start(std::int32_t camera, const std::optional<gm_structs::DeviceCameraScanOptions>& options, const gm::wire::GMFunction& callback);
std::int32_t device_camera_scan_stop(std::int32_t camera);
std::int32_t device_camera_scan_buffer(gm::wire::GMBuffer buffer, std::int32_t offset, std::int32_t width, std::int32_t height, std::int32_t formats, const gm::wire::GMFunction& callback);
