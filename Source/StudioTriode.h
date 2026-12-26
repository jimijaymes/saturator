#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

namespace studio_model {
// Shared 12AX7 nominal Koren law from UHG 0.4.94 (0.4.93 lookup).
// Generic studio voltage-amplifier topology, NOT a hardware-specific fit.
struct KorenSoftTable {
 static constexpr int N=32768;
 std::array<double,N+1> a{};
 KorenSoftTable(){for(int j=0;j<=N;++j)a[j]=std::log1p(std::exp(-j/1024.));}
};
inline const KorenSoftTable korenSoft{};
struct PrecisionKorenPower {
 static constexpr unsigned N=2048;
 double mantissa[N+2]{},scale[512]{};
 PrecisionKorenPower(){
  for(unsigned i=0;i<N+2;i++)mantissa[i]=std::pow(1.+(double(i)-1.)/N,.4);
  for(int i=0;i<512;i++)scale[i]=std::pow(2.,.4*(i-256));
 }
 template<bool current> double get(double x)const{
  static_assert(sizeof(double)==sizeof(uint64_t)&&std::numeric_limits<double>::is_iec559,"IEEE-754 double required");
  uint64_t bits;std::memcpy(&bits,&x,sizeof bits);
  const int exp=int((bits>>52)&2047)-1023;
  if(!(x>0.)||exp< -256||exp>=256)return std::pow(x,current?1.4:.4);
  const uint64_t frac=bits&((uint64_t(1)<<52)-1);
  const unsigned i=unsigned(frac>>41);const double f=double(frac&((uint64_t(1)<<41)-1))*(1./2199023255552.);
  const double a=mantissa[i],b=mantissa[i+1],c=mantissa[i+2];
  const double v=(b+.5*f*((c-a)+f*(c+a-2*b)))*scale[exp+256];
  return current?x*v:v;
 }
};
inline const PrecisionKorenPower precisionKorenPower{};
inline double korenSoftplus(double x,double& d){
 if(!std::isfinite(x)){d=0.;return x;}
 const double t=std::abs(x)*1024.;
 if(t>=KorenSoftTable::N){d=x>0.?1.:0.;return std::max(0.,x);}
 const int i=std::clamp(int(t+.5),1,KorenSoftTable::N-1);
 const auto& a=korenSoft.a;
 const double f=t-i,b=(a[i+1]-a[i-1])*.5,c=(a[i+1]+a[i-1])*.5-a[i];
 const double slope=1024.*(b+2.*c*f);
 d=x>0.?1.+slope:-slope;
 return std::max(0.,x)+(a[i]+f*(b+c*f));
}
struct Current { double i, gp, gm; };
inline Current current(double vp,double vg,bool exact=false) {
 if(vp<=0.)return {0.,0.,0.};
 const double q=std::sqrt(300.+vp*vp),x=600.*(.01+vg/q);
 double sig=0.,L;
 if(exact){const double z=std::exp(-std::abs(x));sig=x>=0.?1./(1.+z):z/(1.+z);L=std::max(0.,x)+std::log1p(z);}
 else L=korenSoftplus(x,sig);
 const double e=vp*L/600.;
 const double pow04=exact?std::pow(e,.4):precisionKorenPower.get<false>(e);
 const double k=2.8/1060.*pow04;
 return {2.*e*pow04/1060.,k*(L/600.-vp*sig*vg*vp/(q*q*q)),k*vp*sig/q};
}
struct StudioTriode {
 // Nominal engineering assumptions: 250 V B+, 100k plate load,
 // 1.5k/22uF cathode, 68k grid source/stopper, 0.47uF/1M output.
 // Source voltage scaling: 0VU = -18 dBFS peak, +4 dBu reference,
 // preceded by a nominal 10:1 input divider (Thevenin source).
 static constexpr double rp=100000.,rk=1500.,ck=22e-6,rs=68000.,rgd=1000.,vth=.5,rl=1e6,co=.47e-6;
 static constexpr double gridScale=1.3797,nominalB=250.;
 // Legacy Triode Tube small-signal slope, preserved only as line-level
 // calibration. No signal-following gain compensation.
 static constexpr double lineSlope=.7404167;
 double cath=0.,cap=0.,ip=0.,plate=0.,grid=0.,ig=0.,out=0.,residual=0.,norm=1.;
 double oldRate=0.,gc=0.,gk=0.,rth=0.,gout=0.,outFrac=0.;
 bool ready=false;
 unsigned long long iterations=0,exhausted=0;
 struct Node {double cath,grid,ig,plate,dcath,dgrid;};
 Node nodes(double i,double gsrc,double Bth,double R,double K,double h)const {
  const double c0=(i+h)/K;const bool conduct=gsrc-vth>c0;
  const double gd=conduct?1./(rs+rgd):0.;
  const double k=(i+h+gd*(gsrc-vth))/(K+gd);
  const double ig=gd*(gsrc-vth-k),g=gsrc-rs*ig,dk=1./(K+gd);
  return {k,g,ig,Bth-R*i,dk,rs*gd*dk};
 }
 double solve(double gsrc,double Bth,double R,double K,double h,bool exact,bool ref) {
  double lo=0.,hi=std::max(0.,Bth/R),i=std::clamp(ip,lo,hi);
  if(ref)i=(hi+lo)*.5;
  bool success=false;
  for(int j=0;j<(ref?80:40);++j){
   const auto n=nodes(i,gsrc,Bth,R,K,h);
   const auto t=current(n.plate-n.cath,n.grid-n.cath,exact);
   const double f=t.i-i;
#ifdef STUDIO_TRIODE_AUDIT
   ++iterations;
#endif
   if(std::abs(f)<(ref?1e-15:1e-12)){success=true;break;}
   if(f>0.)lo=i;else hi=i;
   const double df=-1.-t.gp*(R+n.dcath)+t.gm*(n.dgrid-n.dcath);
   const double next=i-f/df;
   i=(!ref&&std::isfinite(next)&&next>lo&&next<hi&&df<0.)?next:(lo+hi)*.5;
  }
  if(!success){
#ifdef STUDIO_TRIODE_AUDIT
   ++exhausted;
#endif
   i=(lo+hi)*.5;
  }
  const auto n=nodes(i,gsrc,Bth,R,K,h);
  cath=n.cath;grid=n.grid;ig=n.ig;plate=n.plate;ip=i;
#ifdef STUDIO_TRIODE_AUDIT
  residual=std::abs(current(plate-cath,grid-cath,true).i-ip);
#endif
  return plate;
 }
 void initialise(double supply,double offset,bool exact,bool ref){
  // Fixed nominal small-signal line calibration; actual operating point
  // retains bias/supply dependence, including starvation.
  ip=0.;solve(0.,nominalB,rp,1./rk,0.,exact,ref);
  const auto t=current(plate-cath,-cath,true);
  const double rac=1./(1./rp+1./rl);
  norm=gridScale*t.gm*rac/(1.+t.gp*rac);
  solve(offset,supply,rp,1./rk,0.,exact,ref);
  cap=plate;out=0.;ready=true;
 }
 double process(double driven,double supplyFraction,double bias,double rate,bool exact=false,bool ref=false){
  const double B=nominalB*std::clamp(supplyFraction,.07,1.);
  const double offset=std::clamp(bias,-1.,1.)*.35;
  if(!ready)initialise(B,offset,exact,ref);
  if(rate!=oldRate){
   oldRate=rate;gc=ck*rate;gk=1./rk+gc;
   const double z=1./(co*rate);gout=1./(rl+z);
   rth=1./(1./rp+gout);outFrac=rl*gout;
  }
  const double oldCap=cap,oldCath=cath;
  const double Bth=rth*(B/rp+gout*oldCap);
  solve(std::clamp(driven*gridScale,-30.,30.)+offset,Bth,rth,gk,gc*oldCath,exact,ref);
  out=outFrac*(plate-oldCap);
  cap=plate-out;
  // Plate inversion compensated once so existing plugin paths retain polarity.
  return -lineSlope*out/std::max(1e-6,norm);
 }
};
}
