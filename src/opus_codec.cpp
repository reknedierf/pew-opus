#include "opus_codec.h"

#include <opus/opus.h>

#include <algorithm>
#include <array>

namespace pew::opus {

namespace {

std::int16_t float_to_s16(float sample) {
    const float clamped = std::max(-1.0f, std::min(1.0f, sample));
    return static_cast<std::int16_t>(clamped * 32767.0f);
}

float s16_to_float(std::int16_t sample) {
    return static_cast<float>(sample) / 32768.0f;
}

}  // namespace

VoipEncoder::~VoipEncoder() {
    if (encoder_ != nullptr) {
        opus_encoder_destroy(encoder_);
        encoder_ = nullptr;
    }
}

bool VoipEncoder::init(int bitrate_bps, std::string* out_error) {
    if (encoder_ != nullptr) {
        opus_encoder_destroy(encoder_);
        encoder_ = nullptr;
    }
    int err = OPUS_OK;
    encoder_ = opus_encoder_create(kSampleRate, kChannels, OPUS_APPLICATION_VOIP, &err);
    if (err != OPUS_OK || encoder_ == nullptr) {
        if (out_error != nullptr) *out_error = opus_strerror(err);
        encoder_ = nullptr;
        return false;
    }
    opus_encoder_ctl(encoder_, OPUS_SET_BITRATE(bitrate_bps));
    opus_encoder_ctl(encoder_, OPUS_SET_COMPLEXITY(5));
    opus_encoder_ctl(encoder_, OPUS_SET_INBAND_FEC(1));
    opus_encoder_ctl(encoder_, OPUS_SET_PACKET_LOSS_PERC(10));
    opus_encoder_ctl(encoder_, OPUS_SET_DTX(1));
    return true;
}

std::size_t VoipEncoder::encode_s16(const std::int16_t* pcm,
                                    std::size_t sample_count,
                                    std::uint8_t* out_packet,
                                    std::size_t out_capacity) {
    if (encoder_ == nullptr || pcm == nullptr || out_packet == nullptr) return 0;
    if (sample_count != static_cast<std::size_t>(kFrameSamples)) return 0;
    const std::size_t max_bytes = std::min(out_capacity, kMaxEncodedBytes);
    if (max_bytes == 0) return 0;
    const opus_int32 n = opus_encode(encoder_, pcm, kFrameSamples, out_packet,
                                     static_cast<opus_int32>(max_bytes));
    return n > 0 ? static_cast<std::size_t>(n) : 0;
}

std::vector<std::uint8_t> VoipEncoder::encode_f32(const float* pcm, std::size_t sample_count) {
    if (pcm == nullptr || sample_count != static_cast<std::size_t>(kFrameSamples)) return {};
    std::array<std::int16_t, kFrameSamples> s16{};
    for (std::size_t i = 0; i < sample_count; ++i) s16[i] = float_to_s16(pcm[i]);
    std::vector<std::uint8_t> packet(kMaxEncodedBytes);
    const std::size_t n = encode_s16(s16.data(), sample_count, packet.data(), packet.size());
    packet.resize(n);
    return packet;
}

VoipDecoder::~VoipDecoder() {
    if (decoder_ != nullptr) {
        opus_decoder_destroy(decoder_);
        decoder_ = nullptr;
    }
}

bool VoipDecoder::init(std::string* out_error) {
    if (decoder_ != nullptr) {
        opus_decoder_destroy(decoder_);
        decoder_ = nullptr;
    }
    int err = OPUS_OK;
    decoder_ = opus_decoder_create(kSampleRate, kChannels, &err);
    if (err != OPUS_OK || decoder_ == nullptr) {
        if (out_error != nullptr) *out_error = opus_strerror(err);
        decoder_ = nullptr;
        return false;
    }
    return true;
}

std::size_t VoipDecoder::decode_s16(const std::uint8_t* packet,
                                    std::size_t packet_size,
                                    std::int16_t* out_pcm,
                                    std::size_t out_capacity,
                                    bool decode_fec) {
    if (decoder_ == nullptr || packet == nullptr || out_pcm == nullptr) return 0;
    if (packet_size == 0 || packet_size > kMaxEncodedBytes) return 0;
    if (out_capacity < static_cast<std::size_t>(kFrameSamples)) return 0;
    const int n = opus_decode(decoder_, packet, static_cast<opus_int32>(packet_size), out_pcm,
                              kFrameSamples, decode_fec ? 1 : 0);
    return n > 0 ? static_cast<std::size_t>(n) : 0;
}

std::size_t VoipDecoder::decode_plc_s16(std::int16_t* out_pcm, std::size_t out_capacity) {
    if (decoder_ == nullptr || out_pcm == nullptr) return 0;
    if (out_capacity < static_cast<std::size_t>(kFrameSamples)) return 0;
    const int n = opus_decode(decoder_, nullptr, 0, out_pcm, kFrameSamples, 0);
    return n > 0 ? static_cast<std::size_t>(n) : 0;
}

std::vector<float> VoipDecoder::decode_f32(const std::uint8_t* packet, std::size_t packet_size) {
    std::array<std::int16_t, kFrameSamples> s16{};
    const std::size_t n = decode_s16(packet, packet_size, s16.data(), s16.size(), false);
    if (n == 0) return {};
    std::vector<float> out(n);
    for (std::size_t i = 0; i < n; ++i) out[i] = s16_to_float(s16[i]);
    return out;
}

}  // namespace pew::opus
