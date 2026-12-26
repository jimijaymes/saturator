#include "StudioTriode.h"
#include <iostream>
#include <vector>
#include <ctime>
using namespace studio_model;
double ns(){timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1e9+t.tv_nsec;}
int main(){
 std::cout<<"rate,level,base_ns,trial_ns\n";
 volatile double keep=0.;
 for(int rate:{48000,192000,384000})for(double level:{.126,1.,4.}){
  constexpr int n=65536;std::vector<double>x(n);for(int i=0;i<n;i++)x[i]=level*(.8*std::sin(6.283185307*997*i/rate)+.2*std::sin(6.283185307*2519*i/rate));
  std::vector<double> a,b;
  for(int r=0;r<5;++r){StudioTriode s;const double off=std::tanh(.28);double t=ns(),y=0.;for(double v:x)y+=std::tanh(.8*v+.28)-off;a.push_back((ns()-t)/n);keep+=y;
    for(int i=0;i<2048;++i)s.process(x[i],1.,0.,rate);t=ns();y=0.;for(double v:x)y+=s.process(v,1.,0.,rate);b.push_back((ns()-t)/n);keep+=y;}
  std::sort(a.begin(),a.end());std::sort(b.begin(),b.end());std::cout<<rate<<','<<level<<','<<a[2]<<','<<b[2]<<'\n';
 }
}
