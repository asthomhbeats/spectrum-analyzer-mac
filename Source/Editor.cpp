// Display and settings panel, after the original Win32/OpenGL UI.
#include "Plugin.h"

namespace {

using juce::Colour;
constexpr int pollTime = 48, barPad = 2, infEdge = -200;

Colour argb(int v) { return Colour((juce::uint32) v); }
Colour opaque(int v) { return argb(v).withAlpha(1.0f); }

juce::Font smallFont()
{
    return juce::Font(juce::FontOptions(11.0f));
}

//==============================================================================
struct Meter
{
    double peak = infEdge, hold = infEdge;
    int holdTime = 0;

    void tick(double v, int pdecay, bool infinite, int hhold, int hdecay)
    {
        peak = juce::jmax(v, peak - pdecay * (.001 * pollTime));
        if (holdTime > 0)        holdTime -= pollTime;
        else if (! infinite)     hold -= hdecay * (.001 * pollTime);
        if (hold < v)          { hold = v; holdTime = hhold; }
    }
};

struct Average // rectangular window over the last `size` polls
{
    static constexpr int capacity = 20000 / pollTime + 1;
    double data[capacity] {};
    double sum = 0;
    int pos = 0, size = 0;

    double tick(double in, double inf, int n)
    {
        n = juce::jlimit(1, capacity, n);
        if (n != size) // keep the current mean when the window changes
        {
            const double mean = size ? sum / size : 0;
            std::fill(data, data + n, mean);
            sum = mean * n; size = n; pos = 0;
        }
        sum += in - data[pos];
        data[pos] = in;
        pos = (pos + 1) % size;
        return sum > inf * size * 10000 ? sum / size : inf;
    }

    void clear() { std::fill(data, data + capacity, 0.0); sum = 0; }
};

struct Levels
{
    Meter  meter[sa::Analyzer::MaxBands];
    double avrg [sa::Analyzer::MaxBands] {};
    double freqMin = 20, freqMax = 20000;
    int    nBands = 0;
};

//==============================================================================
class Display : public juce::Component
{
public:
    explicit Display(AnalyzerProcessor& p) : plugin(p) { sync(); }

    std::function<void()> onSettings;

    void sync()
    {
        live.freqMin = plugin.analyzer.freqMin;
        live.freqMax = plugin.analyzer.freqMax;
        if (live.nBands != plugin.analyzer.nBands)
        {
            live.nBands = plugin.analyzer.nBands;
            reset();
        }
        repaint();
    }

    void reset()
    {
        for (auto& m : live.meter) m = {};
        for (auto& a : average) a.clear();
        for (auto& v : live.avrg) v = infEdge;
    }

    void toggleFreeze()
    {
        freeze = ! freeze;
        if (freeze) frozen = live;
        repaint();
    }

