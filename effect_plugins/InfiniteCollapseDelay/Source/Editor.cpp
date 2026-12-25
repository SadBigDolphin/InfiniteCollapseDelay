#include "Processor.h"
#include <Eclipse.h>

namespace icd
{
using namespace juce;
namespace
{
const Colour night(0xff101321), panel(0xff191c30), edge(0xff373c57), ink(0xfff5f0fa), dim(0xffbabcd6),
    rose(0xffffabaf), blue(0xffa2bcff);
Font face(float h, bool bold = false)
{
    return Font(FontOptions("Segoe UI", h, bold ? Font::bold : Font::plain));
}
void text(Graphics &g, String label, Rectangle<int> area, float height, Colour colour, bool bold = false,
          int align = Justification::centred)
{
    g.setFont(face(height, bold));
    g.setColour(colour);
    g.drawText(label, area, align, false);
}
struct Skin : LookAndFeel_V4
{
    Skin()
    {
        setColour(ComboBox::backgroundColourId, panel);
        setColour(ComboBox::outlineColourId, edge);
        setColour(ComboBox::textColourId, ink);
        setColour(ComboBox::arrowColourId, rose);
        setColour(PopupMenu::backgroundColourId, night);
        setColour(PopupMenu::textColourId, ink);
        setColour(PopupMenu::highlightedBackgroundColourId, edge);
        setColour(PopupMenu::highlightedTextColourId, rose);
    }
    Font getComboBoxFont(ComboBox &) override { return face(16, true); }
    Font getTextButtonFont(TextButton &, int) override { return face(15, true); }
    void drawButtonBackground(Graphics &g, Button &b, const Colour &, bool over, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced(.6f);
        const bool on = b.getToggleState();
        g.setColour(on ? rose.withAlpha(.15f) : over || down ? edge : panel);
        g.fillRoundedRectangle(r, 6);
        g.setColour(on ? rose : over ? dim : edge);
        g.drawRoundedRectangle(r, 6, 1);
    }
};

class Dial final : public Slider
{
  public:
    Dial(State &state, int index, String label, bool compact)
        : Slider(RotaryHorizontalVerticalDrag, NoTextBox), key(index), title(label), small(compact)
    {
        auto d = definitions[key];
        setName(d.name);
        setTooltip(d.description);
        bind = std::make_unique<State::SliderAttachment>(state, d.id, *this);
        setMouseDragSensitivity(d.options ? 180 : 245);
        setMouseCursor(MouseCursor::UpDownResizeCursor);
    }
    void paint(Graphics &g) override
    {
        const auto d = definitions[key];
        auto accent = key == collapse || key == mix ? rose : blue;
        const auto value = float(getValue());
        const auto f = float(valueToProportionOfLength(value));
        String v = d.options ? getTextFromValue(value)
                             : String(value, d.step < .1f ? 2
                                             : d.step < 1 ? 1
                                                          : 0) +
                                   (String(d.unit) == "%" ? "" : " ") + d.unit;
        const auto w = getWidth(), h = getHeight();
        if (small)
        {
            text(g, title, {0, 1, w, 18}, 14, dim, true);
            text(g, v, {0, 20, w, 20}, 16, ink);
            g.setColour(edge);
            g.fillRoundedRectangle(12, 48, float(w - 24), 3, 1.5f);
            float end = f * (w - 24);
            g.setColour(accent);
            g.fillRoundedRectangle(12, 48, end, 3, 1.5f);
            g.fillEllipse(8 + end, 45.5f, 8, 8);
            return;
        }
        float x = w * .5f, y = 68, r = 35;
        float start = -2.38f, end = 2.38f, theta = start + f * (end - start);
        auto arc = [&](float angle, Colour colour)
        {
            Path p;
            p.addCentredArc(x, y, r, r, 0, start, angle, true);
            g.setColour(colour);
            g.strokePath(p, PathStrokeType(3.6f, PathStrokeType::curved, PathStrokeType::rounded));
        };
        arc(end, edge);
        arc(theta, accent);
        for (int i = 0; i <= 10; ++i)
        {
            float t = start + (end - start) * i / 10;
            g.setColour(i <= 10 * f ? accent : edge.brighter(.2f));
            g.fillEllipse(x + 41 * std::sin(t) - 1, y - 41 * std::cos(t) - 1, 2, 2);
        }
        g.setColour(Colours::black.withAlpha(.5f));
        g.fillEllipse(x - 30, y - 27, 60, 60);
        g.setGradientFill(ColourGradient(Colour(0xff444962), x, y - 29, Colour(0xff171927), x, y + 29, false));
        g.fillEllipse(x - 29, y - 29, 58, 58);
        g.setColour(isMouseOverOrDragging() ? accent : Colour(0xff535872));
        g.drawEllipse(x - 29, y - 29, 58, 58, 1.1f);
        g.setColour(accent);
        g.drawLine(x + 16 * std::sin(theta), y - 16 * std::cos(theta), x + 26 * std::sin(theta),
                   y - 26 * std::cos(theta), 3);
        text(g, title, {0, 0, w, 21}, 16, key == collapse ? rose : ink, true);
        text(g, v, {0, h - 25, w, 24}, 16, accent, true);
    }

