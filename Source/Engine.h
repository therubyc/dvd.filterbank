// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <complex>
#include <array>
#include <cstdint>
namespace dvd {
constexpr double pi=3.141592653589793;
inline double db(double x){return std::pow(10.,x/20.);}
inline double lim(double x,double lo,double hi){return std::clamp(x,lo,hi);}
inline double blend(double a,double b,double t){return a+(b-a)*t;}
struct Params {
 double drive=5, f1=850, r1=.55, m1=0, f2=2400,r2=.4,m2=0, route=.55, low=60, boost=3, cut=2, high=4800, air=1, output=-4, mix=1, env=0, fm=0, order=0, link=0;
 double balance=.5, ratio=0, interdrive=0, am=0, crossfm=0, envB=0, attack=3, release=110;
 double rate=1, sync=1, division=3, shape=0, depthA=0, depthB=0, depthAmp=0, stereo=0, swing=0, glide=.12;
 double step1=1,step2=-.5,step3=.5,step4=-1,step5=.8,step6=-.3,step7=.3,step8=-.7;
 double modelA=0,modelB=0,feedback=0,damping=2600,resDrive=0,match=0;
 double step(int i)const{const double values[]={step1,step2,step3,step4,step5,step6,step7,step8};return values[i&7];}
};
inline double linkedFrequency(const Params& p){
 constexpr double ratios[]={0,.25,.5,2./3,1,1.5,2,3,4,5,6,8};
 const int idx=int(lim(std::round(p.ratio),0,11));
 return p.link>.5?p.f1*(idx==0?std::max(1.,std::round(p.f2/p.f1)):ratios[idx]):p.f2;
}
inline double beatsPerCycle(double div){constexpr double beats[]={.125,.25,.5,1,2,4,8,16,.6666666667,1.5};return beats[int(lim(std::round(div),0,9))];}
inline double wave(const Params&p,double pos){
 double ph=pos-std::floor(pos);
 switch(int(p.shape)){
  case 0:return std::sin(2*pi*ph);
  case 1:return 1-4*std::abs(ph-.5);
  case 2:return 2*ph-1;
  case 3:return 1-2*ph;
  case 4:return ph<.5?1:-1;
  case 5:{auto n=std::fmod(std::floor(pos),1048576.);auto h=std::sin(n*78.233+29.31)*43758.5453;return 2*(h-std::floor(h))-1;}
  default:{
   const double pair=ph*4;const int base=2*int(pair);const double local=pair-std::floor(pair),edge=.5+.24*p.swing;
   int i=base+(local>=edge);double frac=local<edge?local/edge:(local-edge)/(1-edge);
   double t=p.glide<=0?1:lim(frac/p.glide,0,1);t=t*t*(3-2*t);
   return blend(p.step(i+7),p.step(i),t);
  }
 }
}
inline double modeBlend(double l,double b,double h,double m){
 const double values[]={l,b,h,h+l};int i=std::min(2,int(lim(m,0,3)));return blend(values[i],values[i+1],lim(m-i,0,1));
}
struct Filter {
 double s1=0,s2=0,g=0,k=1;
 void set(double f,double r,double fs){g=std::tan(pi*lim(f,15,fs*.42)/fs);k=1.85-1.91*lim(r,0,1);}
 double run(double x,double mode){
  // Implicit trapezoidal two-integrator SVF; nonlinear damping controls oscillation.
  const double rhs=s1+g*(x-s2);
  double b=lim(rhs/(1+g*g+g*k),-8.,8.);
  for(int j=0;j<5;++j){
   double t=std::tanh(b), damp=k*t+.16*b*b*b;
   b-= (b+g*g*b+g*damp-rhs)/(1+g*g+g*(k*(1-t*t)+.48*b*b));
   b=lim(b,-8.,8.);
  }
  double l=s2+g*b, h=x-l-k*std::tanh(b)-.16*b*b*b;
  s1=lim(2*b-s1,-12,12);s2=lim(2*l-s2,-12,12);
  return modeBlend(l,b,h,mode);
 }
};
// Shared integrator core. Each voice changes the excitation and/or loop dynamics.
struct Cell {
 Filter core,second;
 double memory=0,level=0,previous=0;
 double process(double x,double f,double r,double m,int model,double push,double fs){
  level+=(std::abs(x)-level)*(1-std::exp(-1/(fs*.012)));
  const double amount=lim(level,0,1);
  const double bright=x-previous;
  previous=x;
  double q=r;
  switch(model){
   case 1: // Pressure: compress peaks into a second low-pass pair.
    x=std::tanh(1.7*x)/(1+.42*amount);
    q-=.13*amount;break;
   case 2: // Scream: saturating positive feedback from band state.
    x+=.38*std::tanh(2.4*core.s1);
    q+=.14*(1-r)-.09*amount;break;
   case 3: // Aerial: differentiate the input and couple a second resonator.
    x=.58*x+lim(bright*fs/18000.,-1.5,1.5);
    q+=.16*(1-r);break;
   case 4: // Erosion: level-dependent bias and slew-limited excitation.
    memory+=lim(x-memory,-2600./fs,4500./fs);
    {double bias=.28+.38*amount;
     x=std::tanh(2.7*(x-.62*memory)+bias)-std::tanh(bias);}
    break;
  }
  if(push>0)x+=push*.53*std::tanh(3*core.s1);
  core.set(f,q,fs);
  double y=core.run(x,m);
  if(model==1){
   second.set(1.5*f,.2+.3*r,fs);
   y=.26*y+.74*second.run(std::tanh(1.35*y),0);
  }else if(model==3){
   second.set(f*1.497,.55+.39*r,fs);
   y=.68*y+.45*second.run(.5*y+.5*x,1);
  }
  return y;
 }
};
struct Biquad {
 double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
 void set(double f,double gain,double fs,int kind){
  double A=std::pow(10.,gain/40),w=2*pi*lim(f,10,fs*.45)/fs,c=std::cos(w),s=std::sin(w), beta=std::sqrt(2*A)*s, a0;
  if(kind==0){b0=A*((A+1)-(A-1)*c+beta);b1=2*A*((A-1)-(A+1)*c);b2=A*((A+1)-(A-1)*c-beta);a0=(A+1)+(A-1)*c+beta;a1=-2*((A-1)+(A+1)*c);a2=(A+1)+(A-1)*c-beta;}
  else if(kind==1){b0=A*((A+1)+(A-1)*c+beta);b1=-2*A*((A-1)+(A+1)*c);b2=A*((A+1)+(A-1)*c-beta);a0=(A+1)-(A-1)*c+beta;a1=2*((A-1)-(A+1)*c);a2=(A+1)-(A-1)*c-beta;}
  else {double alpha=s/(2*.65);b0=1+alpha*A;b1=-2*c;b2=1-alpha*A;a0=1+alpha/A;a1=-2*c;a2=1-alpha/A;}
  b0/=a0;b1/=a0;b2/=a0;a1/=a0;a2/=a0;
 }
 double run(double x){double y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;return y;}
 std::complex<double> response(double f,double fs)const{auto z=std::polar(1.,-2*pi*f/fs);return (b0+b1*z+b2*z*z)/(1.+a1*z+a2*z*z);}
};
struct Channel {
 Cell a,b; double fbLP=0,fbDC=0; Biquad shelf,atten,air; double detector=0,dc=0,lastA=0,mod=0;
 double eq(double x){return air.run(atten.run(shelf.run(x)));}
};
class Engine {
 std::array<Channel,2> ch{}; double fs=192000; Params p{}; std::uint64_t tick=0; double phase=0,bpm=120; double inputPower=0,wetPower=0,makeup=1,sumX=0,sumY=0; double actualA=850,actualB=2400,actualMod=0;
 public:
 void prepare(double rate){fs=rate;ch={};tick=0;phase=0;bpm=120;inputPower=wetPower=sumX=sumY=0;makeup=1;}
 void set(Params v){p=v;}
 void setClock(double tempo,double ppq,bool locked){bpm=lim(tempo,20,400);if(locked&&p.sync>.5)phase=ppq/beatsPerCycle(p.division);}
 double getPhase()const{return phase-std::floor(phase);}
 double getMod()const{return actualMod;}
 double getA()const{return actualA;}double getB()const{return actualB;}
 void advance(){
  // Stereo-linked energy matching. Freeze in silence and bound boost to 12 dB.
  const double alpha=1-std::exp(-1/(.3*fs));
  inputPower+=alpha*(sumX-inputPower);wetPower+=alpha*(sumY-wetPower);
  sumX=sumY=0;
  if(inputPower>1.e-7 && wetPower>1.e-9){
   double goal=lim(std::sqrt(inputPower/wetPower),.125,3.98);
   makeup+=(goal-makeup)*(1-std::exp(-1/(fs*(goal<makeup?.06:.65))));
  }
  ++tick;phase+=(p.sync>.5?bpm/60/beatsPerCycle(p.division):p.rate)/fs;if(phase>1048576.)phase-=1048576.;}
 double run(double x,int i){
  auto& c=ch[i]; const double abs=std::abs(x);
  c.detector+=(abs-c.detector)*(1-std::exp(-1/(fs*.001*(abs>c.detector?p.attack:p.release))));
  const double w=wave(p,phase+(i==1?p.stereo*.5:0));
  c.mod+=(w-c.mod)*(1-std::exp(-1/(.0006*fs)));
  double f1=p.f1*std::exp2(3*p.env*c.detector+p.fm*2*lim(x,-1,1)+p.depthA*c.mod);
  double f2=linkedFrequency(p)*std::exp2((2*p.env+3*p.envB)*c.detector+p.depthB*c.mod+2*p.crossfm*lim(c.lastA,-1,1));
  if(i==0){actualA=lim(f1,15,fs*.42);actualB=lim(f2,15,fs*.42);actualMod=c.mod;}
  // Recalculate on audio rate for FM, EQ at lower rate.

  if(tick%32==0){c.shelf.set(p.low,p.boost,fs,0);c.atten.set(p.low*2.7,-p.cut,fs,0);c.air.set(p.high,p.air,fs,2);}
  double u=p.order>.5?c.eq(x):x;
  double gain=db(p.drive);
  double pre=(std::tanh(gain*u+.09)-std::tanh(.09))*.95;
  double loop=std::tanh(1.4*(c.fbLP-c.fbDC));
  double a=c.a.process(pre+p.feedback*loop,f1,p.r1,p.m1,int(p.modelA),p.resDrive,fs);
  c.lastA=a;
  double bin=blend(pre,a,p.route);
  const double d=db(p.interdrive);
  bin=blend(bin,std::tanh(bin*d),lim(p.interdrive/6,0,1));
  double b=c.b.process(bin,f2,p.r2,p.m2,int(p.modelB),p.resDrive,fs);
  c.fbLP+=(b-c.fbLP)*(1-std::exp(-2*pi*p.damping/fs));
  c.fbDC+=(c.fbLP-c.fbDC)*(1-std::exp(-2*pi*35/fs));
  double y=blend(blend(a,b,p.balance),b,p.route);
  y*=blend(1.,lim(.6+.65*pre,0.,1.25),p.am);
  y*=1.-p.depthAmp*.5*(1.-c.mod);
  if(p.order<=.5)y=c.eq(y);
  // mild asymmetric output stage and DC rejection
  y=(std::tanh(.78*y+.035)-std::tanh(.035))/.78;
  c.dc+=(y-c.dc)*(1-std::exp(-2*pi*7/fs));
  y-=c.dc;
  sumX+=x*x;sumY+=y*y;
  y*=blend(1.,makeup,p.match)*db(p.output);
  if(i==1)advance();
  return blend(x,lim(y,-2,2),p.mix);
 }
 void nextMono(){advance();}
};
// small-signal filter transfer, with the same linearized integrator and damping.
inline std::complex<double> filterResponse(double f,double fc,double r,double mode,double fs){
 auto s=std::complex<double>(0,std::tan(pi*f/fs)/std::tan(pi*lim(fc,15,fs*.42)/fs));
 double k=1.85-1.91*lim(r,0,1);auto d=s*s+std::max(.04,k)*s+1.;
 const std::complex<double> values[]={1./d,s/d,s*s/d,(1.+s*s)/d};
 int i=std::min(2,int(lim(mode,0,3)));double t=lim(mode-i,0,1);return (1-t)*values[i]+t*values[i+1];
}
inline std::complex<double> response(Params p,double f,double fs){
 auto a=filterResponse(f,p.f1,p.r1,p.m1,fs); auto b=filterResponse(f,linkedFrequency(p),p.r2,p.m2,fs);
 b*=((1-p.route)+p.route*a);auto h=(1-p.route)*((1-p.balance)*a+p.balance*b)+p.route*b;
 Biquad l,c,t;l.set(p.low,p.boost,fs,0);c.set(p.low*2.7,-p.cut,fs,0);t.set(p.high,p.air,fs,2);
 return (1-p.mix)+p.mix*h*l.response(f,fs)*c.response(f,fs)*t.response(f,fs)*db(p.output)*db(p.drive)*.95/std::pow(std::cosh(.09),2);
}
}