    void poll()
    {
        sa::Analyzer::Out out {};
        const double scale  = 1.0 / juce::jmax(1, plugin.analyzer.readPeaks(out));
        const double infg   = sa::dB2g(infEdge), inf = infg * infg;
        const int    n      = live.nBands;
        const int    size   = plugin.get(sa::avrgTime) / pollTime;
        const double slope  = 10. / juce::jmax(1, n) * plugin.get(sa::avrgSlope);
        const double outset = 6 - .5 * n * slope;

        for (int i = 0; i < n; i++)
        {
            live.meter[i].tick(.5 * sa::g2dB(out.p[i] + inf),
                               plugin.get(sa::peakDecay), plugin.get(sa::holdInfinite) != 0,
                               plugin.get(sa::holdTime), plugin.get(sa::holdDecay));
            const double a = sa::g2dB(average[i].tick(out.a[i] * scale, inf, size));
            live.avrg[i] = .5 * (outset + a + slope * i);
        }
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const Levels& d = freeze ? frozen : live;
        const int n = d.nBands;
        const int W = getWidth(), H = getHeight();

        const Colour top = opaque(plugin.get(sa::bkgTopColor));
        const Colour bot = opaque(plugin.get(sa::bkgBottomColor));
        g.setGradientFill({ top, 0, 0, bot, (float) W, (float) H, false });
        g.fillAll();
        if (n < 2) return;

        // best-fit grid rectangle and bar width
        const int width    = W - 48;
        const int barWidth = juce::jmax(1, (width - barPad - 1) / n - barPad);
        const int gw = 1 + barPad + n * (barWidth + barPad);
        const juce::Rectangle<int> r(24 + (width - gw) / 2, 16, gw, juce::jmax(20, H - 32));

        const int ceiling = plugin.get(sa::levelCeil);
        const int range   = plugin.get(sa::levelRange);
        const int grid    = plugin.get(sa::levelGrid);
        const double scale = (r.getHeight() - barPad * 2 - 2) / double(range);

        g.setFont(smallFont());
        g.setColour(argb(plugin.get(sa::gridBorderColor)));
        g.drawRect(r.expanded(1).withTrimmedRight(1).withTrimmedBottom(1), 1);

        // vertical grid lines
        const double fr1 = 1. / d.freqMin, fr2 = 1. / std::log(fr1 * d.freqMax);
        const int fx = barPad + barWidth / 2, fw = r.getWidth() - fx * 2 - 2;
        const bool octave = plugin.get(sa::freqGridType) != 0;
        const auto* freqs = octave ? sa::freqGridLin : sa::freqGridDec;
        const int count = octave ? (int) std::size(sa::freqGridLin) : (int) std::size(sa::freqGridDec);
        for (int i = 0; i < count; i++)
        {
            const int x = r.getX() + 1 + fx + int(fw * fr2 * std::log(freqs[i][0] * fr1) + .5);
            if (x <= r.getX() || x >= r.getRight()) continue;
            g.setColour(argb(plugin.get(sa::gridLineColor)));
            g.fillRect(x - 1, r.getY(), 1, r.getHeight());
            if (freqs[i][1] > 0)
            {
                g.setColour(argb(plugin.get(sa::gridLabelColor)));
                g.drawText(freqText(freqs[i][0]), x - 20, r.getBottom() + 1, 40, 14,
                           juce::Justification::centred, false);
            }
        }

        // horizontal grid lines
        int level = ceiling - ceiling % grid;
        if (level > ceiling) level -= grid;
        for (; level > ceiling - range; level -= grid)
        {
            const int y = r.getY() + barPad + 1 + int(scale * (ceiling - level));
            if (level < ceiling)
            {
                g.setColour(argb(plugin.get(sa::gridLineColor)));
                g.fillRect(r.getX(), y - 1, r.getWidth() - 1, 1);
            }
            g.setColour(argb(plugin.get(sa::gridLabelColor)));
            g.drawText(juce::String(level), r.getX() - 24, y - 7, 21, 14, juce::Justification::centredRight, false);
            g.drawText(juce::String(level), r.getRight() + 3, y - 7, 21, 14, juce::Justification::centredLeft, false);
        }

        drawLevels(g, d, r, barWidth, ceiling, scale);
        drawPointer(g, d, r, barWidth, ceiling, scale, top, bot);
    }

    void mouseMove(const juce::MouseEvent& e) override { mouse = e.getPosition(); repaint(); }
    void mouseExit(const juce::MouseEvent&) override   { mouse = { -1, -1 }; repaint(); }
    void mouseDoubleClick(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) reset(); }
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() && onSettings) onSettings();
    }

