#pragma once
#include <array>
#include <atomic>
#include <cmath>

namespace icd
{
enum Key
{
    algorithm,
    timeL,
    feedback,
    collapse,
    drift,
    tone,
    width,
    duck,
    mix,
    sync,
    divisionL,
    linked,
    timeR,
    divisionR,
    cross,
    pingPong,
    lowCut,
    highCut,
    size,
    density,
    rate,
    flutter,
    wander,
    drive,
    attack,
    release,
    input,
    output,
    lockMix,
    hold,
    swell,
    bypass,
    count
};
enum Mode
{
    crystal,
    velvet,
    dissolve,
    blizzard,
    backwards,
    ruins
};
struct Definition
{
    const char *id;
    const char *name;
    float initial;
    const char *description;
    float low = 0, high = 100, step = .1f, skew = 1;
    const char *unit = "%";
    const char *options = nullptr; // empty for switches
};
inline constexpr char notes[] = "1/32|1/16T|1/16|1/8T|1/16D|1/8|1/4T|1/8D|1/4|1/2T|1/4D|1/2|1/2D|1/1";
inline constexpr double beats[] = {.125, 1. / 6, .25, 1. / 3, .375, .5, 2. / 3, .75, 1, 4. / 3, 1.5, 2, 3, 4};
constexpr Definition toggle(const char *id, const char *name, bool on, const char *help)
{
    return {id, name, float(on), help, 0, 1, 1, 1, "", ""};
}
inline constexpr std::array<Definition, count> definitions{
    {{"algorithm", "Algorithm", dissolve, "Select a delay character.", 0, 5, 1, 1, "",
      "Crystal|Velvet|Dissolve|Blizzard|Backwards|Ruins"},
     {"time", "Time", 562.5f, "Free delay for left or both channels.", 10, 4000, .1f, .38f, "ms"},
     {"feedback", "Feedback", 69, "Increase the number of repeats."},
     {"collapse", "Collapse", 72, "Diffuse successive echoes without moving the first tap."},
     {"drift", "Drift", 24, "Increase pitch movement in the feedback loop."},
     {"tone", "Tone", 64, "Brighten the wet signal."},
     {"width", "Width", 115, "Scale stereo side level on the wet path.", 0, 150},
     {"duck", "Duck", 15, "Attenuate echoes while playing."},
     {"mix", "Mix", 39, "Fade from dry to fully wet."},
     toggle("sync", "Sync", true, "Use tempo divisions instead of milliseconds."),
     {"division", "Division", 7, "Tempo division for left or both channels.", 0, 13, 1, 1, "", notes},
     toggle("linked", "Link Times", true, "Use the left time on both channels."),
     {"rightTime", "Right Time", 375, "Free right delay when unlinked.", 10, 4000, .1f, .38f, "ms"},
     {"rightDivision", "Right Division", 5, "Tempo division on the unlinked right channel.", 0, 13, 1, 1, "",
      notes},
     {"cross", "Cross Feedback", 14, "Send more repeats across to the opposite side."},
     toggle("pingPong", "Ping Pong", false, "Feed the left side first and alternate channels."),
     {"lowCut", "Low Cut", 145, "Remove bass from echoes.", 20, 1200, 1, .48f, "Hz"},
     {"highCut", "High Cut", 7600, "Raise the upper cutoff of the feedback path.", 1000, 20000, 1, .55f, "Hz"},
     {"size", "Diffusion Size", 63, "Lengthen the all-pass delays."},
     {"density", "Density", 68, "Increase scattering within each diffusion stage."},
     {"rate", "Wow Rate", .31f, "Increase slow modulation speed.", .04f, 2, .01f, .5f, "Hz"},
     {"flutter", "Flutter", 12, "Add fast tape fluctuation to Drift."},
     {"wander", "Wander", 26, "Increase independent random pitch motion."},
     {"drive", "Saturation", 18, "Increase soft compression inside the loop."},
     {"attack", "Duck Attack", 6, "Slow down ducking onset.", .5f, 100, .1f, .4f, "ms"},
     {"release", "Duck Release", 210, "Lengthen ducking recovery.", 30, 2000, 1, .5f, "ms"},
     {"input", "Input", 0, "Adjust pre-delay input gain.", -24, 12, .1f, 1, "dB"},
     {"output", "Output", 0, "Adjust final level.", -24, 12, .1f, 1, "dB"},
     toggle("lockMix", "Mix Lock", false, "Keep the mix when selecting a preset."),
     toggle("hold", "Hold", false, "Recirculate the current buffer without new input."),
     toggle("swell", "Swell", false, "Temporarily raise diffusion, drift and feedback."),
     toggle("bypass", "Bypass", false, "Pass the original input.")}};
using Settings = std::array<float, count>;
inline Settings defaults()
{
    Settings result{};
    for (int i = 0; i < count; ++i)
        result[i] = definitions[i].initial;
    return result;
}
struct Display
{
    std::atomic<float> level{0}, bpm{120};
};
struct Preset
{
    const char *name;
    Mode mode;
    float milliseconds, division, repeats, blur, motion, colour, spread, ducking, blend, bass, treble, dirt;
};
inline constexpr Preset presets[]{
    {"Flowers in Static", dissolve, 562.5f, 7, 69, 72, 24, 64, 115, 15, 39, 145, 7600, 18},
    {"Pale September", crystal, 375, 7, 38, 15, 7, 89, 125, 12, 24, 95, 16500, 0},
    {"Strawberry Haze", velvet, 420, -1, 58, 46, 42, 66, 105, 15, 32, 130, 6750, 32},
    {"Sleep Forever", dissolve, 680, -1, 86, 94, 31, 53, 135, 18, 45, 150, 5000, 27},
    {"Swallow the Sky", backwards, 900, 11, 54, 65, 19, 66, 126, 20, 40, 165, 6200, 20},
    {"White Funeral", blizzard, 250, 7, 52, 56, 8, 66, 118, 70, 30, 260, 4600, 12},
    {"Winter Cathedral", blizzard, 500, 8, 65, 80, 12, 57, 130, 65, 28, 245, 5300, 19},
    {"Everything Collapses", ruins, 850, -1, 82, 90, 68, 48, 134, 8, 38, 195, 4400, 60}};
inline Settings patch(int index)
{
    auto s = defaults();
    const auto &p = presets[index];
    s[algorithm] = float(p.mode);
    s[timeL] = p.milliseconds;
    s[sync] = float(p.division >= 0);
    if (s[sync])
        s[divisionL] = p.division;
    s[feedback] = p.repeats;
    s[collapse] = p.blur;
    s[drift] = p.motion;
    s[tone] = p.colour;
    s[width] = p.spread;
    s[duck] = p.ducking;
    s[mix] = p.blend;
    s[lowCut] = p.bass;
    s[highCut] = p.treble;
    s[drive] = p.dirt;
    return s;
}
} // namespace icd
