#pragma once
// Minimal typed native invoker on top of the official Script Hook V runtime
// (nativeInit / nativePush64 / nativeCall). Must only be called from the
// Script Hook V script fiber (game thread).
#include "game/ShvApi.hpp"

#include <cstdint>
#include <cstring>
#include <type_traits>

namespace native {

using Any = std::uint32_t;
using Hash = std::uint32_t;
using Entity = int;
using Player = int;
using Ped = int;
using Vehicle = int;
using Object = int;
using Cam = int;
using Blip = int;
using ScrHandle = int;

// Script Hook V vector layout: three floats, each padded to 8 bytes.
#pragma warning(push)
#pragma warning(disable : 4324) // padding is the point
struct Vector3 {
    alignas(8) float x;
    alignas(8) float y;
    alignas(8) float z;
};
#pragma warning(pop)
static_assert(sizeof(Vector3) == 24);

template <class T>
inline void push(T value) {
    static_assert(sizeof(T) <= sizeof(std::uint64_t), "native argument too large");
    static_assert(std::is_trivially_copyable_v<T>);
    std::uint64_t raw = 0;
    std::memcpy(&raw, &value, sizeof(T));
    nativePush64(raw);
}

template <class R, class... Args>
inline R invoke(std::uint64_t hash, Args... args) {
    nativeInit(hash);
    (push(args), ...);
    if constexpr (std::is_void_v<R>) {
        nativeCall();
    } else {
        static_assert(std::is_trivially_copyable_v<R>);
        return *reinterpret_cast<R*>(nativeCall());
    }
}

} // namespace native
