#include "../Source/Processor.h"
#include <iostream>
#include <set>

namespace icd
{
using namespace juce;
static void check(bool ok, String message)
{
    if (!ok)
        throw std::runtime_error(message.toStdString());
}
static var manifest()
{
    auto *root = new DynamicObject;
    root->setProperty("schemaVersion", 1);
    root->setProperty("plugin", JucePlugin_Name);
    root->setProperty("version", JucePlugin_VersionString);
    root->setProperty("kind", "effect");
    Array<var> items;
    auto numeric = [](float v) { return var(String(v, 4).getDoubleValue()); };
    for (auto &d : definitions)
    {
        auto *item = new DynamicObject;
        item->setProperty("id", d.id);
        item->setProperty("name", d.name);
        item->setProperty("type", !d.options ? "float" : *d.options ? "choice" : "bool");
        item->setProperty("default", !d.options   ? numeric(d.initial)
                                     : *d.options ? var(int(d.initial))
                                                  : var(d.initial != 0));
        item->setProperty("description", d.description);
        if (!d.options)
        {
            item->setProperty("min", numeric(d.low));
            item->setProperty("max", numeric(d.high));
            item->setProperty("step", numeric(d.step));
            item->setProperty("skew", numeric(d.skew));
            item->setProperty("unit", d.unit);
        }
        else if (*d.options)
        {
            Array<var> options;
            for (auto &o : StringArray::fromTokens(d.options, "|", ""))
                options.add(o);
            item->setProperty("choices", var(options));
        }
        items.add(var(item));
    }
    root->setProperty("parameters", var(items));
    return var(root);
}
static void parameters(Processor &p, File file, bool write)
{
    auto json = JSON::toString(manifest(), false, 6);
    if (write)
        check(file.replaceWithText(json + "\n"), "Export");
    auto doc = JSON::parse(file);
    check(JSON::toString(doc, false, 6) == json, "Manifest differs");
    auto &params = p.getParameters();
    check(params.size() == count, "Parameter count");
    std::set<String> ids, names;
    for (int i = 0; i < count; ++i)
    {
        auto &d = definitions[i];
        auto *r = p.state.getParameter(d.id);
        check(r && params[i] == r && r->getName(100) == d.name && ids.insert(d.id).second &&
                  names.insert(d.name).second,
              d.id);
        const auto &range = r->getNormalisableRange();
        check(std::abs(r->convertFrom0to1(r->getDefaultValue()) - d.initial) < .002f, d.id);
        if (!d.options)
        {
            check(range.start == d.low && range.end == d.high && range.interval == d.step &&
                      range.skew == d.skew && r->getLabel() == d.unit,
                  d.id);
            for (auto n : {0.f, .5f, 1.f})
            {
                auto value = r->convertFrom0to1(n);
                check(std::abs(value - (d.low + (d.high - d.low) * std::pow(n, 1.f / d.skew))) <=
                          d.step * .51f + .001f,
                      d.id);
                check(std::abs(r->convertFrom0to1(r->convertTo0to1(value)) - value) < .002f, d.id);
            }
        }
        else
        {
            if (*d.options)
                check(r->getAllValueStrings() == StringArray::fromTokens(d.options, "|", ""), d.id);
            else
                check(r->isBoolean(), d.id);
            for (int j = 0; j <= int(d.high); ++j)
                check(std::abs(r->convertFrom0to1(j / d.high) - j) < .0001f, d.id);
        }
    }
    std::cout << count << " parameters verified" << std::endl;
}
static void signal()
{
    Engine e;
    for (int sr : {44100, 48000, 96000, 192000})
    {
        e.prepare(sr, 257);
        auto s = defaults();
        s[sync] = s[feedback] = s[duck] = s[drift] = 0;
        s[mix] = s[width] = 100;
        s[timeL] = 100;
        std::vector<float> x(sr / 2), y(sr / 2);
        x[0] = .5f;
        e.process(x.data(), nullptr, int(x.size()), s, 120);
        for (int i = 0; i < sr / 10; ++i)
            check(std::abs(x[i]) < 1.e-7f, "Early impulse");
        check(x[sr / 10] > .05f, "Missing tap");
        e.reset();
        s[collapse] = 0;
        y[0] = .5f;
        e.process(y.data(), nullptr, int(y.size()), s, 120);
        check(x == y, "Collapse altered first tap");
        e.reset();
        s[sync] = 1;
        s[linked] = 0;
        s[divisionL] = 7;
        s[divisionR] = 5;
        x.assign(sr / 2, 0);
        y = x;
        x[0] = y[0] = .5f;
        e.process(x.data(), y.data(), int(x.size()), s, 180);
        check(x[sr / 4] > .05f && y[sr / 6] > .05f, "Tempo taps");
        e.reset();
        s[sync] = 0;
        s[linked] = 1;
        s[feedback] = 60;
        s[pingPong] = 1;
        x.assign(sr / 2, 0);
        y = x;
        x[0] = y[0] = .5f;
        e.process(x.data(), y.data(), int(x.size()), s, 120);
        check(x[sr / 10] > .05f && y[sr / 10] == 0 && y[sr / 5] > .005f, "Alternating feedback");
        e.reset();
        s[pingPong] = 0;
        s[feedback] = 0;
        s[algorithm] = float(backwards);
        x.assign(sr / 2, 0);
        x[sr / 40] = .5f;
        e.process(x.data(), nullptr, int(x.size()), s, 120);
        check(std::abs(x[3 * sr / 40 + 1]) > .01f, "Reverse grain");
    }
    e.prepare(48000, 257);
    std::array<float, 257> l{}, r{};
    auto s = defaults();
    s[feedback] = s[drive] = s[drift] = s[mix] = s[collapse] = 100;
    s[sync] = 0;
    s[timeL] = 20;
    float peak = 0, tail = 0;
    for (int j = 0; j < 3600; ++j)
    {
        s[algorithm] = float(std::min(j / 120, 5));
        s[hold] = float(j >= 800 && j < 1200);
        s[swell] = float(j > 700 && j < 1350);
        if (j == 1350)
            s[feedback] = 40;
        for (int i = 0; i < 257; ++i)
            l[i] = r[i] = j < 1000 ? float(.7 * std::sin(.5 * i + j)) : 0;
        e.process(l.data(), r.data(), 257, s, 0);
        for (auto *a : {&l, &r})
            for (float v : *a)
            {
                check(std::isfinite(v), "Unstable loop");
                peak = std::max(peak, std::abs(v));
                if (j >= 3550)
                    tail = std::max(tail, std::abs(v));
            }
    }
    std::cout << "Stress peak " << peak << ", residual " << tail << std::endl;
    check(peak < 3 && tail < 1.e-4f, "Tail did not decay");
}

static void instances(Processor &p, File out)
{
    Processor second;
    for (auto *proc : {&p, &second})
    {
        proc->setPlayConfigDetails(2, 2, 48000, 512);
        proc->prepareToPlay(48000, 512);
    }
    loadPatch(p.state, 5);
    auto original = p.read();
    MemoryBlock data;
    p.getStateInformation(data);
    loadPatch(p.state, 7);
    p.setStateInformation(data.getData(), int(data.getSize()));
    check(p.read() == original, "State recall");
    auto set = [&](Key k, float n) { p.state.getParameter(definitions[k].id)->setValueNotifyingHost(n); };
    set(mix, .25f);
    set(lockMix, 1);
    loadPatch(p.state, 0);
    check(std::abs(p.read()[mix] - 25) < .01f, "Mix Lock");
    set(lockMix, 0);
    loadPatch(p.state, 0);
    auto initial = second.read();
    AudioBuffer<float> a(2, 512), b(2, 512);
    MidiBuffer m;
    for (int j = 0; j < 80; ++j)
    {
        a.clear();
        b.clear();
        if (j == 0)
            b.setSample(0, 0, .8f);
        if (j == 28)
        {
            p.reset();
            set(collapse, .45f);
        }
        p.processBlock(a, m);
        second.processBlock(b, m);
        check(a.getMagnitude(0, 512) == 0 && second.read() == initial, "Isolation");
        if (j == 35)
            check(b.getMagnitude(0, 512) > .01f, "State leaked into second delay line");
    }
    auto snap = [&](Component &component, String name)
    {
        auto image = component.createComponentSnapshot(component.getLocalBounds());
        FileOutputStream stream(out.getChildFile(name + ".png"));
        stream.setPosition(0);
        stream.truncate();
        check(PNGImageFormat().writeImageToStream(image, stream), "Snapshot");
    };
    auto editor = std::unique_ptr<AudioProcessorEditor>(p.createEditor());
    auto *panel = editor->getChildComponent(0);
    for (auto *child : editor->getChildren())
        if (child->findChildWithID("advanced"))
            panel = child;
    auto *toggle = dynamic_cast<Button *>(panel->findChildWithID("advanced"));
    check(toggle != nullptr, "Advanced button");
    bool found = false;
    for (auto *child : panel->getChildren())
        if (auto *dial = dynamic_cast<Slider *>(child); dial && dial->getName() == "Collapse")
            found = std::abs(dial->getValue() - 45) < .01;
    check(found, "Automation after reopen");
    ComboBox *menu = nullptr;
    for (auto *child : panel->getChildren())
        if (auto *box = dynamic_cast<ComboBox *>(child))
            menu = box;
    check(menu != nullptr && menu->getText() == "Custom", "Custom preset label");
    menu->setSelectedId(6, sendNotificationSync);
    check(int(p.read()[algorithm]) == blizzard && menu->getText() == presets[5].name, "Blizzard preset");
    menu->setSelectedId(1, sendNotificationSync);
    check(int(p.read()[algorithm]) == dissolve && menu->getText() == presets[0].name, "Default preset");
    snap(*editor, "Main");
    toggle->onClick();
    check(editor->getHeight() == 810, "Expanded layout");
    snap(*editor, "Advanced");
    editor->setSize(714, 567);
    snap(*editor, "Small");
    editor->setSize(1020, 810);
    toggle->onClick();
    check(editor->getHeight() == 598, "Closed layout");
    auto old = p.state.copyState();
    old.removeChild(old.getChildWithProperty("id", "collapse"), nullptr);
    AudioProcessor::copyXmlToBinary(*old.createXml(), data);
    set(collapse, .05f);
    p.setStateInformation(data.getData(), int(data.getSize()));
    check(std::abs(p.read()[collapse] - definitions[collapse].initial) < .01f, "Missing parameter default");
    std::cout << "State, automation, instance isolation and editors OK" << std::endl;
}
} // namespace icd
int main(int argc, char **argv)
try
{
    juce::ScopedJuceInitialiser_GUI gui;
    auto root = juce::File::getCurrentWorkingDirectory();
    auto out = root.getChildFile("build/effect_plugins/InfiniteCollapseDelay/checks");
    out.createDirectory();
    icd::Processor p;
    icd::parameters(p, root.getChildFile("effect_plugins/InfiniteCollapseDelay/parameters.json"),
                    argc == 2 && juce::String(argv[1]) == "--export");
    icd::instances(p, out);
    icd::signal();
    return 0;
}
catch (const std::exception &e)
{
    std::cerr << e.what() << std::endl;
    return 1;
}
