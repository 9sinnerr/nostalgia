#include "Plugin.h"

static const char* ids[] = {
#define NOS_ID(id,n,a,b,s,d) #id,
  NOS_PARAMS(NOS_ID)
#undef NOS_ID
};

juce::AudioProcessorValueTreeState::ParameterLayout NostalgiaProcessor::layout() {
  juce::AudioProcessorValueTreeState::ParameterLayout l;
#define NOS_ADD(id,n,a,b,s,d) l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{#id, 1}, n, juce::NormalisableRange<float>(a, b, s), (float)(d)));
  NOS_PARAMS(NOS_ADD)
#undef NOS_ADD
  return l;
}

NostalgiaProcessor::NostalgiaProcessor()
  : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
    state(*this, nullptr, "NOSTALGIA", layout()) {
  for (int i = 0; i < nos::COUNT; ++i) raw[i] = state.getRawParameterValue(ids[i]);
  favourites.addLines(folder().getChildFile("favoritos.txt").loadFileAsString());
  scan();
  loadPreset(0);
}

juce::RangedAudioParameter* NostalgiaProcessor::param(int id) const { return state.getParameter(ids[id]); }
void NostalgiaProcessor::set(int id, float v) { auto* p = param(id); p->setValueNotifyingHost(p->convertTo0to1(v)); }

void NostalgiaProcessor::prepareToPlay(double rate, int block) { synth.prepare(rate); blockSize = block; keys.reset(); }

void NostalgiaProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
  juce::ScopedNoDenormals noDenormals;
  buffer.clear();
  const int n = buffer.getNumSamples();
  if (buffer.getNumChannels() < 2) return;
  for (int i = 0; i < nos::COUNT; ++i) synth.p[i] = get(i);
  if (auto* head = getPlayHead())
    if (auto pos = head->getPosition())
      if (auto b = pos->getBpm()) synth.bpm = juce::jlimit(40.0, 300.0, *b);
  if (panicRequest.exchange(false)) { synth.panic(); keys.reset(); }
  keys.processNextMidiBuffer(midi, 0, n, true);

  int done = 0;
  auto renderTo = [&](int end) {
    if (end > done) synth.render(buffer.getWritePointer(0) + done, buffer.getWritePointer(1) + done, end - done);
    done = juce::jmax(done, end);
  };
  for (const auto meta : midi) {
    renderTo(juce::jlimit(0, n, meta.samplePosition));
    const auto m = meta.getMessage();
    if (m.isNoteOn()) { synth.noteOn(m.getNoteNumber(), m.getFloatVelocity()); lastNote = m.getNoteNumber(); }
    else if (m.isNoteOff()) synth.noteOff(m.getNoteNumber());
    else if (m.isSustainPedalOn()) synth.pedal(true);
    else if (m.isSustainPedalOff()) synth.pedal(false);
    else if (m.isPitchWheel()) synth.bend((m.getPitchWheelValue() - 8192) / 8192.f * 2.f);
    else if (m.isAllNotesOff() || m.isAllSoundOff()) synth.panic();
  }
  renderTo(n);
  voices = synth.active();
}

juce::File NostalgiaProcessor::folder() const {
  auto f = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Nostalgia");
  f.createDirectory();
  return f;
}
void NostalgiaProcessor::scan() { userFiles = folder().findChildFiles(juce::File::findFiles, false, "*.nostalgia"); userFiles.sort(); }

juce::String NostalgiaProcessor::presetName(int i) const {
  return i < nos::numFactory ? U(nos::factory[i].name) : userFiles[i - nos::numFactory].getFileNameWithoutExtension();
}
int NostalgiaProcessor::currentPreset() const {
  const auto name = state.state.getProperty("preset").toString();
  for (int i = 0; i < numPresets(); ++i) if (presetName(i) == name) return i;
  return 0;
}

void NostalgiaProcessor::loadPreset(int i) {
  if (i < 0 || i >= numPresets()) return;
  state.state.setProperty("preset", presetName(i), nullptr);
  if (i < nos::numFactory) {
    for (int id : { (int)nos::ftype, (int)nos::rhythm, (int)nos::sub, (int)nos::glide, (int)nos::mono, (int)nos::dtime })
      param(id)->setValueNotifyingHost(param(id)->getDefaultValue());
    for (int k = 0; k < 20; ++k) set(nos::presetOrder[k], nos::factory[i].v[k]);
  } else if (auto xml = juce::parseXML(userFiles[i - nos::numFactory])) {
    for (int id = 0; id < nos::COUNT; ++id)
      if (xml->hasAttribute(ids[id])) set(id, (float)xml->getDoubleAttribute(ids[id]));
  }
}

void NostalgiaProcessor::savePreset() {
  juce::XmlElement xml("preset");
  for (int id = 0; id < nos::COUNT; ++id) xml.setAttribute(ids[id], (double)get(id));
  int n = 1;
  juce::File f;
  do f = folder().getChildFile("Mi sonido " + juce::String(n++) + ".nostalgia"); while (f.existsAsFile());
  if (xml.writeTo(f)) { scan(); state.state.setProperty("preset", f.getFileNameWithoutExtension(), nullptr); }
}

bool NostalgiaProcessor::deletePreset() {
  const int i = currentPreset();
  if (i < nos::numFactory) return false;
  userFiles[i - nos::numFactory].deleteFile();
  scan();
  loadPreset(0);
  return true;
}

void NostalgiaProcessor::randomize() {
  auto& r = juce::Random::getSystemRandom();
  auto pick = [&](int id, int lo, int hi) { set(id, (float)(lo + r.nextInt(hi - lo + 1))); };
  pick(nos::engine, 0, 7); pick(nos::attack, 0, 40); pick(nos::decay, 30, 75); pick(nos::sustain, 30, 80); pick(nos::release, 25, 70);
  pick(nos::cutoff, 45, 80); pick(nos::res, 0, 40); pick(nos::timbre, 10, 70); pick(nos::detune, 0, 35);
  pick(nos::reverb, 25, 75); pick(nos::chorus, 0, 60); pick(nos::delay, 0, 45); pick(nos::wow, 0, 40); pick(nos::depth, 0, 30);
  pick(nos::ftype, 0, 0); pick(nos::crush, 0, 0);
}

void NostalgiaProcessor::toggleFavourite(const juce::String& n) {
  if (favourites.contains(n)) favourites.removeString(n); else favourites.add(n);
  folder().getChildFile("favoritos.txt").replaceWithText(favourites.joinIntoString("\n"));
}

void NostalgiaProcessor::getStateInformation(juce::MemoryBlock& data) {
  if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml, data);
}
void NostalgiaProcessor::setStateInformation(const void* data, int size) {
  if (auto xml = getXmlFromBinary(data, size))
    if (xml->hasTagName(state.state.getType())) state.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NostalgiaProcessor(); }