  private:
    int key;
    String title;
    bool small;
    std::unique_ptr<State::SliderAttachment> bind;
};

class Eclipse final : public Slider, private Timer
{
  public:
    Eclipse(State &s, Display &data)
        : Slider(RotaryVerticalDrag, NoTextBox), display(data), bind(s, "collapse", *this)
    {
        setMouseCursor(MouseCursor::UpDownResizeCursor);
        setTooltip("Drag the eclipse vertically to diffuse successive echoes.");
        setName("Collapse eclipse");
        startTimerHz(24);
    }
    void paint(Graphics &g) override
    {
        const float f = float(getValue() * .01), center = getWidth() * .5f;
        const float radius = 57 + f * 16 + peak * 8;
        ColourGradient halo(rose.withAlpha(.06f + .11f * f + .15f * peak), center, center, rose.withAlpha(0.f),
                            center + radius, center, true);
        halo.addColour(.55, rose.withAlpha(0.f));
        halo.addColour(.74, rose.withAlpha(.15f * f + peak * .35f));
        g.setGradientFill(halo);
        g.fillEllipse(center - radius, center - radius, 2 * radius, 2 * radius);
        if (isMouseOverOrDragging())
        {
            g.setColour(night.withAlpha(.92f));
            g.fillRoundedRectangle(center - 66, center + 57, 132, 24, 5);
            text(g, "COLLAPSE   " + String(getValue(), 1) + "%", {0, int(center) + 57, getWidth(), 24}, 14, rose,
                 true);
        }
    }
    void mouseEnter(const MouseEvent &e) override
    {
        Slider::mouseEnter(e);
        repaint();
    }
    void mouseExit(const MouseEvent &e) override
    {
        Slider::mouseExit(e);
        repaint();
    }

