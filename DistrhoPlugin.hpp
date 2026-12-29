// Minimal stand-in so synth.cpp can run inside JUCE
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#define START_NAMESPACE_DISTRHO
#define END_NAMESPACE_DISTRHO
struct String{std::string s;String(){}String(const char*c):s(c){}void toBasic(){}};
struct ParameterEnumerationValue{float value;String label;};
struct Parameter{int hints=0;String name,symbol;struct{float def,min,max;}ranges;struct{int count;bool restrictedMode;ParameterEnumerationValue*values;}enumValues;};
enum{kParameterIsAutomatable=1,kParameterIsInteger=2};
struct MidiEvent{uint32_t frame,size;uint8_t data[4];};
inline uint32_t d_version(int,int,int){return 0x10000;}
struct Plugin{double sr=44100;Plugin(int,int,int){}virtual~Plugin(){}double getSampleRate()const{return sr;}
 virtual const char*getLabel()const=0;virtual const char*getMaker()const=0;virtual const char*getLicense()const=0;virtual uint32_t getVersion()const=0;
 virtual void initParameter(uint32_t,Parameter&)=0;virtual float getParameterValue(uint32_t)const=0;virtual void setParameterValue(uint32_t,float)=0;
 virtual void activate(){}virtual void sampleRateChanged(double){}virtual void run(const float**,float**,uint32_t,const MidiEvent*,uint32_t)=0;};
Plugin*createPlugin();
