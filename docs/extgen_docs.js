/**
 * @function_partial device_camera_get_version
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial device_camera_last_error
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial device_camera_is_supported
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial device_camera_shutdown
 * @function_end
 */

/**
 * @function_partial device_camera_get_open_count
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_set_test_devices
 * @param {Real} count
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_test_set_plugged
 * @param {Real} index
 * @param {Bool} plugged
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_get_permission
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_request_permission
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_get_devices
 * @returns {Array[Struct.DeviceCameraInfo]}
 * @function_end
 */

/**
 * @function_partial device_camera_watch
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_unwatch
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_open
 * @param {String} device_id
 * @param {Struct.DeviceCameraOptions} [options]
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_close
 * @param {Real} camera
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_get_state
 * @param {Real} camera
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_get_device
 * @param {Real} camera
 * @returns {Struct.DeviceCameraInfo}
 * @function_end
 */

/**
 * @function_partial device_camera_set_paused
 * @param {Real} camera
 * @param {Bool} paused
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_get_stats
 * @param {Real} camera
 * @returns {Struct.DeviceCameraStats}
 * @function_end
 */

/**
 * @function_partial device_camera_get_frame_id
 * @param {Real} camera
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_get_width
 * @param {Real} camera
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_get_height
 * @param {Real} camera
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_set_mirror
 * @param {Real} camera
 * @param {Real} mode
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_is_mirrored
 * @param {Real} camera
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial device_camera_set_rotation
 * @param {Real} camera
 * @param {Real} degrees
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_read_rgba
 * @param {Real} camera
 * @param {Buffer} buffer
 * @param {Real} offset
 * @param {Bool} mirrored
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __device_camera_fetch
 * @param {Real} camera
 * @param {Buffer} buffer
 * @param {Real} after_id
 * @param {Bool} as_rgba
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __device_camera_web
 * @param {Real} camera
 * @param {Real} what
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_get_controls
 * @param {Real} camera
 * @returns {Struct.DeviceCameraControls}
 * @function_end
 */

/**
 * @function_partial device_camera_set_torch
 * @param {Real} camera
 * @param {Bool} on
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_set_zoom
 * @param {Real} camera
 * @param {Real} zoom
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_set_exposure
 * @param {Real} camera
 * @param {Real} ev
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_set_focus_point
 * @param {Real} camera
 * @param {Real} x
 * @param {Real} y
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_set_focus_mode
 * @param {Real} camera
 * @param {Real} mode
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __device_camera_take_photo
 * @param {Real} camera
 * @param {String} name
 * @param {String} full_path
 * @param {Struct.DeviceCameraPhotoOptions} [options]
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial __device_camera_photo_read
 * @param {Buffer} buffer
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_scan_start
 * @param {Real} camera
 * @param {Struct.DeviceCameraScanOptions} [options]
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_scan_stop
 * @param {Real} camera
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial device_camera_scan_buffer
 * @param {Buffer} buffer
 * @param {Real} offset
 * @param {Real} width
 * @param {Real} height
 * @param {Real} formats
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @struct_partial DeviceCameraFormat
 * @member {Real} width
 * @member {Real} height
 * @member {Real} fps_min
 * @member {Real} fps_max
 * @member {String} pixel
 * @struct_end
 */

/**
 * @struct_partial DeviceCameraOptions
 * @member {Real} [width]
 * @member {Real} [height]
 * @member {Real} [fps]
 * @member {Enum.DeviceCameraFacing} [facing]
 * @member {Enum.DeviceCameraMirror} [mirror]
 * @member {Bool} [rgba]
 * @struct_end
 */

/**
 * @struct_partial DeviceCameraControls
 * @member {Bool} has_torch
 * @member {Bool} torch
 * @member {Real} zoom_min
 * @member {Real} zoom_max
 * @member {Real} zoom
 * @member {Real} exposure_min
 * @member {Real} exposure_max
 * @member {Real} exposure
 * @member {Bool} has_focus_point
 * @member {Bool} has_focus_lock
 * @member {Enum.DeviceCameraFocusMode} focus_mode
 * @member {Bool} has_flash
 * @struct_end
 */

/**
 * @struct_partial DeviceCameraStats
 * @member {Real} captured
 * @member {Real} delivered
 * @member {Real} skipped
 * @member {Real} fps
 * @struct_end
 */

