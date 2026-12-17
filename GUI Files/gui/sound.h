// Small synthesized sounds (no sound files needed). Plays on Windows; silent elsewhere.
#pragma once
#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#endif
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <initializer_list>

enum class Sfx { Move, Win, Lose, Draw };

// Builds an 8-bit mono WAV in memory from a list of notes.
inline std::string makeWav(std::initializer_list<int> notes, double seconds) {
    const int rate = 22050, each = int(rate * seconds);
    std::string data;
    for (int hz : notes)
        for (int i = 0; i < each; ++i) {
            const double fade = 1.0 - double(i) / each;
            data += char(128 + 55 * fade * std::sin(6.283185307 * hz * i / rate));
        }
    std::string out = "RIFF";
    auto put = [&out](uint32_t v, int bytes) { while (bytes--) { out += char(v & 255); v >>= 8; } };
    put(36 + uint32_t(data.size()), 4);
    out += "WAVEfmt ";
    put(16, 4); put(1, 2); put(1, 2); put(rate, 4); put(rate, 4); put(1, 2); put(8, 2);
    out += "data";
    put(uint32_t(data.size()), 4);
    return out + data;
}

inline void playSound(Sfx s) {
    // static: the buffers must stay alive while Windows plays them
    static const std::string sounds[4] = {
        makeWav({660}, 0.07), makeWav({523, 659, 784, 1047}, 0.13),
        makeWav({392, 330, 262}, 0.18), makeWav({440, 440}, 0.14)};
#ifdef _WIN32
    PlaySoundA(sounds[int(s)].data(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
#else
    (void)sounds; (void)s;
#endif
}
