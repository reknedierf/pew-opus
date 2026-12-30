// Pure C++17 libopus VoIP wrapper (16 kHz mono, 20 ms frames, <= 128 B).
// No Godot headers required so the codec and 440 Hz roundtrip test build standalone.

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct OpusEncoder;
struct OpusDecoder;

namespace pew::opus {

inline constexpr int kSampleRate = 16000;
inline constexpr int kChannels = 1;
inline constexpr int kFrameSamples = 320;  // 20 ms at 16 kHz
inline constexpr int kDefaultBitrateBps = 20000;
inline constexpr std::size_t kMaxEncodedBytes = 128;

class VoipEncoder {
public:
    VoipEncoder() = default;
    ~VoipEncoder();

    VoipEncoder(const VoipEncoder&) = delete;
    VoipEncoder& operator=(const VoipEncoder&) = delete;

    bool init(int bitrate_bps = kDefaultBitrateBps, std::string* out_error = nullptr);
    bool is_ready() const { return encoder_ != nullptr; }

    // Encodes exactly kFrameSamples s16 mono samples into out_packet (<= kMaxEncodedBytes).
    // Returns number of encoded bytes (> 0) on success, or 0 on failure.
    std::size_t encode_s16(const std::int16_t* pcm,
                           std::size_t sample_count,
                           std::uint8_t* out_packet,
                           std::size_t out_capacity);

    // Convenience wrapper accepting float samples in [-1.0, 1.0].
    std::vector<std::uint8_t> encode_f32(const float* pcm, std::size_t sample_count);

private:
    ::OpusEncoder* encoder_ = nullptr;
};

class VoipDecoder {
public:
    VoipDecoder() = default;
    ~VoipDecoder();

    VoipDecoder(const VoipDecoder&) = delete;
    VoipDecoder& operator=(const VoipDecoder&) = delete;

    bool init(std::string* out_error = nullptr);
    bool is_ready() const { return decoder_ != nullptr; }

    // Decodes an Opus packet into kFrameSamples s16 mono samples.
    // Returns decoded sample count (> 0) on success, or 0 on failure.
    std::size_t decode_s16(const std::uint8_t* packet,
                           std::size_t packet_size,
                           std::int16_t* out_pcm,
                           std::size_t out_capacity,
                           bool decode_fec = false);

    // Generates a 20 ms packet-loss concealment frame when a UDP packet was dropped.
    std::size_t decode_plc_s16(std::int16_t* out_pcm, std::size_t out_capacity);

    // Convenience wrapper returning kFrameSamples float samples in [-1.0, 1.0].
    std::vector<float> decode_f32(const std::uint8_t* packet, std::size_t packet_size);

private:
    ::OpusDecoder* decoder_ = nullptr;
};

}  // namespace pew::opus