/**
 * @struct_partial DeviceCameraPermissionResult
 * @member {Bool} success
 * @member {Enum.DeviceCameraPermission} permission
 * @member {Real} error
 * @member {String} message
 * @struct_end
 */

/**
 * @struct_partial DeviceCameraPhotoOptions
 * @member {Real} [quality]
 * @member {Enum.DeviceCameraFlash} [flash]
 * @member {Bool} [from_video]
 * @member {Bool} [mirrored]
 * @struct_end
 */

/**
 * @struct_partial DeviceCameraPhoto
 * @member {Bool} success
 * @member {Real} error
 * @member {String} message
 * @member {Real} camera
 * @member {String} path
 * @member {Real} width
 * @member {Real} height
 * @member {Real} size
 * @struct_end
 */

/**
 * @struct_partial DeviceCameraScanOptions
 * @member {Real} [formats]
 * @member {Real} [interval_ms]
 * @member {Real} [region_x]
 * @member {Real} [region_y]
 * @member {Real} [region_w]
 * @member {Real} [region_h]
 * @member {Bool} [thorough]
 * @member {Bool} [follow]
 * @struct_end
 */

/**
 * @struct_partial DeviceCameraCodeInfo
 * @member {Real} format
 * @member {String} text
 * @member {Array[Real]} corners
 * @struct_end
 */

/**
 * @struct_partial DeviceCameraInfo
 * @member {String} id
 * @member {String} name
 * @member {Enum.DeviceCameraFacing} facing
 * @member {Array[Struct.DeviceCameraFormat]} formats
 * @member {Bool} has_torch
 * @struct_end
 */

/**
 * @struct_partial DeviceCameraScan
 * @member {Bool} success
 * @member {Real} error
 * @member {String} message
 * @member {Real} camera
 * @member {Array[Struct.DeviceCameraCodeInfo]} codes
 * @struct_end
 */

/**
 * @struct_partial DeviceCameraEvent
 * @member {Enum.DeviceCameraEventType} type
 * @member {Real} camera
 * @member {Real} error
 * @member {String} message
 * @member {Real} width
 * @member {Real} height
 * @member {Real} fps
 * @member {Struct.DeviceCameraInfo} [device]
 * @struct_end
 */

/**
 * @enum_partial DeviceCameraError
 * @member Ok
 * @member InvalidHandle
 * @member InvalidArgument
 * @member NotFound
 * @member PermissionDenied
 * @member InUse
 * @member OpenFailed
 * @member Disconnected
 * @member Unsupported
 * @member Busy
 * @member NotReady
 * @member IoFailed
 * @member Cancelled
 * @member Failed
 * @enum_end
 */

/**
 * @enum_partial DeviceCameraPermission
 * @member NotDetermined
 * @member Denied
 * @member Restricted
 * @member Granted
 * @enum_end
 */

/**
 * @enum_partial DeviceCameraFacing
 * @member Unknown
 * @member Front
 * @member Back
 * @member External
 * @enum_end
 */

/**
 * @enum_partial DeviceCameraState
 * @member Closed
 * @member Opening
 * @member Running
 * @member Paused
 * @member Interrupted
 * @member Failed
 * @enum_end
 */

/**
 * @enum_partial DeviceCameraEventType
 * @member Opened
 * @member Failed
 * @member Disconnected
 * @member Interrupted
 * @member Resumed
 * @member DeviceAdded
 * @member DeviceRemoved
 * @enum_end
 */

/**
 * @enum_partial DeviceCameraMirror
 * @member Auto
 * @member Off
 * @member On
 * @enum_end
 */

/**
 * @enum_partial DeviceCameraFocusMode
 * @member Continuous
 * @member Locked
 * @enum_end
 */

/**
 * @enum_partial DeviceCameraFlash
 * @member Off
 * @member Auto
 * @member On
 * @enum_end
 */

/**
 * @enum_partial DeviceCameraCode
 * @member Any
 * @member QR
 * @member MicroQR
 * @member DataMatrix
 * @member Aztec
 * @member PDF417
 * @member EAN13
 * @member EAN8
 * @member UPCA
 * @member UPCE
 * @member Code128
 * @member Code39
 * @member Code93
 * @member Codabar
 * @member ITF
 * @enum_end
 */

