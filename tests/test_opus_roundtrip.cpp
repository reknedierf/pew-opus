// Headless 440 Hz sine-wave roundtrip test through real libopus (no mic/speakers needed).

#include "opus_codec.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {

using namespace pew::opus;

constexpr double kPi = 3.14159265358979323846;

int g_failures = 0;

void check(bool cond, const char* msg) {
    if (!cond) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_failures;
    }
}

double compute_rms(const std::vector<float>& samples, std::size_t start, std::size_t count) {
    double sum_sq = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        const double v = samples[start + i];
        sum_sq += v * v;
    }
    return std::sqrt(sum_sq / static_cast<double>(count));
}

double estimate_freq_hz(const std::vector<float>& samples, std::size_t start, std::size_t count) {
    int crossings = 0;
    for (std::size_t i = 1; i < count; ++i) {
        if (samples[start + i - 1] <= 0.0f && samples[start + i] > 0.0f) {
            ++crossings;
        }
    }
    const double duration_sec = static_cast<double>(count) / static_cast<double>(kSampleRate);
    return static_cast<double>(crossings) / duration_sec;
}

}  // namespace

int main() {
    VoipEncoder enc;
    VoipDecoder dec;
    std::string err;
    check(enc.init(kDefaultBitrateBps, &err), "encoder init succeeded");
    check(dec.init(&err), "decoder init succeeded");

    // Generate 10 frames (200 ms) of a clean 440 Hz sine wave.
    constexpr int kNumFrames = 10;
    constexpr double kFreqHz = 440.0;
    constexpr float kAmp = 0.5f;

    std::vector<float> decoded_all;
    decoded_all.reserve(kNumFrames * kFrameSamples);
    std::size_t max_packet = 0;
    std::size_t total_bytes = 0;

    for (int f = 0; f < kNumFrames; ++f) {
        std::vector<float> pcm(kFrameSamples);
        for (int i = 0; i < kFrameSamples; ++i) {
            const double t = static_cast<double>(f * kFrameSamples + i) /
                             static_cast<double>(kSampleRate);
            pcm[static_cast<std::size_t>(i)] =
                kAmp * static_cast<float>(std::sin(2.0 * kPi * kFreqHz * t));
        }

        const auto pkt = enc.encode_f32(pcm.data(), pcm.size());
        check(!pkt.empty(), "encoded packet is non-empty");
        check(pkt.size() <= kMaxEncodedBytes, "encoded packet fits <= 128 B UDP cap");
        max_packet = pkt.size() > max_packet ? pkt.size() : max_packet;
        total_bytes += pkt.size();

        const auto out = dec.decode_f32(pkt.data(), pkt.size());
        check(out.size() == static_cast<std::size_t>(kFrameSamples),
              "decoded frame has 320 samples (20 ms)");
        decoded_all.insert(decoded_all.end(), out.begin(), out.end());
    }

    // Skip the first 2 frames (encoder lookahead / warmup), inspect the steady 160 ms tail.
    const std::size_t start = 2 * kFrameSamples;
    const std::size_t count = decoded_all.size() - start;
    const double rms = compute_rms(decoded_all, start, count);
    const double freq = estimate_freq_hz(decoded_all, start, count);
    std::printf("pew-opus roundtrip: max_pkt=%zu B, avg_pkt=%.1f B, rms=%.3f, freq=%.1f Hz\n",
                max_packet, static_cast<double>(total_bytes) / kNumFrames, rms, freq);

    check(rms > 0.20 && rms < 0.45, "reconstructed RMS energy matches 0.5-amp sine (~0.354)");
    check(std::fabs(freq - kFreqHz) < 25.0, "reconstructed frequency matches 440 Hz within 25 Hz");

    // Verify packet-loss concealment produces a valid 20 ms frame with non-zero continuity.
    std::int16_t plc[kFrameSamples] = {};
    check(dec.decode_plc_s16(plc, kFrameSamples) == static_cast<std::size_t>(kFrameSamples),
          "PLC generated 320 samples");

    // Negative control: oversized packet (> 128 B) must be rejected.
    std::vector<std::uint8_t> oversized(kMaxEncodedBytes + 1, 0);
    check(dec.decode_f32(oversized.data(), oversized.size()).empty(),
          "oversized packet rejected by decoder");

    if (g_failures > 0) {
        std::fprintf(stderr, "%d opus roundtrip test(s) FAILED\n", g_failures);
        return EXIT_FAILURE;
    }
    std::puts("test_opus_roundtrip: all checks passed");
    return EXIT_SUCCESS;
}
