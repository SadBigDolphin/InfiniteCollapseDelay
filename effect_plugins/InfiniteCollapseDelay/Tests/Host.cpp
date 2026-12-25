#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "../Source/Parameters.h"
#include <iostream>
using namespace juce;
void check(bool ok, String message)
{
    if (!ok)
        throw std::runtime_error(message.toStdString());
}
struct Tempo : AudioPlayHead
{
    double bpm = 120;
    Optional<PositionInfo> getPosition() const override
    {
        PositionInfo result;
        result.setBpm(bpm);
        result.setIsPlaying(true);
        return result;
    }
};
int main(int argc, char **argv)
try
{
    ScopedJuceInitialiser_GUI gui;
    check(argc == 3, "Pass bundle and output directory");
    File root = File::getCurrentWorkingDirectory();
    File out = root.getChildFile(argv[2]);
    VST3PluginFormat format;
    OwnedArray<PluginDescription> found;
    format.findAllTypesForFile(found, root.getChildFile(argv[1]).getFullPathName());
    check(found.size() == 1 && found[0]->name == "Infinite Collapse Delay", "VST3 scan failed");
    String error;
    Tempo clock;
    auto instance = format.createInstanceFromDescription(*found[0], 48000, 257, error);
    check(instance != nullptr, error);
    auto &effect = *instance;
    effect.setPlayHead(&clock);
    auto apply = [&](icd::Settings values)
    {
        for (int k = 0; k < icd::count; ++k)
        {
            auto &d = icd::definitions[k];
            auto value = std::pow((values[k] - d.low) / (d.high - d.low), d.skew);
            int matches = 0;
            for (auto *p : effect.getParameters())
                if (p->getName(128) == String(d.name))
                {
                    p->setValueNotifyingHost(value);
                    matches++;
                }
            check(matches == 1, String("Host parameter: ") + d.name);
        }
    };
    constexpr int frames = 48000 * 8;
    for (int section = 0; section < 3; ++section)
    {
        String title = section == 0 ? "Shoegaze" : section == 1 ? "Blackgaze" : "Ruins";
        clock.bpm = section == 1 ? 180 : 80;
        MemoryBlock raw;
        check(out.getChildFile(section == 0 ? "Clean.raw" : "Heavy.raw").loadFileAsData(raw) &&
                  raw.getSize() == frames * 8,
              "Missing phrase");
        AudioBuffer<float> reel(2, frames * 2);
        auto *samples = static_cast<const float *>(raw.getData());
        for (int j = 0; j < 2; ++j)
        {
            auto s = icd::patch(section == 0 ? 0 : section == 1 ? 5 : 7);
            if (j == 0)
                s[icd::mix] = 0;
            apply(s);
            effect.setPlayConfigDetails(2, 2, 48000, 257);
            effect.prepareToPlay(48000, 257);
            check(effect.getLatencySamples() == 0, "Dry latency");
            AudioBuffer<float> data(2, frames);
            for (int i = 0; i < frames; ++i)
                for (int c = 0; c < 2; ++c)
                    data.setSample(c, i, samples[2 * i + c]);
            MidiBuffer events;
            for (int start = 0; start < frames; start += 257)
            {
                AudioBuffer<float> slice(data.getArrayOfWritePointers(), 2, start, std::min(257, frames - start));
                effect.processBlock(slice, events);
            }
            float delta = 0;
            for (int i = 0; i < frames; ++i)
                for (int c = 0; c < 2; ++c)
                {
                    float x = data.getSample(c, i);
                    check(std::isfinite(x) && std::abs(x) < 3, "Render overflow");
                    delta = std::max(delta, std::abs(x - samples[2 * i + c]));
                }
            std::cout << title << " delta " << delta << " tail " << data.getRMSLevel(0, 300000, 80000)
                      << std::endl;
            check(j ? delta > .02f : delta < .0001f, "Unexpected wet/dry result");
            if (j)
                check(data.getRMSLevel(0, 300000, 80000) > 1.e-5f, "Tail missing");
            auto gain = .115f / data.getRMSLevel(0, 0, 240000);
            data.applyGain(gain);
            data.applyGainRamp(frames - 12000, 12000, 1, 0);
            for (int c = 0; c < 2; ++c)
                reel.copyFrom(c, j * frames, data, c, 0, frames);
            effect.releaseResources();
        }
        reel.applyGain(std::min(1.f, .89f / reel.getMagnitude(0, frames * 2)));
        std::unique_ptr<OutputStream> stream = out.getChildFile(title + ".wav").createOutputStream();
        check(stream && stream->setPosition(0), "WAV creation");
        static_cast<FileOutputStream *>(stream.get())->truncate();
        auto writer = WavAudioFormat().createWriterFor(
            stream, AudioFormatWriterOptions().withSampleRate(48000).withNumChannels(2).withBitsPerSample(24));
        check(writer && writer->writeFromAudioSampleBuffer(reel, 0, frames * 2), "WAV render");
    }
    effect.setPlayHead(nullptr);
    std::cout << "VST3 host OK" << std::endl;
    return 0;
}
catch (const std::exception &e)
{
    std::cerr << e.what() << std::endl;
    return 1;
}
