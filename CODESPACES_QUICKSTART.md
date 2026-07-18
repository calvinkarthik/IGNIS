# IGNIS on GitHub Codespaces

This guide walks you through testing IGNIS in GitHub Codespaces without any local setup.

## Quick Start

### 1. Open in Codespaces

Click the **Code** button → **Codespaces** → **Create codespace on codespaces-setup**

Wait ~2-3 minutes for the environment to initialize. You'll see build dependencies being installed automatically.

### 2. Test Synthetic Camera (No Hardware)

Once the terminal is ready, run:

```bash
cd QNX
cmake -S . -B build -DIGNIS_BUILD_QNX_ADAPTER=OFF -DIGNIS_BUILD_TESTS=ON
cmake --build build -j
```

### 3. Run Core Tests

```bash
ctest --test-dir build --output-on-failure
```

Expected output:
```
all IGNIS QNX core tests passed
```

### 4. Run Synthetic Camera Service

```bash
./build/ignis_camera_service --synthetic
```

You should see:
```
camera_service started mode=synthetic
camera heartbeat sequence=30 size=640x480
camera heartbeat sequence=60 size=640x480
...
```

Press `Ctrl+C` to stop.

## Project Structure

```
QNX/
  ├── camera_service/     # Frame capture (synthetic + QNX adapter)
  ├── inference_service/  # Model inference entry point
  ├── incident_engine/    # State machine + detection logic
  ├── stream_service/     # Protocol & network streaming
  ├── watchdog_service/   # Process supervision
  ├── alarm_service/      # Alert output
  ├── common/             # Shared utilities
  ├── tests/              # Portable unit tests
  └── toolchains/         # QNX cross-compilation config
```

## Build Targets

After `cmake --build build -j`, you'll have:

- `ignis_camera_service` — Frame capture (synthetic or QNX)
- `ignis_inference_service` — Detection inference
- `ignis_incident_engine` — State machine & logic
- `ignis_stream_service` — Network protocol
- `ignis_watchdog_service` — Process health
- `ignis_alarm_service` — Alert output
- `ignis_core_tests` — Unit tests

## Hardware Testing (QNX)

To test with real QNX hardware:

1. **Source your QNX SDP environment:**
   ```bash
   source /path/to/qnx/environment.sh
   ```

2. **Cross-compile:**
   ```bash
   cmake -S . -B build-qnx \
     -DCMAKE_TOOLCHAIN_FILE=toolchains/qnx-aarch64.cmake \
     -DIGNIS_BUILD_QNX_ADAPTER=ON \
     -DQNX_SENSOR_INCLUDE_DIRS=/path/to/qnx/camera/includes \
     -DQNX_SENSOR_LIBRARIES="sensor;camera"
   cmake --build build-qnx -j4
   ```

3. **Deploy to QNX target** (requires network access to device).

## Notes

- **Arduino**: IGNIS targets QNX embedded systems, not Arduino. If you need Arduino support, create a bridge service that reads frames over serial/network.
- **Synthetic frames**: Generated algorithmically (RGB888 format) for testing logic without hardware.
- **QNX Sensor Framework**: The integration point is in `camera_service/src/qnx_sensor_frame_source.cpp`. Implement the exact APIs from your QNX SDK or camera app.

## Troubleshooting

**CMake not found:**
```bash
apt-get update && apt-get install -y cmake
```

**Permission denied on executable:**
```bash
chmod +x ./build/ignis_camera_service
```

**Build fails with missing headers:**
Ensure you're in the `QNX` directory:
```bash
cd QNX && cmake -S . -B build ...
```

## Next Steps

- Explore the incident engine state machine in `incident_engine/include/ignis/incident_engine.hpp`
- Review the protocol in `stream_service/include/ignis/protocol.hpp`
- Implement your QNX Sensor Framework integration in `camera_service/src/qnx_sensor_frame_source.cpp`