private:
    AnalyzerProcessor& plugin;
    Levels live, frozen;
    Average average[sa::Analyzer::MaxBands];
    juce::Point<int> mouse { -1, -1 };
    bool freeze = false;

    static juce::String freqText(double v)
    {
        if (v < 1000) return juce::String(juce::roundToInt(std::floor(v)));
        const int rem = int(.01 * std::fmod(v, 1000));
        return juce::String(int(.001 * v)) + "k" + (rem ? juce::String(rem) : juce::String());
    }

    void drawLevels(juce::Graphics& g, const Levels& d, juce::Rectangle<int> r,
                    int barWidth, int ceiling, double scale)
    {
        juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(r.reduced(barPad).withTrimmedBottom(1));

        const int n = d.nBands;
        const float y0 = float(r.getY() + barPad + 1);
        const float bottom = float(r.getBottom() - barPad);
        const int w = juce::jmax(barWidth, (barWidth + barPad + 1) >> 1);
        const int step = barWidth + barPad;
        const int x0 = r.getX() + barPad + 1;
        auto toY = [&](double v) { return y0 + float(scale * (ceiling - v)); };

        auto bars = [&](int colour, auto level, float thickness) // thickness 0: full bar
        {
            juce::RectangleList<float> list;
            for (int i = 0; i < n; i++)
            {
                const float y = std::floor(toY(level(i)));
                const float h = thickness > 0 ? thickness : bottom - y;
                if (h > 0 && y < bottom)
                    list.addWithoutMerging({ float(x0 + i * step), y, float(w), h });
            }
            g.setColour(argb(plugin.get(colour)));
            g.fillRectList(list);
        };

        auto curve = [&](int colour, int sizeIndex, auto level, bool fill)
        {
            juce::Array<juce::Point<float>> p;
            const float xx = float(r.getX() + barPad) + (w + 1) * .5f;
            p.add({ xx - (step + barPad), 0 });
            for (int i = 0; i < n; i++)
                p.add({ xx + i * step, juce::jlimit(-2000.f, 20000.f, toY(level(i))) });
            p.add({ xx + (n - 1) * step + step + barPad, 0 });
            p.getReference(0).y = p[1].y * 2 - p[2].y;
            p.getReference(n + 1).y = p[n - 1].y < p[n].y ? p[n].y * 2 - p[n - 1].y : p[n].y;

            juce::Path path;
            path.startNewSubPath(p[0]);
            for (int i = 0; i < n + 1; i++) // cardinal spline, tension 0.5
            {
                const auto a = p[juce::jmax(0, i - 1)], b = p[i], c = p[i + 1], e = p[juce::jmin(n + 1, i + 2)];
                path.cubicTo(b + (c - a) / 6.0f, c - (e - b) / 6.0f, c);
            }
            auto col = (juce::uint32) plugin.get(colour);
            if (fill)
            {
                col = (col & 0xffffff) + ((col >> 1) & 0xff000000);
                juce::Path area(path);
                area.lineTo(p[n + 1].x, (float) r.getBottom());
                area.lineTo(p[0].x, (float) r.getBottom());
                area.closeSubPath();
                g.setColour(Colour(col));
                g.fillPath(area);
            }
            g.setColour(Colour(col));
            g.strokePath(path, juce::PathStrokeType(.667f * (.5f + plugin.get(sizeIndex))));
        };

        auto peak = [&](int i) { return d.meter[i].peak; };
        auto hold = [&](int i) { return d.meter[i].hold; };
        auto avrg = [&](int i) { return d.avrg[i]; };

        const int holdType = plugin.get(sa::holdBarType), avrgType = plugin.get(sa::avrgBarType);
        const bool peakOn = plugin.get(sa::peakEnable) != 0;

        if (holdType != 2 && peakOn) bars(sa::peakBarColor, peak, 0);
        if (plugin.get(sa::holdEnable))
        {
            if (holdType) curve(sa::holdBarColor, sa::holdBarSize, hold, holdType == 2);
            else          bars(sa::holdBarColor, hold, (float) plugin.get(sa::holdBarSize));
        }
        if (holdType == 2 && peakOn) bars(sa::peakBarColor, peak, 0);
        if (plugin.get(sa::avrgEnable))
        {
            if (avrgType) curve(sa::avrgBarColor, sa::avrgBarSize, avrg, avrgType == 2);
            else          bars(sa::avrgBarColor, avrg, (float) plugin.get(sa::avrgBarSize));
        }
    }

    void drawPointer(juce::Graphics& g, const Levels& d, juce::Rectangle<int> r, int barWidth,
                     int ceiling, double scale, Colour top, Colour bot)
    {
        if (! r.contains(mouse)) return;
        const int bar = barPad + barWidth / 2;
        const double freq = d.freqMin * std::exp(std::log(d.freqMax / d.freqMin)
                              * (mouse.x - r.getX() - bar) / double(r.getWidth() - bar * 2 - 2));
        double level = ceiling - (mouse.y - r.getY() - 1) / scale;
        if (level > 0) level += 1 / scale;

        const juce::Rectangle<int> box(r.getRight() - 100, 1, 100, 14);
        g.setColour(top.interpolatedWith(bot, .5f));
        g.fillRect(box);
        g.setColour(argb(plugin.get(sa::gridLabelColor)));
        g.drawText(juce::String(int(freq + .51)) + "Hz, "
                       + juce::String(.5 * int(2. * level), 1) + "dB",
                   box, juce::Justification::centredRight, false);
    }
};

