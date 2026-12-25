#pragma once
#include "Parameters.h"
#include <algorithm>
#include <vector>
#include <cstdint>

namespace icd
{
class Engine
{
    static constexpr float tau = 6.283185307f;
    static float lerp(float a, float b, float t) noexcept { return a + (b - a) * t; }
    struct Ring
    {
        std::vector<float> data;
        int pos = 0;
        void prepare(int n) { data.resize(n + 4); }
        void clear()
        {
            std::fill(data.begin(), data.end(), 0.f);
            pos = 0;
        }
        float tap(double samples) const noexcept
        {
            int i = int(samples), a = pos - i;
            if (a < 0)
                a += int(data.size());
            int b = a == 0 ? int(data.size()) - 1 : a - 1;
            return lerp(data[a], data[b], float(samples - i));
        }
        void push(float v) noexcept
        {
            data[pos] = v;
            if (++pos == int(data.size()))
                pos = 0;
        }
    };
    struct Head
    {
        double length = 0, phase = 0;
        float read(const Ring &line, float reverse, float &direct) noexcept
        {
            direct = line.tap(length);
            // Two half-window-offset grains. Their complementary Hann weights sum to one.
            const double other = phase < .5 ? phase + .5 : phase - .5;
            float result = direct;
            if (reverse > 0)
            {
                const float w = .5f - .5f * std::cos(float(phase) * tau);
                float rev = lerp(line.tap(1 + 2 * other * length), line.tap(1 + 2 * phase * length), w);
                result = lerp(direct, rev, reverse);
            }
            phase += 1 / length;
            if (phase >= 1)
                phase -= 1;
            return result;
        }
    };
    struct Channel
    {
        Ring history, mod, scat[5];
        Head current, next;
        float fade = 1, bass = 0, treble = 0, colour = 0, midLow = 0, midHigh = 0, noise = 0, target = 0;
        uint32_t seed = 0;
        int noiseClock = 0;
        void clear(int c)
        {
            history.clear();
            mod.clear();
            for (auto &a : scat)
                a.clear();
            current = next = {};
            fade = 1;
            bass = treble = colour = midLow = midHigh = noise = target = 0;
            seed = 35262u + uint32_t(c) * 101u;
            noiseClock = 0;
        }
        float read(double duration, float step, float rev, float &direct) noexcept
        {
            if (current.length == 0)
                current.length = duration;
            if (fade >= 1 && std::abs(current.length - duration) > .002)
            {
                next = {duration, current.phase};
                fade = 0;
            }
            float v = current.read(history, rev, direct);
            if (fade < 1)
            {
                float dry;
                v = lerp(v, next.read(history, rev, dry), fade);
                direct = lerp(direct, dry, fade);
                fade += step;
                if (fade >= 1)
                    current = next;
            }
            return v;
        }
    };
    Channel line[2];
    Settings s{};
    std::array<float, 6> mode{};
    double sr = 48000, slow = 0, fast = 0;
    float env = 0, glide = 0, rise = 0, midA = 0, midB = 0, meter = 0;
    bool fresh = true;
    float pole(float f) const noexcept { return 1 - std::exp(-tau * f / float(sr)); }
    static float saturate(float x, float amount) noexcept { return x / std::sqrt(1 + x * x * amount * amount); }

