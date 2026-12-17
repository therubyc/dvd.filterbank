// SPDX-License-Identifier: AGPL-3.0-only
#include "../Source/Engine.h"
#include <iostream>
#include <fstream>
#include <random>
#include <cstdlib>
int main(int argc,char** argv){
 using namespace dvd;
 Engine e; std::mt19937 rng(42);std::uniform_real_distribution<double> noise(-1,1);
 double max=0;
 for(double fs:{44100.,48000.,96000.,192000.}){
  e.prepare(fs);Params p;
  for(int i=0;i<80000;++i){
   if(i%4000==0){p.drive=30;p.f1=20*std::pow(900.,(noise(rng)+1)/2);p.f2=20*std::pow(900.,(noise(rng)+1)/2);p.r1=p.r2=(noise(rng)+1)/2;p.route=(noise(rng)+1)/2;p.m1=(i/4000)%4;p.m2=(i/4000+1)%4;p.fm=1;p.env=.9;p.boost=p.cut=14;p.air=12;p.order=(i/4000)%2;e.set(p);}
   for(int c=0;c<2;++c){double x=e.run(noise(rng)*.6,c);if(!std::isfinite(x)||std::abs(x)>2.01)return 1;max=std::max(max,std::abs(x));}
  }
 }
 std::cout<<"Stress: stereo, four sample rates, all filter types, changing routing and EQ; peak "<<max<<"\n";
 e.prepare(192000);Params p;p.mix=0;e.set(p);for(int i=0;i<1000;++i){double x=noise(rng);if(std::abs(e.run(x,0)-x)>1e-12)return 2;e.nextMono();}
 // Input impulse compared to small-signal response with modulation off.
 p=Params{};p.drive=0;p.output=0;p.r1=.3;p.r2=.3;p.boost=p.cut=p.air=0;e.prepare(192000);e.set(p);
 std::complex<double> acc=0.;double f=500;for(int i=0;i<32768;++i){double y=e.run(i==0?1e-5:0.,0)/1e-5;e.nextMono();acc+=y*std::polar(1.,-2*pi*f*i/192000.);}
 double predicted=std::abs(response(p,f,192000.));
 if(std::abs(20*std::log10(std::abs(acc)/predicted))>.25){std::cerr<<"Response mismatch "<<std::abs(acc)<<" "<<predicted<<"\n";return 3;}
 std::cout<<"Dry null and static response match passed.\n";
 // RHYTHM: all eight values editable, tempo cycle and stereo offset.
 p=Params{};p.shape=6;p.glide=0;p.swing=0;p.step3=-.22;
 for(int k=0;k<8;++k){if(std::abs(wave(p,(k+.5)/8.)-p.step(k))>1e-8)return 6;}
 e.prepare(48000);p.sync=1;p.division=3;p.depthA=2;p.depthB=-2;p.depthAmp=.5;e.set(p);e.setClock(120,.25,true);
 if(std::abs(e.getPhase()-.25)>1e-8)return 7;
 for(int i=0;i<12000;++i){auto y=e.run(.25*std::sin(i*.1),0);e.nextMono();if(!std::isfinite(y))return 8;}
 if(std::abs(e.getPhase()-.75)>1e-6)return 9;
 if(std::abs(e.getA()-p.f1)<10)return 10;
 // Extreme morphing, FM, linking and all LFO waveforms simultaneously.
 for(int i=0;i<100000;++i){if(i%5000==0){p.shape=(i/5000)%7;p.m1=3*(noise(rng)+1)/2;p.m2=3*(noise(rng)+1)/2;p.depthA=4;p.depthB=-4;p.stereo=1;p.crossfm=1;p.fm=1;p.am=1;p.interdrive=24;p.link=1;p.ratio=(i/5000)%12;p.r1=p.r2=.98;p.drive=30;e.set(p);}
  for(int c=0;c<2;++c){double y=e.run(.85*noise(rng),c);if(!std::isfinite(y)||std::abs(y)>2.01)return 11;}}
 std::cout<<"Sync clock, rhythm steps, depth, morph and cross-FM checks passed.\n";
 if(argc==3){std::ifstream in(argv[1],std::ios::binary);std::ofstream out(argv[2],std::ios::binary);if(!in||!out)return 4;float x,y;e.prepare(192000);
  int i=0;while(in.read(reinterpret_cast<char*>(&x),4)){double t=i/192000.;p=Params{};
   if(t<4){p.mix=0;}else if(t<8){p.f1=900+400*std::sin(t*2);p.f2=3600;p.r1=.65;p.r2=.45;p.drive=12;p.route=.35;p.m2=1;p.output=-2;p.boost=5;p.cut=3;p.air=4;p.env=.4;}
   else if(t<12){p.f1=320+180*std::sin(t*1.6);p.f2=1200;p.r1=.75;p.r2=.63;p.drive=19;p.route=.75;p.m2=1;p.output=2;p.boost=6;p.cut=3;p.fm=.23;p.env=.75;}
   else {p.f1=1300+900*std::sin(t*2.7);p.f2=2600;p.r1=.78;p.r2=.7;p.drive=23;p.route=.45;p.m1=2;p.m2=1;p.output=-1;p.fm=.65;p.env=.45;p.boost=4;p.cut=3;p.air=3;}
   e.set(p);y=float(e.run(x,0));e.nextMono();out.write(reinterpret_cast<char*>(&y),4);++i;}
  if(!out)return 5;
 }
}
