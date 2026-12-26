#include "StudioTriode.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <chrono>
#include <complex>
using namespace studio_model;
constexpr double pi=3.141592653589793;
double relative(double e,double r){return 20*std::log10(std::max(1e-30,std::sqrt(e/std::max(1e-30,r))));}
void check(bool c,const char* msg){if(!c){std::cerr<<msg<<"\n";std::exit(2);}}
int main(){
 std::cout<<std::setprecision(10);
 StudioTriode idle;idle.process(0,1,0,48000);
 std::cout<<"idle,plate_V,cathode_V,plate_A,grid_A,voltage_normalizer\nidle,"<<idle.plate<<','<<idle.cath<<','<<idle.ip<<','<<idle.ig<<','<<idle.norm<<'\n';
 double worst=-600.,maxI=0.,maxCathKCL=0.,maxPlateKCL=0.,maxNode=0.;unsigned long long hits=0,steps=0;int cases=0;
 for(int sr:{48000,192000,384000})for(double level:{.01,.5,8.})for(double supply:{1.,.12})for(double bias:{-1.,0.,1.})for(bool noise:{false,true}){
  StudioTriode a,b;double e=0,r=0,low=0.;unsigned seed=1259;
  for(int j=0;j<1024;j++){
   seed=1664525u*seed+1013904223u;low+=.19*((double(seed)/4294967296.-.5)*2.-low);
   double x=level*(noise?low:std::sin(2*pi*997*j/sr));
   if(j>=512&&j<768)x*=5.;if(j>=768)x=0.;
   const double oldCath=a.cath,oldCap=a.cap;
   const double y=a.process(x,supply,bias,sr),z=b.process(x,supply,bias,sr,true,true);
   check(std::isfinite(y)&&std::isfinite(z)&&std::isfinite(a.ip)&&a.ip>=0.&&a.cath>=0.,"nonfinite or invalid current");
   e+=(y-z)*(y-z);r+=z*z;maxI=std::max(maxI,a.residual);
   maxNode=std::max(maxNode,std::max(std::abs(a.plate-b.plate),std::abs(a.cath-b.cath)));
   if(j){maxCathKCL=std::max(maxCathKCL,std::abs(a.ip+a.ig-a.cath/StudioTriode::rk-StudioTriode::ck*sr*(a.cath-oldCath)));
     maxPlateKCL=std::max(maxPlateKCL,std::abs((250.*supply-a.plate)/StudioTriode::rp-a.ip-a.out/StudioTriode::rl));
   }
  }
  worst=std::max(worst,relative(e,r));hits+=a.exhausted;steps+=a.iterations;++cases;
 }
 std::cout<<"reference,cases,worst_null_db,max_current_residual_A,max_cath_KCL_A,max_plate_KCL_A,max_node_V,exhausted,iterations\nreference,"<<cases<<','<<worst<<','<<maxI<<','<<maxCathKCL<<','<<maxPlateKCL<<','<<maxNode<<','<<hits<<','<<steps<<'\n';
 check(hits==0&&maxI<2e-11&&maxCathKCL<1e-11&&maxPlateKCL<1e-11,"convergence/KCL");
 const int sr=192000,N=sr/10;std::cout<<"spectrum,driven_peak,base_gain_db,new_gain_db,base_thd_pct,new_thd_pct,base_h2_db,new_h2_db,base_h3_db,new_h3_db,grid_peak_A,cathode_mean_V,new_plate_min_V,new_plate_max_V\n";
 for(double level:{.01,.126,.5,1.,2.,4.,8.}){
  StudioTriode a;double maxGrid=0,meanCath=0,plateMin=1e9,plateMax=-1e9;std::complex<double> old[21]{},neu[21]{};
  for(int j=-sr/2;j<N;j++){
   double x=level*std::sin(2*pi*1000*j/sr),y=a.process(x,1,0,sr),z=std::tanh(.8*x+.28)-std::tanh(.28);
   if(j<0)continue;maxGrid=std::max(maxGrid,a.ig);meanCath+=a.cath;plateMin=std::min(plateMin,a.plate);plateMax=std::max(plateMax,a.plate);
   for(int h=1;h<=20;h++){const auto ph=std::polar(1.,-2*pi*h*1000*j/sr);old[h]+=z*ph;neu[h]+=y*ph;}
  }
  double ss=0,nn=0;for(int h=2;h<=20;h++){ss+=std::norm(old[h]);nn+=std::norm(neu[h]);}
  auto db=[](double x){return 20*std::log10(std::max(1e-30,x));};
  std::cout<<"spectrum,"<<level<<','<<db(2*std::abs(old[1])/(N*level))<<','<<db(2*std::abs(neu[1])/(N*level))<<','<<100*std::sqrt(ss/std::norm(old[1]))<<','<<100*std::sqrt(nn/std::norm(neu[1]))<<','<<db(std::abs(old[2]/old[1]))<<','<<db(std::abs(neu[2]/neu[1]))<<','<<db(std::abs(old[3]/old[1]))<<','<<db(std::abs(neu[3]/neu[1]))<<','<<maxGrid<<','<<meanCath/N<<','<<plateMin<<','<<plateMax<<'\n';
 }
}