  public:
    void prepare(double sampleRate, int /*maxBlock*/)
    {
        sr = sampleRate;
        glide = pole(12);
        rise = pole(.85f);
        midA = pole(340);
        midB = pole(3900);
        for (auto &ch : line)
        {
            ch.history.prepare(int(8 * sr) + 4);
            ch.mod.prepare(int(.04 * sr));
            for (auto &a : ch.scat)
                a.prepare(int(.055 * sr));
        }
        reset();
    }
    void reset()
    {
        for (int c = 0; c < 2; ++c)
            line[c].clear(c);
        fresh = true;
        slow = fast = env = meter = 0;
    }
    int latencySamples() const noexcept { return 0; }
    double tailSeconds(const Settings &p, double bpm) const noexcept
    {
        if (p[hold] > .5f)
            return 3600;
        auto t = std::max(seconds(p, bpm, 0), seconds(p, bpm, 1));
        auto gain = std::max(.001, .94 * (p[swell] > .5f ? .98 : .01 * p[feedback]));
        return (t * (int(p[algorithm]) == backwards ? 2 : 1) + .28) *
               (1 + std::ceil(std::log(.001) / std::log(gain)));
    }
    static double seconds(const Settings &p, double bpm, int c) noexcept
    {
        bool right = c == 1 && p[linked] < .5f;
        auto d = std::clamp(int(p[right ? divisionR : divisionL]), 0, 13);
        return std::clamp(p[sync] > .5f ? beats[d] * 60 / ((bpm > 0 && std::isfinite(bpm)) ? bpm : 120)
                                        : p[right ? timeR : timeL] * .001,
                          .01, 4.);
    }
    float level() const noexcept { return meter; }
    // In-place mono/stereo. A null right channel means mono output.
    void process(float *left, float *right, int n, const Settings &target, double bpm) noexcept
    {
        if (n <= 0)
            return;
        const int chosen = std::clamp(int(target[algorithm]), 0, 5);
        double times[2] = {sr * seconds(target, bpm, 0), sr * seconds(target, bpm, 1)};
        if (fresh)
        {
            s = target;
            mode.fill(0);
            mode[chosen] = 1;
            fresh = false;
        }
        const float step = 1.f / float(sr * .025), fs = float(sr);
        float hp = 0, lp = 0, bright = 0, att = 0, rel = 0, inGain = 1, outGain = 1;
        for (int i = 0; i < n; ++i)
        {
            for (int k = 0; k < count; ++k)
            {
                const float diff = target[k] - s[k];
                auto moved = s[k] + diff * (k == swell ? rise : glide);
                s[k] = (std::abs(diff) < .00001f || moved == s[k]) ? target[k] : moved;
            }
            for (int m = 0; m < 6; ++m)
            {
                auto targetMode = float(m == chosen);
                auto moved = mode[m] + glide * (targetMode - mode[m]);
                mode[m] = (moved == mode[m] || std::abs(targetMode - mode[m]) < .00001f) ? targetMode : moved;
            }
            const float ice = mode[blizzard], dust = mode[ruins], tape = mode[velvet];
            if (i % 16 == 0)
            {
                hp = pole(s[lowCut] + 85 * ice + 60 * dust);
                lp = pole(s[highCut] * (1 - .28f * tape - .45f * dust));
                bright = pole(1100 * std::exp(.028f * s[tone]));
                att = pole(1000 / (tau * s[attack]));
                rel = pole(1000 / (tau * s[release]));
                inGain = std::exp(.11512925f * s[input]);
                outGain = std::exp(.11512925f * s[output]);
            }
            float dry[2] = {left[i], right ? right[i] : left[i]};
            float wet[2], feed[2], direct[2];
            const float activity = inGain * std::max(std::abs(dry[0]), std::abs(dry[1]));
            env += (activity - env) * (activity > env ? att : rel);
            const float ducking = .01f * s[duck] * env / (env + .055f);
            const float amount = lerp(.01f * s[collapse], 1, s[swell] * .86f);
            const float movement = lerp(.01f * s[drift], 1, s[swell] * .58f);
            const float repeats = .94f * lerp(.01f * s[feedback], .98f, s[swell] * .81f);
            slow += s[rate] / sr;
            if (slow >= 1)
                slow -= 1;
            fast += 5.17 / sr;
            if (fast >= 1)
                fast -= 1;
            for (int c = 0; c < 2; ++c)
            {
                auto &ch = line[c];
                auto v = ch.read(times[c], step, mode[backwards], direct[c]);
                ch.bass += hp * (v - ch.bass);
                v -= ch.bass;
                ch.colour += bright * (v - ch.colour);
                ch.midLow += midA * (ch.colour - ch.midLow);
                ch.midHigh += midB * (ch.colour - ch.midHigh);
                wet[c] = (ch.colour - .54f * ice * ducking * (ch.midHigh - ch.midLow)) * (1 - .92f * ducking);

                ch.treble += lp * (v - ch.treble);
                float scattered = ch.treble;
                constexpr float lengths[2][5] = {{7.1f, 13.1f, 16.7f, 23.9f, 37.1f},
                                                 {5.7f, 11.9f, 18.1f, 27.1f, 39.7f}};
                const float g = .30f + .004f * s[density] + .06f * mode[dissolve] - .08f * ice;
                for (int j = 0; j < 5; ++j)
                {
                    auto &a = ch.scat[j];
                    float y = a.tap(lengths[c][j] * fs * .001f * (.26f + .011f * s[size])) - g * scattered;
                    a.push(scattered + g * y);
                    scattered = y;
                }
                v = lerp(ch.treble, scattered, amount * (1 - .23f * mode[crystal]));
                if (--ch.noiseClock <= 0)
                {
                    ch.seed = 1664525u * ch.seed + 1013904223u;
                    ch.target = float(ch.seed) / 2147483648.f - 1;
                    ch.noiseClock = int(fs * (.35f - .24f * dust));
                }
                ch.noise += (ch.target - ch.noise) * 12 / fs;
                const float offset =
                    std::sin(tau * float(slow) + 1.9f * c) +
                    (.0018f * s[flutter] + .065f * tape + .13f * dust) * std::sin(tau * float(fast) + 2.1f * c) +
                    (.01f * s[wander] + .8f * dust) * ch.noise;
                ch.mod.push(v);
                const float depth = movement * (.0025f + .002f * tape + .004f * dust - .0014f * mode[crystal]);
                float shifted = ch.mod.tap(1 + fs * depth * (3.35f + offset));
                feed[c] = saturate(shifted, .38f + .034f * s[drive] + .7f * tape + 2 * dust);
            }
            const float ping = s[pingPong], swap = lerp(.01f * s[cross], 1, ping);
            const float side = .005f * s[width] * (wet[0] - wet[1]), centre = .5f * (wet[0] + wet[1]);
            for (int c = 0; c < 2; ++c)
            {
                float source = lerp(dry[c], c == 0 ? .5f * (dry[0] + dry[1]) : 0.f, ping);
                float write = inGain * source + repeats * lerp(feed[c], feed[1 - c], swap);
                line[c].history.push(lerp(write, direct[c], s[hold]));
                float space = centre + (right ? (c == 0 ? side : -side) : 0.f);
                float result = outGain * lerp(inGain * dry[c], space, .01f * s[mix]);
                if (c == 0 || right)
                    (c == 0 ? left : right)[i] = lerp(result, dry[c], s[bypass]);
            }
            meter = std::max(meter * (1 - 6 / fs), std::max(std::abs(wet[0]), std::abs(wet[1])));
        }
    }
};
} // namespace icd
