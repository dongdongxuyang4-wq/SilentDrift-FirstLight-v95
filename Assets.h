#pragma once
#include <windows.h>
#include <cstdint>
#include <span>

enum class Picture : WORD {
    Homeward = 65001,
    HomewardRest = 65002,
    HeroForward = 65003,
    HeroFrontRest = 65004,
#define PICTURE(pack, name, id) name = id,
#define SCORE(pack, name, id)
#define MOVIE(pack, name, id)
#define PCM(pack, name, id)
#include "Assets.inc"
#undef PCM
#undef MOVIE
#undef SCORE
#undef PICTURE
};

enum class MusicCue {
#define PICTURE(pack, name, id)
#define SCORE(pack, name, id) name = id - 1000,
#define MOVIE(pack, name, id)
#define PCM(pack, name, id)
#include "Assets.inc"
#undef PCM
#undef MOVIE
#undef SCORE
#undef PICTURE
    Count
};

inline std::span<const uint8_t> embeddedResource(WORD id) {
    const auto module = GetModuleHandleW(nullptr);
    const auto entry = FindResourceW(module, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!entry) return {};
    const auto loaded = LoadResource(module, entry);
    if (!loaded) return {};
    const auto* data = static_cast<const uint8_t*>(LockResource(loaded));
    return data ? std::span<const uint8_t>(data, SizeofResource(module, entry)) : std::span<const uint8_t>{};
}