  private:
    void timerCallback() override
    {
        float now = jlimit(0.f, 1.f, display.level.load() * 3);
        if (std::abs(now - peak) > .003f)
        {
            peak = now;
            repaint();
        }
    }
    Display &display;
    float peak = 0;
    State::SliderAttachment bind;
};

class Panel final : public Component, private Timer
{
  public:
    static constexpr int baseWidth = 1020, baseHeight = 598, openHeight = 810;
    Panel(State &s, Display &data, std::function<void(bool)> resize)
        : state(s), display(data), eclipse(s, data), expand(std::move(resize))
    {
        setLookAndFeel(&skin);
        art = ImageCache::getFromMemory(EclipseArt::Eclipse_png, EclipseArt::Eclipse_pngSize);
        addAndMakeVisible(eclipse);
        eclipse.setBounds(425, 100, 170, 170);
        auto addButton = [&](TextButton &b, String label, int x, int y, int w, int h)
        {
            addAndMakeVisible(b);
            b.setButtonText(label);
            b.setBounds(x, y, w, h);
            b.setColour(TextButton::textColourOffId, dim);
            b.setColour(TextButton::textColourOnId, rose);
            b.setMouseCursor(MouseCursor::PointingHandCursor);
        };
        auto toggleButton = [&](int k, String label, int x, int y, int w)
        {
            addButton(buttons[k], label, x, y, w, 31);
            buttons[k].setClickingTogglesState(true);
            buttons[k].setTooltip(definitions[k].description);
            links[k] = std::make_unique<State::ButtonAttachment>(state, definitions[k].id, buttons[k]);
        };
        for (auto &p : presets)
            menu.addItem(p.name, menu.getNumItems() + 1);
        menu.setJustificationType(Justification::centred);
        addAndMakeVisible(menu);
        menu.setBounds(423, 15, 245, 34);
        menu.onChange = [this]
        {
            if (menu.getSelectedItemIndex() >= 0)
                select(menu.getSelectedItemIndex());
        };
        addButton(prev, "<", 382, 15, 34, 34);
        addButton(next, ">", 675, 15, 34, 34);
        prev.onClick = [this] { select((last + int(std::size(presets)) - 1) % int(std::size(presets))); };
        next.onClick = [this] { select((last + 1) % int(std::size(presets))); };
        toggleButton(bypass, "BYPASS", 889, 16, 103);
        toggleButton(lockMix, "MIX LOCK", 767, 16, 108);
        auto names = StringArray::fromTokens(definitions[algorithm].options, "|", "");
        for (int i = 0; i < 6; ++i)
        {
            addButton(modes[i], names[i].toUpperCase(), 27 + 162 * i, 346, 154, 34);
            modes[i].onClick = [this, i]
            {
                auto *p = state.getParameter("algorithm");
                p->beginChangeGesture();
                p->setValueNotifyingHost(p->convertTo0to1(float(i)));
                p->endChangeGesture();
                update();
            };
        }
        auto dial = [&](int k, String name, int col, int row)
        {
            bool small = row >= 0;
            knobs[k] = std::make_unique<Dial>(state, k, name, small);
            addAndMakeVisible(*knobs[k]);
            if (small)
                knobs[k]->setBounds(20 + 140 * col, 650 + row * 74, 140, 64);
            else
                knobs[k]->setBounds(14 + 124 * col, 396, 124, 130);
        };
        dial(timeL, "TIME", 0, -1);
        dial(divisionL, "TIME", 0, -1);
        dial(feedback, "FEEDBACK", 1, -1);
        dial(collapse, "COLLAPSE", 2, -1);
        dial(drift, "DRIFT", 3, -1);
        dial(tone, "TONE", 4, -1);
        dial(width, "WIDTH", 5, -1);
        dial(duck, "DUCK", 6, -1);
        dial(mix, "MIX", 7, -1);
        toggleButton(sync, "SYNC", 28, 553, 87);
        toggleButton(hold, "HOLD", 386, 553, 113);
        addButton(buttons[swell], "SWELL", 511, 553, 113, 31);
        buttons[swell].setTooltip(definitions[swell].description);
        buttons[swell].onStateChange = [this]
        {
            bool down = buttons[swell].isDown();
            if (press == down)
                return;
            press = down;
            auto *p = state.getParameter("swell");
            if (down)
                p->beginChangeGesture();
            p->setValueNotifyingHost(down ? 1.f : 0.f);
            if (!down)
                p->endChangeGesture();
        };
        addButton(advanced, "ADVANCED   +", 830, 553, 162, 31);
        advanced.setComponentID("advanced");
        advanced.onClick = [this]
        {
            expanded = !expanded;
            advanced.setButtonText(expanded ? "ADVANCED   -" : "ADVANCED   +");
            expand(expanded);
        };
        toggleButton(linked, "LINK TIMES", 26, 608, 136);
        toggleButton(pingPong, "PING PONG", 174, 608, 131);
        dial(timeR, "Right Time", 0, 0);
        dial(divisionR, "Right Time", 0, 0);
        dial(cross, "Cross Feedback", 1, 0);
        dial(lowCut, "Low Cut", 2, 0);
        dial(highCut, "High Cut", 3, 0);
        dial(size, "Diffusion Size", 4, 0);
        dial(density, "Density", 5, 0);
        dial(drive, "Saturation", 6, 0);
        dial(rate, "Wow Rate", 0, 1);
        dial(flutter, "Flutter", 1, 1);
        dial(wander, "Wander", 2, 1);
        dial(attack, "Duck Attack", 3, 1);
        dial(release, "Duck Release", 4, 1);
        dial(input, "Input", 5, 1);
        dial(output, "Output", 6, 1);
        update();
        startTimerHz(24);
    }
    ~Panel() override
    {
        if (press)
        {
            auto *p = state.getParameter("swell");
            p->setValueNotifyingHost(0);
            p->endChangeGesture();
        }
        setLookAndFeel(nullptr);
    }
    void paint(Graphics &g) override
    {
        g.fillAll(night);
        {
            Graphics::ScopedSaveState clip(g);
            g.reduceClipRegion(0, 64, baseWidth, 303);
            g.drawImageWithin(art, 0, 64, baseWidth, 268, RectanglePlacement::fillDestination);
            g.setGradientFill(ColourGradient(night.withAlpha(0.f), 0, 294, night, 0, 367, false));
            g.fillRect(0, 294, baseWidth, 73);
        }
        g.setColour(rose);
        g.drawEllipse(28, 17, 30, 30, 2);
        g.drawEllipse(34, 23, 18, 18, 1);
        g.drawLine(18, 39, 68, 25, 2);
        g.setColour(ink);
        g.setFont(Font(FontOptions("Georgia", 27, Font::italic)));
        g.drawText("Infinite Collapse", 79, 10, 215, 39, Justification::centredLeft);
        text(g, "D E L A Y", {255, 16, 83, 30}, 15, rose, true);
        text(g, "M E L A N C H O L Y    D O L P H I N", {81, 42, 240, 16}, 10, dim, true,
             Justification::centredLeft);
        g.setColour(edge);
        g.drawHorizontalLine(539, 26, 994);
        text(g, timing, {129, 551, 240, 34}, 15, dim, true, Justification::centredLeft);
        text(g, "WET", {644, 553, 46, 31}, 13, dim, true);
        for (int k = 0; k < 20; ++k)
        {
            g.setColour(k < segments ? (k < 15 ? blue : rose) : edge);
            g.fillRoundedRectangle(float(696 + 6 * k), 562, 4, 13, 1);
        }
        if (expanded)
        {
            g.setColour(edge);
            g.drawHorizontalLine(596, 26, 994);
            text(g, details, {330, 609, 656, 30}, 15, dim, false, Justification::centredRight);
        }
    }