//==============================================================================
juce::String valueText(int i, int v)
{
    const auto& d = sa::descriptor[i];
    if (i == sa::avrgSlope)          return juce::String(.5 * v, 1);
    if (juce::String(d.unit) == "s") return juce::String(.001 * v, 1);
    return juce::String(v);
}

class SettingsPage : public juce::Component
{
public:
    explicit SettingsPage(AnalyzerProcessor& p) : plugin(p)
    {
        const char* group[sa::ColorsIndex] = { "Input", "Peak", "", "Average", "", "", "",
            "Peak Hold", "", "", "", "", "", "Grid", "", "", "", "Bands", "Average slope" };

        for (int i = 0; i < sa::ColorsIndex; i++)
        {
            const auto& d = sa::descriptor[i];
            const juce::String unit(d.unit);
            auto* row = rows.add(new Row);
            juce::String text(d.label);
            if (*group[i] != 0 && text != group[i]) text = juce::String(group[i]) + ": " + text;
            else if (*group[i] == 0) text = "    " + text;

            if (unit == "bool")
            {
                auto* b = new juce::ToggleButton();
                b->onClick = [this, i, b] { plugin.set(i, b->getToggleState() ? 1 : 0); };
                row->control.reset(b);
            }
            else if (unit.contains(", "))
            {
                auto* c = new juce::ComboBox();
                c->addItemList(juce::StringArray::fromTokens(unit, ",", ""), 1);
                c->onChange = [this, i, c] { plugin.set(i, c->getSelectedId() - 1); };
                row->control.reset(c);
            }
            else
            {
                auto* s = new juce::Slider(juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
                s->setRange(d.min, d.max, d.step);
                s->textFromValueFunction = [i](double v) { return valueText(i, juce::roundToInt(v)); };
                s->valueFromTextFunction = [i](const juce::String& t)
                {
                    const double mul = i == sa::avrgSlope ? 2.0
                        : juce::String(sa::descriptor[i].unit) == "s" ? 1000.0 : 1.0;
                    return t.getDoubleValue() * mul;
                };
                s->setTextBoxStyle(juce::Slider::TextBoxRight, false, 56, 20);
                s->onValueChange = [this, i, s] { plugin.set(i, juce::roundToInt(s->getValue())); };
                row->control.reset(s);
                text << " (" << unit << ")";
            }
            row->label.setText(text, juce::dontSendNotification);
            addAndMakeVisible(row->label);
            addAndMakeVisible(*row->control);
        }
        addAndMakeVisible(save);
        save.onClick = [this] { plugin.saveAsDefault(); };
        refresh();
        setSize(360, sa::ColorsIndex * 26 + 40);
    }

    void refresh()
    {
        for (int i = 0; i < rows.size(); i++)
        {
            auto* c = rows[i]->control.get();
            if (auto* b = dynamic_cast<juce::ToggleButton*>(c))
                b->setToggleState(plugin.get(i) != 0, juce::dontSendNotification);
            else if (auto* box = dynamic_cast<juce::ComboBox*>(c))
                box->setSelectedId(plugin.get(i) + 1, juce::dontSendNotification);
            else if (auto* s = dynamic_cast<juce::Slider*>(c))
                s->setValue(plugin.get(i), juce::dontSendNotification);
        }
    }

    void resized() override
    {
        int y = 4;
        for (auto* row : rows)
        {
            row->label.setBounds(4, y, 140, 24);
            row->control->setBounds(148, y, getWidth() - 152, 24);
            y += 26;
        }
        save.setBounds(8, y + 4, 140, 24);
    }

private:
    struct Row { juce::Label label; std::unique_ptr<juce::Component> control; };
    AnalyzerProcessor& plugin;
    juce::OwnedArray<Row> rows;
    juce::TextButton save { "Save As Default" };
};

//==============================================================================
class ColourPicker : public juce::ColourSelector, private juce::ChangeListener
{
public:
    ColourPicker(Colour c, bool alpha, std::function<void(Colour)> f)
        : ColourSelector((alpha ? showAlphaChannel : 0) | showColourAtTop
                         | showSliders | showColourspace), changed(std::move(f))
    {
        setCurrentColour(c, juce::dontSendNotification);
        setSize(220, 260);
        addChangeListener(this);
    }
    ~ColourPicker() override { removeChangeListener(this); }
private:
    std::function<void(Colour)> changed;
    void changeListenerCallback(juce::ChangeBroadcaster*) override { changed(getCurrentColour()); }
};

class ColoursPage : public juce::Component
{
public:
    ColoursPage(AnalyzerProcessor& p, juce::Component& host) : plugin(p), parent(host)
    {
        addAndMakeVisible(schemes);
        schemes.setEditableText(true);
        schemes.setTextWhenNothingSelected("Color scheme");
        schemes.onChange = [this] { load(); };
        addAndMakeVisible(store);
        store.onClick = [this] { saveScheme(); };
        addAndMakeVisible(remove);
        remove.onClick = [this] { deleteScheme(); };

        for (int i = 0; i < sa::ColorsCount; i++)
        {
            auto* b = buttons.add(new juce::TextButton(sa::descriptor[sa::ColorsIndex + i].label));
            addAndMakeVisible(b);
            b->onClick = [this, i, b]
            {
                const int k = sa::ColorsIndex + i;
                const bool alpha = juce::String(sa::descriptor[k].unit) == "argb";
                auto picker = std::make_unique<ColourPicker>(argb(plugin.get(k)), alpha,
                    [safe = juce::Component::SafePointer<ColoursPage>(this), k](Colour c)
                    {
                        if (safe != nullptr) { safe->plugin.set(k, (int) c.getARGB()); safe->refresh(); }
                    });
                juce::CallOutBox::launchAsynchronously(std::move(picker),
                    parent.getLocalArea(b, b->getLocalBounds()), &parent);
            };
        }
        fill();
        refresh();
        setSize(360, 320);
    }

