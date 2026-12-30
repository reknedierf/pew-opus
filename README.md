# pew-opus

Minimal, Linux-first C++17 `libopus` VoIP codec library and Godot 4 GDExtension
for `pew-pew` (and reusable in other Godot 4 projects like `rush-it`).

## Parameters (ADR 0009)

- **Sample rate:** `16 kHz` mono (`320` samples per `20 ms` frame)
- **Application:** `OPUS_APPLICATION_VOIP`
- **Target bitrate:** `20 kbps` (with FEC + DTX enabled)
- **Max encoded frame:** `128` bytes (matches UDP wire budget)
- **PLC:** `decode_plc()` generates a `20 ms` concealment frame when a packet is lost

## Build & Test (standalone, no Godot needed)

Requires `libopus` development headers (`opus.h` + `pkg-config`).

```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

`test_opus_roundtrip` synthesizes a `440 Hz` sine wave (`16 kHz` mono), encodes
it through real `libopus`, asserts every packet is `<= 128 B`, decodes it back,
and verifies RMS energy, reconstructed frequency (`440 Hz ± 25 Hz`), and PLC
continuity — zero microphone or speakers required.

## Godot 4 GDExtension build

```bash
cmake -S . -B build-godot \
  -DPEW_OPUS_WITH_GODOT=ON \
  -DGODOT_CPP_DIR=/path/to/godot-cpp
cmake --build build-godot -j
```
