# IGNIS QNX Edge Runtime

This directory contains the QNX-side safety intelligence for IGNIS.

## What is implemented

- C++17 incident state machine with temporal persistence, confidence, co-occurrence, growth and zone reasoning.
- Versioned binary TCP framing with CRC32 and network-byte-order encoding.
- Typed edge data contracts for detections, incidents, health and configuration.
- Separate process entry points for camera, inference, incident, stream, watchdog and alarm services.
- Synthetic and replay-ready frame-source interfaces.
- QNX Sensor Framework adapter boundary with explicit integration instructions.
- Portable unit tests for the incident engine, geometry and protocol.
- Example configuration and launch scripts.

## Important limitation

The proprietary QNX Sensor Framework calls are intentionally not fabricated. `QnxSensorFrameSource` is the integration seam where code from the QNX AI Camera App or the verified `camera_example3_viewfinder` sample must be adapted using the headers and buffer lifecycle available in your QNX 8 image.

The incident engine, protocol, service boundaries and tests compile independently of that adapter.

## Architecture

```text
Camera Module 3
      |
      v
camera_service -> shared frame source -> inference_service
                                           |
                                           v
                                    incident_engine
                                      |          |
                                      v          v
                                stream_service alarm_service
                                      |
                                      v
                                FastAPI backend

watchdog_service supervises all edge processes.
```

## Build portable core and tests

```bash
cd QNX
cmake -S . -B build -DIGNIS_BUILD_QNX_ADAPTER=OFF -DIGNIS_BUILD_TESTS=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Cross-build for QNX

Source your QNX SDP environment first, then:

```bash
cd QNX
cmake -S . -B build-qnx \
  -DCMAKE_TOOLCHAIN_FILE=toolchains/qnx-aarch64.cmake \
  -DIGNIS_BUILD_QNX_ADAPTER=ON \
  -DIGNIS_BUILD_TESTS=OFF
cmake --build build-qnx -j4
```

Set `QNX_HOST` and `QNX_TARGET` before configuring. Adjust processor and compiler target in `toolchains/qnx-aarch64.cmake` if your image differs.

## Sensor Framework integration

1. Confirm `camera_example3_viewfinder` works on the Pi.
2. Locate the QNX AI Camera App source and its camera buffer callback.
3. Implement the methods in `camera_service/src/qnx_sensor_frame_source.cpp` with those exact APIs.
4. Copy each acquired frame into the `CapturedFrame::pixels` vector before returning ownership to Sensor Framework.
5. Preserve width, height, stride, pixel format and monotonic timestamp.
6. Add the exact include directories and libraries to `QNX_SENSOR_INCLUDE_DIRS` and `QNX_SENSOR_LIBRARIES` during CMake configuration.

Example:

```bash
cmake -S . -B build-qnx \
  -DCMAKE_TOOLCHAIN_FILE=toolchains/qnx-aarch64.cmake \
  -DIGNIS_BUILD_QNX_ADAPTER=ON \
  -DQNX_SENSOR_INCLUDE_DIRS=/path/to/qnx/camera/includes \
  -DQNX_SENSOR_LIBRARIES="sensor;camera"
```

## Executables

- `ignis_camera_service`
- `ignis_inference_service`
- `ignis_incident_engine`
- `ignis_stream_service`
- `ignis_watchdog_service`
- `ignis_alarm_service`

The current service executables establish process boundaries and health behavior. Hardware-specific camera capture and model invocation must be completed against the installed QNX SDK and TensorFlow Lite libraries.

## Safety

IGNIS is a prototype visual detection system. It is not a certified smoke alarm or life-safety device. It must never automatically contact public emergency numbers. The QNX runtime reports visual observations, not exact fire causes.
