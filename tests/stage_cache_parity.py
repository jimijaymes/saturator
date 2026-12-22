#!/usr/bin/env python3
"""Compare isolated production DSP stage methods to current methods with identical state.
No JUCE runtime needed; the harness uses JUCE-equivalent scalar math helpers.
Full host/oversampling/state/transport regression remains a separate release gate.
"""
import pathlib, subprocess, tempfile, sys
root=pathlib.Path(__file__).resolve().parents[1]
base=sys.argv[1] if len(sys.argv)>1 else 'f705ad7'
old=subprocess.check_output(['git','show',base+':Source/PluginProcessor.cpp'],cwd=root,text=True)
new=(root/'Source/PluginProcessor.cpp').read_text()
def block(src,needle):
 start=src.index(needle)
 brace=src.index('{',start)
 depth=1;i=brace+1
 while depth:
  depth+=(src[i]=='{')-(src[i]=='}');i+=1
 return src[start:i]
cpp=r'''
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <vector>
#include <chrono>
#include <iomanip>
namespace juce {
template<class T>T jlimit(T a,T b,T x){return std::clamp(x,a,b);}
template<class T>T jmax(T a,T b){return std::max(a,b);}
template<class T>T jmin(T a,T b){return std::min(a,b);}
template<class T>struct MathConstants {static constexpr T pi=T(3.14159265358979323846),twoPi=T(6.28318530717958647692);};
}
float p(float hz,float sr){return std::exp(-juce::MathConstants<float>::twoPi*juce::jlimit(1.f,sr*.45f,hz)/sr);}
float sat(float x){return std::tanh(x);}
'''
for cls, src in [('Baseline',old),('Trial',new)]:
 cpp+=f'struct {cls} {{\n'+r'''
 struct State {float flux=0,magnet=0,tapePrev=0,tapeLow=0,tapeHigh=0,tapeHFEnv=0,coreLow=0,coreHigh=0,circuitCap=0,circuitBias=0;};
 struct LofiState {float hp1=0,hp2=0,lp1=0,lp2=0,resonanceLow=0,resonanceBand=0,headLow=0;};
 struct LofiCoefficients {float h=0,l=0,g=0,a1=0,resAmount=0,headPole=0,headAmount=0;};
 std::array<State,2> states{},transformer2States{};
 std::array<std::array<LofiState,4>,2> lofiStates{};
 std::array<LofiCoefficients,4> lofiCoefficients{};
 float cachedCoefficients[15]{},cachedBroken=0;
 int cachedModels[4]{1,1,1,0};bool cachedLofi=false;
 float transformerSupply=1,tapeDropout=1,circuitSupply=1,hfAttack=0,hfRelease=0,transformerOffset[2]{},circuitOffset=0;
'''
 if cls=='Trial':cpp+=block(src,'void SaturatorProcessor::prepareStageConstants').replace('SaturatorProcessor::','')+'\n'
 else:cpp+='void prepareStageConstants(float,float){}\n'
 for name in ['lofiBandwidth','stage']:
  cpp+=block(src,'float SaturatorProcessor::'+name).replace('SaturatorProcessor::','')+'\n'
 coeff=src[src.index(' const float xfHP[]'):src.index(' cachedCoefficients[8]=')]
 cpp+='void prepare(float rate,float bias){\n'+coeff+'\n prepareStageConstants(rate,bias);}\n};\n'
cpp+=r'''
int main(){
 std::cout<<"xf,tape,circuit,xf2,lofi,broken,rate,baseline_ns,trial_ns,max_error\n"<<std::setprecision(10);
 int cases=0;double worst=0.;
 for(int m=0;m<8;m++)for(bool lofi:{false,true})for(float broken:{0.f,.65f})for(float rate:{48000.f,192000.f}){
  Baseline a;Trial b;
  b.cachedModels[0]=a.cachedModels[0]=m;b.cachedModels[1]=a.cachedModels[1]=m%7;b.cachedModels[2]=a.cachedModels[2]=m%6;b.cachedModels[3]=a.cachedModels[3]=(m+3)%8;
  b.cachedLofi=a.cachedLofi=lofi;b.cachedBroken=a.cachedBroken=broken;float bias=.15f-.95f*broken;
  a.prepare(rate,bias);b.prepare(rate,bias);
  constexpr int n=48000;std::vector<float>x(n),y(n),z(n);for(int i=0;i<n;++i)x[i]=.4f*std::sin(i*.0576f)+.15f*std::sin(i*.243f);
  auto run=[&](auto& core,auto& out){auto t=std::chrono::steady_clock::now();for(int i=0;i<n;++i){float v=x[i];for(int k=0;k<4;++k){v=core.stage(v,i&1,k,3.98f,.56f,bias,rate);v=core.lofiBandwidth(v,i&1,k,rate);}out[i]=v;}return std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/n;};
  double ta=run(a,y),tb=run(b,z),err=0;for(int i=0;i<n;++i){if(!std::isfinite(y[i])||!std::isfinite(z[i]))return 1;err=std::max(err,double(std::abs(y[i]-z[i])));}
  worst=std::max(worst,err);cases++;
  std::cout<<m<<','<<m%7<<','<<m%6<<','<<(m+3)%8<<','<<lofi<<','<<broken<<','<<rate<<','<<ta<<','<<tb<<','<<err<<'\n';
 }
 std::cerr<<cases<<" cases; maximum absolute error "<<worst<<'\n';
 return worst==0.?0:2;
}
'''
with tempfile.TemporaryDirectory() as d:
 path=pathlib.Path(d)
 (path/'test.cpp').write_text(cpp)
 subprocess.run(['g++','-std=c++17','-O3',str(path/'test.cpp'),'-o',str(path/'test')],check=True)
 subprocess.run([str(path/'test')],check=True)
