#include "Plugin.h"

AnalyzerProcessor::AnalyzerProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    juce::PropertiesFile::Options o;
    o.applicationName     = "Spectrum Analyzer";
    o.folderName          = "Seven Phases";
    o.filenameSuffix      = ".settings";
    o.osxLibrarySubFolder = "Application Support";
    store.setStorageParameters(o);

    for (int i = 0; i < sa::Count; i++)
        values[i] = properties().getIntValue(sa::keys[i], sa::descriptor[i].def);

    width  = properties().getIntValue("w", 653);
    height = properties().getIntValue("h", 261);
    updateAnalyzer();
}

void AnalyzerProcessor::updateAnalyzer()
{
    const int bpo[] = {3, 4, 6};
    analyzer.update(sampleRate, bpo[juce::jlimit(0, 2, get(sa::bandsPerOctave))]);
}

void AnalyzerProcessor::prepareToPlay(double rate, int)
{
    sampleRate = rate;
    updateAnalyzer();
    sendChangeMessage();
}

bool AnalyzerProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    return in == l.getMainOutputChannelSet()
        && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void AnalyzerProcessor::set(int i, int v)
{
    const auto& d = sa::descriptor[i];
    // colours span the whole int range and are stored as-is
    if (i < sa::ColorsIndex)
        v = juce::jlimit(d.min, d.max, v);
    if (values[i].exchange(v) == v)
        return;
    if (i == sa::bandsPerOctave)
        updateAnalyzer();
    sendChangeMessage();
}

void AnalyzerProcessor::saveAsDefault()
{
    for (int i = 0; i < sa::Count; i++)
        properties().setValue(sa::keys[i], get(i));
    properties().saveIfNeeded();
}

int AnalyzerProcessor::getNumPrograms()
{
    return 1 + (int) std::size(sa::preset);
}

const juce::String AnalyzerProcessor::getProgramName(int i)
{
    if (i > 0 && i < getNumPrograms())
        return sa::preset[i - 1].name;
    return "Default";
}

void AnalyzerProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms() || i == program)
        return;
    program = i;
    for (int k = 0; k < sa::ColorsIndex; k++)   // presets keep the current colours
        values[k] = i ? sa::preset[i - 1].value[k]
                      : properties().getIntValue(sa::keys[k], sa::descriptor[k].def);
    updateAnalyzer();
    sendChangeMessage();
}

void AnalyzerProcessor::getStateInformation(juce::MemoryBlock& data)
{
    juce::XmlElement xml("SpectrumAnalyzer");
    for (int i = 0; i < sa::Count; i++)
        xml.setAttribute(sa::keys[i], get(i));
    xml.setAttribute("w", width.load());
    xml.setAttribute("h", height.load());
    xml.setAttribute("program", program);
    copyXmlToBinary(xml, data);
}

void AnalyzerProcessor::setStateInformation(const void* data, int size)
{
    const auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr || ! xml->hasTagName("SpectrumAnalyzer"))
        return;
    for (int i = 0; i < sa::Count; i++)
    {
        const int v = xml->getIntAttribute(sa::keys[i], get(i));
        const auto& d = sa::descriptor[i];
        values[i] = i < sa::ColorsIndex ? juce::jlimit(d.min, d.max, v) : v;
    }
    width   = xml->getIntAttribute("w", width);
    height  = xml->getIntAttribute("h", height);
    program = juce::jlimit(0, getNumPrograms() - 1, xml->getIntAttribute("program", 0));
    updateAnalyzer();
    sendChangeMessage();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AnalyzerProcessor(); }
