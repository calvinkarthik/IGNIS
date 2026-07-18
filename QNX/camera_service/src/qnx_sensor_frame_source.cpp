#include "ignis/frame_source.hpp"

namespace ignis {

bool QnxSensorFrameSource::initialize(std::string& error) {
#ifndef IGNIS_QNX_SENSOR_ENABLED
    error = "QNX Sensor Framework adapter was not enabled at build time";
    return false;
#else
    // Integrate the exact initialization sequence from the QNX AI Camera App
    // or the verified camera_example3_viewfinder sample here. Do not guess API
    // names. Store the resulting camera/session state in implementation_.
    error = "QNX Sensor Framework adapter requires project-specific sample integration";
    return false;
#endif
}

bool QnxSensorFrameSource::capture(CapturedFrame& frame, std::string& error) {
    (void)frame;
#ifndef IGNIS_QNX_SENSOR_ENABLED
    error = "QNX Sensor Framework adapter was not enabled at build time";
#else
    // Acquire one frame using the exact installed QNX API. Copy the frame into
    // CapturedFrame before returning the vendor buffer. Preserve width, height,
    // stride, pixel format and monotonic acquisition timestamp.
    error = "QNX Sensor Framework capture adapter is not yet bound to installed SDK";
#endif
    return false;
}

void QnxSensorFrameSource::shutdown() noexcept {
    // Release the camera/session objects represented by implementation_ using
    // the exact teardown sequence from the verified QNX sample.
    implementation_ = nullptr;
}

}  // namespace ignis
