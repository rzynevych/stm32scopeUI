# Desktop application instructions

## Component

Qt/C++ desktop application using C++17, Qt Widgets, Qt SerialPort, OpenGL, and bundled QCustomPlot. The main layers are:

- `SamplingDevice`: serial connection, protocol parsing, and command transmission.
- `OscilloscopeCore`: sample-to-voltage/time conversion and measurements.
- `MainWindow`: controls, status, waveform plot, and display updates.

## Runtime and protocol

The app communicates with firmware over USB CDC exposed as a serial port. `SamplingDeviceProtocol.h` mirrors protocol constants from `stm32scope/App/oscilloscope_protocol.h`; keep them synchronized. Data captures contain 1,000 16-bit samples plus sequence, data length, trigger-search time, and footer. Host commands include a length byte and CRC-8; firmware setting responses have fixed lengths and no CRC/footer.

Samples are interpreted as little-endian signed 16-bit values, then mapped to an approximately +/-4 V display range. Sampling-period values are reported in nanoseconds and converted in the parser; preserve unit conversions when changing display timing or protocol handling.

## Build and practices

- Configure with CMake and Qt 6 (the CMake file also contains a Qt 5 discovery path, but links some Qt 6 targets directly). QCustomPlot is built from `thirdparty/qcustomplot`.
- Keep serial framing robust to fragmented and coalesced reads. Do not assume one `readyRead` event equals one complete message.
- Coordinate all protocol changes with the firmware submodule. Avoid changing only one side’s message sizes, enum values, units, byte order, or CRC coverage.
- No dedicated automated tests are evident in this checkout. Report builds and manual/device checks accurately; do not claim checks that were not run.

## Git

This directory is a Git submodule.

- Do not create commits unless explicitly requested by the user.
- Make source changes only in this repository.
- The parent repository tracks this submodule by commit SHA.
- Do not stage or commit changes in the parent repository automatically.
- Updating the parent repository's submodule pointer is optional and must only be done when explicitly requested.
- Before any Git operation that changes repository state, inspect the current branch and working-tree status.
