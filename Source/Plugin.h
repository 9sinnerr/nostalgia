#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.h"
#include "Melody.h"

inline juce::String U(const char* s) { return juce::String::fromUTF8(s); }

class NostalgiaProcessor : public juce::AudioProcessor {
public:
  NostalgiaProcessor();
  void prepareToPlay(double rate, int block) override;
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "nostalgia"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 8.0; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock&) override;
  void setStateInformation(const void*, int) override;

  float get(int id) const { return raw[id]->load(); }
  void set(int id, float v);
  juce::RangedAudioParameter* param(int id) const;

  // presets: primero los de fabrica, luego los del usuario
  juce::Array<juce::File> userFiles;
  int numPresets() const { return nos::numFactory + userFiles.size(); }
  juce::String presetName(int i) const;
  int currentPreset() const;
  void loadPreset(int i);
  void savePreset();
  bool deletePreset();
  void randomize();
  bool isFavourite(const juce::String& n) const { return favourites.contains(n); }
  void toggleFavourite(const juce::String& n);

  mel::Melody melody;           // protegido por melLock
  juce::SpinLock melLock;
  std::atomic<bool> melPlaying { false }, melBacking { true }, melFlush { false };
  std::atomic<int> playStep { -1 };
  juce::AudioProcessorValueTreeState state;
  juce::MidiKeyboardState keys;
  std::atomic<int> voices { 0 }, lastNote { 60 }, blockSize { 512 };
  std::atomic<bool> panicRequest { false };

private:
  static juce::AudioProcessorValueTreeState::ParameterLayout layout();
  juce::File folder() const;
  void scan();
  juce::StringArray favourites;
  std::atomic<float>* raw[nos::COUNT];
  nos::Synth synth;
  double melPos = 0; int lastStep = -1;
  void releaseMelody();
  void melodyTick(int samples);
};
