// Godot 4 GDExtension bindings for pew-opus (built only when PEW_OPUS_WITH_GODOT=ON).

#include "opus_codec.h"

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>

namespace godot {

class PewOpusEncoder : public RefCounted {
    GDCLASS(PewOpusEncoder, RefCounted)

public:
    bool init(int bitrate_bps = pew::opus::kDefaultBitrateBps) {
        return enc_.init(bitrate_bps, nullptr);
    }

    PackedByteArray encode_f32(const PackedFloat32Array& pcm) {
        PackedByteArray out;
        if (pcm.size() != pew::opus::kFrameSamples) return out;
        const auto bytes = enc_.encode_f32(pcm.ptr(), static_cast<std::size_t>(pcm.size()));
        if (bytes.empty()) return out;
        out.resize(static_cast<int64_t>(bytes.size()));
        std::memcpy(out.ptrw(), bytes.data(), bytes.size());
        return out;
    }

protected:
    static void _bind_methods() {
        ClassDB::bind_method(D_METHOD("init", "bitrate_bps"), &PewOpusEncoder::init,
                             DEFVAL(pew::opus::kDefaultBitrateBps));
        ClassDB::bind_method(D_METHOD("encode_f32", "pcm"), &PewOpusEncoder::encode_f32);
    }

private:
    pew::opus::VoipEncoder enc_;
};

class PewOpusDecoder : public RefCounted {
    GDCLASS(PewOpusDecoder, RefCounted)

public:
    bool init() { return dec_.init(nullptr); }

    PackedFloat32Array decode_f32(const PackedByteArray& packet) {
        PackedFloat32Array out;
        const auto pcm = dec_.decode_f32(packet.ptr(), static_cast<std::size_t>(packet.size()));
        if (pcm.empty()) return out;
        out.resize(static_cast<int64_t>(pcm.size()));
        std::memcpy(out.ptrw(), pcm.data(), pcm.size() * sizeof(float));
        return out;
    }

    PackedFloat32Array decode_plc_f32() {
        PackedFloat32Array out;
        std::int16_t s16[pew::opus::kFrameSamples] = {};
        const std::size_t n = dec_.decode_plc_s16(s16, pew::opus::kFrameSamples);
        if (n == 0) return out;
        out.resize(static_cast<int64_t>(n));
        float* dst = out.ptrw();
        for (std::size_t i = 0; i < n; ++i) dst[i] = static_cast<float>(s16[i]) / 32768.0f;
        return out;
    }

protected:
    static void _bind_methods() {
        ClassDB::bind_method(D_METHOD("init"), &PewOpusDecoder::init);
        ClassDB::bind_method(D_METHOD("decode_f32", "packet"), &PewOpusDecoder::decode_f32);
        ClassDB::bind_method(D_METHOD("decode_plc_f32"), &PewOpusDecoder::decode_plc_f32);
    }

private:
    pew::opus::VoipDecoder dec_;
};

void initialize_pew_opus_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) return;
    GDREGISTER_CLASS(PewOpusEncoder);
    GDREGISTER_CLASS(PewOpusDecoder);
}

void uninitialize_pew_opus_module(ModuleInitializationLevel p_level) {
    (void)p_level;
}

}  // namespace godot

extern "C" {
GDExtensionBool GDE_EXPORT pew_opus_library_init(
    GDExtensionInterfaceGetProcAddress p_get_proc_address,
    const GDExtensionClassLibraryPtr p_library,
    GDExtensionInitialization* r_initialization) {
    godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);
    init_obj.register_initializer(godot::initialize_pew_opus_module);
    init_obj.register_terminator(godot::uninitialize_pew_opus_module);
    init_obj.set_minimum_library_initialization_level(godot::MODULE_INITIALIZATION_LEVEL_SCENE);
    return init_obj.init();
}
}