    void refresh()
    {
        for (int i = 0; i < buttons.size(); i++)
        {
            const Colour c = argb(plugin.get(sa::ColorsIndex + i)).withAlpha(1.0f);
            buttons[i]->setColour(juce::TextButton::buttonColourId, c);
            buttons[i]->setColour(juce::TextButton::textColourOffId, c.contrasting(.9f));
        }
        repaint();
    }

    void resized() override
    {
        schemes.setBounds(8, 6, getWidth() - 140, 24);
        store.setBounds(getWidth() - 126, 6, 56, 24);
        remove.setBounds(getWidth() - 64, 6, 58, 24);
        for (int i = 0; i < buttons.size(); i++)
            buttons[i]->setBounds(8, 40 + i * 30, getWidth() - 16, 26);
    }

private:
    AnalyzerProcessor& plugin;
    juce::Component& parent;
    juce::ComboBox schemes;
    juce::TextButton store { "Save" }, remove { "Delete" };
    juce::OwnedArray<juce::TextButton> buttons;

    juce::StringArray userNames()
    {
        juce::StringArray names;
        for (auto& key : plugin.properties().getAllProperties().getAllKeys())
            if (key.startsWith("scheme:")) names.add(key.substring(7));
        return names;
    }

    void fill()
    {
        schemes.clear(juce::dontSendNotification);
        int id = 1;
        for (auto& s : sa::scheme) schemes.addItem(s.name, id++);
        for (auto& n : userNames()) schemes.addItem(n, id++);
    }

    void load()
    {
        const auto name = schemes.getText();
        const auto saved = juce::StringArray::fromTokens(
            plugin.properties().getValue("scheme:" + name), " ", "");
        if (saved.size() == sa::ColorsCount)
            for (int i = 0; i < sa::ColorsCount; i++)
                plugin.set(sa::ColorsIndex + i, saved[i].getIntValue());
        else
            for (auto& s : sa::scheme)
                if (name == s.name)
                    for (int i = 0; i < sa::ColorsCount; i++)
                        plugin.set(sa::ColorsIndex + i, s.value[i]);
        refresh();
    }

    void saveScheme()
    {
        const auto name = schemes.getText().trim();
        if (name.isEmpty()) return;
        juce::StringArray v;
        for (int i = 0; i < sa::ColorsCount; i++) v.add(juce::String(plugin.get(sa::ColorsIndex + i)));
        plugin.properties().setValue("scheme:" + name, v.joinIntoString(" "));
        plugin.properties().saveIfNeeded();
        fill();
        schemes.setText(name, juce::dontSendNotification);
    }

