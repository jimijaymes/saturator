#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>
class SaturatorProcessor final : public juce::AudioProcessor {
public:
 SaturatorProcessor();
 void prepareToPlay(double,int) override;
 void releaseResources() override {}
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
 juce::AudioProcessorEditor* createEditor() override;
 bool hasEditor() const override {return true;}
 const juce::String getName() const override {return "Saturator 0.3.1 Trial";}
 bool acceptsMidi() const override {return false;}
 bool producesMidi() const override {return false;}
 bool isMidiEffect() const override {return false;}
 double getTailLengthSeconds() const override {return 0;}
 int getNumPrograms() override {return 1;}
 int getCurrentProgram() override {return 0;}
 void setCurrentProgram(int) override {}
 const juce::String getProgramName(int) override {return {};}
 void changeProgramName(int,const juce::String&) override {}
 void getStateInformation(juce::MemoryBlock&) override;
 void setStateInformation(const void*,int) override;
 juce::AudioProcessorValueTreeState parameters;
 std::atomic<float> inputMeter{-100},outputMeter{-100},gainReduction{0};
private:
 static juce::AudioProcessorValueTreeState::ParameterLayout layout();
 struct Filter {float lp=0,hp=0; float process(float x,float hpHz,float lpHz,float sr);};
 struct State {Filter pre,post;float flux=0,magnet=0,tapePrev=0,tapeLow=0,tapeHigh=0,tapeHFEnv=0,coreLow=0,coreHigh=0,circuitCap=0,circuitBias=0;};
 std::array<State,2> states{};
 std::array<State,2> transformer2States{};
 std::array<std::vector<float>,2> tapeDelay;
 std::array<std::vector<float>,2> dryDelay;
 std::array<std::vector<float>,2> wetDelay;
 int fixedLatency=0;
 int maxOversamplingLatency=0;
 int transportLatency=0;
 int dryWrite=0, dryDelayLength=0;
 int cachedModels[4]{1,1,1,0};
 float cachedBroken=0.f;
 bool cachedLofi=false;
 // Independent, cascaded per-stage filters: no cross-talk between stages.
 struct LofiState {float hp1=0,hp2=0,lp1=0,lp2=0,resonanceLow=0,resonanceBand=0,headLow=0;};
 std::array<std::array<LofiState,4>,2> lofiStates{};
 float cachedCoefficients[15]{};
 struct LofiCoefficients {float h=0,l=0,g=0,a1=0,resAmount=0,headPole=0,headAmount=0;};
 std::array<LofiCoefficients,4> lofiCoefficients{};
 float transformerSupply=1.f,tapeDropout=1.f,circuitSupply=1.f,hfAttack=0.f,hfRelease=0.f;
 float transformerOffset[2]{},circuitOffset=0.f;
 void prepareStageConstants(float rate,float bias);
 int tapeDelayLength=0,tapeWrite=0;
 double transportTime=0.0;
 std::array<std::unique_ptr<juce::dsp::Oversampling<float>>,4> oversamplers;
 juce::AudioBuffer<float> scratch;
 double sr=44100;
 int maxBlock=512;
 float stage(float,int,int,float,float,float,float);
 float lofiBandwidth(float,int,int,float);
 void processChunk(juce::AudioBuffer<float>&,int,int,int);
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SaturatorProcessor)
};
