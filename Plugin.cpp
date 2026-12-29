#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <atomic>
#include "synth.cpp"
#include "BinaryData.h"
static const char*KEYS[NP]={nullptr,"Attack","Decay","Sustain","Release","Volume","Voices","Pitch bend","Tune","Velocity","Cutoff","Chorus","Reverb",nullptr,nullptr,"freq0","freq1","freq2","gain0","gain1","gain2","q0","q1","q2","fx0","fx1","fx2","amt0","amt1","amt2"};
struct Proc:juce::AudioProcessor{
 Sutk engine;std::atomic<float>val[NP];juce::MidiMessageCollector ui;juce::String state;
 Proc():AudioProcessor(BusesProperties().withOutput("Out",juce::AudioChannelSet::stereo(),true)){for(int i=0;i<NP;i++)val[i]=D[i].d;ui.reset(44100);}
 Plugin&e(){return engine;}
 void message(const juce::var&m){
  if(m.hasProperty("on")||m.hasProperty("off")){bool on=m.hasProperty("on");int n=m[on?"on":"off"];
   auto msg=on?juce::MidiMessage::noteOn(1,n,(juce::uint8)100):juce::MidiMessage::noteOff(1,n);msg.setTimeStamp(juce::Time::getMillisecondCounterHiRes()*.001);ui.addMessageToQueue(msg);return;}
  auto name=": "+m["p"].toString();for(int k=0;k<NPRESETS;k++)if(juce::String(PRESETS[k].name).endsWith(name)){val[PRE]=(float)k;break;}
  auto v=m["v"];for(int i=0;i<NP;i++)if(KEYS[i]&&v.hasProperty(KEYS[i]))val[i]=(float)v[KEYS[i]];
  state=juce::JSON::toString(m);}
 void prepareToPlay(double sr,int)override{e().sr=sr;e().activate();ui.reset(sr);}
 void releaseResources()override{}
 void processBlock(juce::AudioBuffer<float>&b,juce::MidiBuffer&midi)override{
  ui.removeNextBlockOfMessages(midi,b.getNumSamples());
  for(int i=0;i<NP;i++)e().setParameterValue(i,val[i]);
  MidiEvent ev[512];uint32_t n=0;for(const auto m:midi){if(m.numBytes>3||n>=512)continue;ev[n]={(uint32_t)m.samplePosition,(uint32_t)m.numBytes,{}};std::memcpy(ev[n].data,m.data,m.numBytes);n++;}
  float*o[2]={b.getWritePointer(0),b.getWritePointer(1)};e().run(nullptr,o,b.getNumSamples(),ev,n);}
 juce::AudioProcessorEditor*createEditor()override;
 bool hasEditor()const override{return true;}
 const juce::String getName()const override{return "Sutkiewicz Synth";}
 bool acceptsMidi()const override{return true;}bool producesMidi()const override{return false;}
 double getTailLengthSeconds()const override{return 5;}
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}void setCurrentProgram(int)override{}
 const juce::String getProgramName(int)override{return {};}void changeProgramName(int,const juce::String&)override{}
 void getStateInformation(juce::MemoryBlock&d)override{d.replaceAll(state.toRawUTF8(),state.getNumBytesAsUTF8());}
 void setStateInformation(const void*d,int n)override{auto s=juce::String::fromUTF8((const char*)d,n);auto m=juce::JSON::parse(s);if(m.isObject())message(m);}
};
struct Editor:juce::AudioProcessorEditor{
 using W=juce::WebBrowserComponent;W web;
 static W::Options options(Proc&p){return W::Options().withBackend(W::Options::Backend::webview2)
  .withWinWebView2Options(W::Options::WinWebView2{}.withUserDataFolder(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("SutkiewiczSynth")))
  .withNativeIntegrationEnabled().withInitialisationData("state",p.state)
  .withEventListener("synth",[&p](juce::var m){p.message(m);})
  .withResourceProvider([](const juce::String&)->std::optional<W::Resource>{auto*d=reinterpret_cast<const std::byte*>(BinaryData::index_html);return W::Resource{{d,d+BinaryData::index_htmlSize},"text/html"};});}
 Editor(Proc&p):AudioProcessorEditor(p),web(options(p)){addAndMakeVisible(web);setResizable(true,true);setSize(980,820);web.goToURL(W::getResourceProviderRoot());}
 void resized()override{web.setBounds(getLocalBounds());}
};
juce::AudioProcessorEditor*Proc::createEditor(){return new Editor(*this);}
juce::AudioProcessor*JUCE_CALLTYPE createPluginFilter(){return new Proc();}