    void deleteScheme() // only user schemes can be deleted
    {
        plugin.properties().removeValue("scheme:" + schemes.getText());
        plugin.properties().saveIfNeeded();
        fill();
    }
};

//==============================================================================
class Panel : public juce::Component
{
public:
    explicit Panel(AnalyzerProcessor& p) : settings(p), colours(p, *this)
    {
        const auto bg = Colour(0xf0252a2e);
        view.setViewedComponent(&settings, false);
        view2.setViewedComponent(&colours, false);
        view.setScrollBarsShown(true, false);
        view2.setScrollBarsShown(true, false);
        tabs.addTab("Settings", bg, &view, false);
        tabs.addTab("Colors", bg, &view2, false);
        addAndMakeVisible(tabs);
        addAndMakeVisible(close);
        close.onClick = [this] { setVisible(false); };
    }

    void refresh() { settings.refresh(); colours.refresh(); }
    void paint(juce::Graphics& g) override { g.fillAll(Colour(0xf0252a2e)); }

    void resized() override
    {
        tabs.setBounds(getLocalBounds());
        close.setBounds(getWidth() - 30, 3, 26, 22);
        settings.setSize(getWidth() - 12, settings.getHeight());
        colours.setSize(getWidth() - 12, colours.getHeight());
    }

private:
    SettingsPage settings;
    ColoursPage colours;
    juce::Viewport view, view2;
    juce::TabbedComponent tabs { juce::TabbedButtonBar::TabsAtTop };
    juce::TextButton close { "X" };
};

//==============================================================================
class Editor : public juce::AudioProcessorEditor,
               private juce::Timer, private juce::ChangeListener
{
public:
    explicit Editor(AnalyzerProcessor& p)
        : AudioProcessorEditor(p), plugin(p), display(p), panel(p)
    {
        addAndMakeVisible(display);
        addChildComponent(panel);
        addAndMakeVisible(gear);
        gear.setAlpha(.55f);
        gear.onClick = [this] { togglePanel(); };
        display.onSettings = [this] { togglePanel(); };
        setWantsKeyboardFocus(true);
        const int w = plugin.width, h = plugin.height; // setResizeLimits() resizes
        setResizable(true, true);
        setResizeLimits(260, 120, 4096, 2160);
        setSize(w, h);
        ready = true;
        plugin.addChangeListener(this);
        startTimer(pollTime);
    }

    ~Editor() override { plugin.removeChangeListener(this); }

    void resized() override
    {
        if (ready)
        {
            const int h0 = closedHeight ? closedHeight : getHeight(); // ignore the panel's growth
            plugin.width  = getWidth();
            plugin.height = h0;
            plugin.properties().setValue("w", getWidth());
            plugin.properties().setValue("h", h0);
        }
        display.setBounds(getLocalBounds());
        gear.setBounds(2, 1, 20, 14);
        const int w = juce::jmin(380, getWidth());
        panel.setBounds(getWidth() - w, 0, w, getHeight());
    }

    bool keyPressed(const juce::KeyPress& k) override
    {
        const auto c = juce::CharacterFunctions::toUpperCase((juce::juce_wchar) k.getKeyCode());
        if (c == 'R') { display.reset(); return true; }
        if (c == 'F') { display.toggleFreeze(); return true; }
        return false;
    }

private:
    AnalyzerProcessor& plugin;
    Display display;
    Panel panel;
    juce::TextButton gear { "..." };

    // small windows grow while the panel is open, then shrink back
    int closedHeight = 0;
    bool ready = false;

    void togglePanel()
    {
        const bool show = ! panel.isVisible();
        panel.setVisible(show);
        panel.toFront(false);
        if (show && getHeight() < 420)
        {
            if (! closedHeight) closedHeight = getHeight();
            setSize(getWidth(), 420);
        }
    }

    void timerCallback() override
    {
        display.poll();
        if (closedHeight && ! panel.isVisible())
        {
            const int h = closedHeight;
            closedHeight = 0;
            setSize(getWidth(), h);
        }
    }

    void changeListenerCallback(juce::ChangeBroadcaster*) override
    {
        display.sync();
        panel.refresh();
    }
};

} // namespace

juce::AudioProcessorEditor* AnalyzerProcessor::createEditor() { return new Editor(*this); }