  private:
    void select(int index)
    {
        last = index;
        loadPatch(state, index);
        update();
    }
    void timerCallback() override { update(); }
    void update()
    {
        Settings p;
        for (int i = 0; i < count; ++i)
            p[i] = state.getRawParameterValue(definitions[i].id)->load();
        for (int i = 0; i < 6; ++i)
            modes[i].setToggleState(int(p[algorithm]) == i, dontSendNotification);
        buttons[swell].setToggleState(p[swell] > .5f, dontSendNotification);
        knobs[timeL]->setVisible(!p[sync]);
        knobs[divisionL]->setVisible(p[sync] != 0);
        knobs[timeR]->setVisible(!p[sync]);
        knobs[divisionR]->setVisible(p[sync] != 0);
        for (auto k : {timeR, divisionR, cross})
        {
            bool active = k == cross ? !p[pingPong] : !p[linked];
            knobs[k]->setEnabled(active);
            knobs[k]->setAlpha(active ? 1.f : .4f);
        }
        String name = "Custom";
        for (int i = 0; i < int(std::size(presets)); ++i)
        {
            auto a = patch(i);
            bool ok = true;
            for (int k = 0; k < input; ++k)
                if (!(k == mix && p[lockMix]) && std::abs(a[k] - p[k]) > .005f)
                {
                    ok = false;
                    break;
                }
            if (ok)
            {
                last = i;
                name = presets[i].name;
                break;
            }
        }
        if (name != shown)
        {
            shown = name;
            menu.setText(name, dontSendNotification);
        }
        int bars = jlimit(0, 20, roundToInt((Decibels::gainToDecibels(display.level.load()) + 60.f) / 3.f));
        if (bars != segments)
        {
            segments = bars;
            repaint(690, 553, 130, 31);
        }
        auto bpm = display.bpm.load();
        auto ms = [&](int c) { return String(1000 * Engine::seconds(p, bpm, c), 1) + " ms"; };
        auto t = p[sync] ? String(bpm, 1) + " BPM    /    " + ms(0) : String("FREE    /    ") + ms(0);
        auto info = String("L   ") + ms(0) + "      R   " + ms(1) +
                    (int(p[algorithm]) == backwards ? "     •     Reverse window" : "");
        if (timing != t || info != details)
        {
            timing = t;
            details = info;
            repaint(0, 540, 1020, 104);
        }
    }
    State &state;
    Display &display;
    Skin skin;
    Image art;
    Eclipse eclipse;
    std::function<void(bool)> expand;
    std::array<std::unique_ptr<Dial>, count> knobs;
    TextButton buttons[count], modes[6], prev, next, advanced;
    std::array<std::unique_ptr<State::ButtonAttachment>, count> links;
    ComboBox menu;
    String timing, details, shown;
    int last = 0, segments = 0;
    bool expanded = false, press = false;
};
class Editor final : public AudioProcessorEditor
{
  public:
    explicit Editor(Processor &proc)
        : AudioProcessorEditor(proc), content(proc.state, proc.display, [this](bool open) { layout(open); })
    {
        addAndMakeVisible(content);
        setResizable(true, true);
        layout(false);
    }
    void resized() override
    {
        content.setTransform(
            AffineTransform::scale(float(getWidth()) / Panel::baseWidth, float(getHeight()) / height));
    }

  private:
    void layout(bool open)
    {
        const int w = getWidth() > 0 ? getWidth() : Panel::baseWidth;
        height = open ? Panel::openHeight : Panel::baseHeight;
        content.setBounds(0, 0, Panel::baseWidth, height);
        getConstrainer()->setFixedAspectRatio(double(Panel::baseWidth) / height);
        setResizeLimits(714, roundToInt(height * .7), 1530, roundToInt(height * 1.5));
        setSize(w, roundToInt(double(w) * height / Panel::baseWidth));
        resized();
    }
    int height = Panel::baseHeight;
    Panel content;
    TooltipWindow tips{this, 600};
};
} // namespace
juce::AudioProcessorEditor *Processor::createEditor()
{
    return new Editor(*this);
}
} // namespace icd
