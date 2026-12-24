// SPDX-License-Identifier: AGPL-3.0-only
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Engine.h"
#include <memory>
using namespace juce;
struct Spec {const char* id; const char* name; float lo,hi,step,def,skew; double dvd::Params::* field;};
static const Spec specs[]{
 {"drive","DRIVE",0,30,.1f,5,1,&dvd::Params::drive},
 {"f1","CUTOFF A",20,18000,1,850,.25f,&dvd::Params::f1},
 {"r1","RES A",0,1,.001f,.55f,1,&dvd::Params::r1},
 {"m1","MORPH A",0,3,.001f,0,1,&dvd::Params::m1},
 {"f2","CUTOFF B",20,18000,1,2400,.25f,&dvd::Params::f2},
 {"r2","RES B",0,1,.001f,.4f,1,&dvd::Params::r2},
 {"m2","MORPH B",0,3,.001f,0,1,&dvd::Params::m2},
 {"route","SERIES",0,1,.001f,.55f,1,&dvd::Params::route},
 {"low","BASS FREQ",20,120,1,60,1,&dvd::Params::low},
 {"boost","BOOST",0,14,.1f,3,1,&dvd::Params::boost},
 {"cut","CUT",0,14,.1f,2,1,&dvd::Params::cut},
 {"high","AIR FREQ",1000,16000,1,4800,.45f,&dvd::Params::high},
 {"air","AIR",0,12,.1f,1,1,&dvd::Params::air},
 {"output","OUTPUT",-24,12,.1f,-4,1,&dvd::Params::output},
 {"mix","WET",0,1,.001f,1,1,&dvd::Params::mix},
 {"env","ENVELOPE",-1,1,.001f,0,1,&dvd::Params::env},
 {"fm","AUDIO FM",0,1,.001f,0,1,&dvd::Params::fm},
 {"order","EQ FIRST",0,1,1,0,1,&dvd::Params::order},
 {"link","HARM LINK",0,1,1,0,1,&dvd::Params::link},
 {"balance","A / B",0,1,.001f,.5f,1,&dvd::Params::balance},
 {"ratio","HARMONIC",0,11,1,0,1,&dvd::Params::ratio},
 {"interdrive","B DRIVE",0,24,.1f,0,1,&dvd::Params::interdrive},
 {"am","INPUT AM",0,1,.001f,0,1,&dvd::Params::am},
 {"crossfm","A → B FM",0,1,.001f,0,1,&dvd::Params::crossfm},
 {"envB","ENV B",-1,1,.001f,0,1,&dvd::Params::envB},
 {"attack","ATTACK",.2f,150,.1f,3,.3f,&dvd::Params::attack},
 {"release","RELEASE",5,1500,1,110,.35f,&dvd::Params::release},
 {"rate","RATE",.03f,20,.001f,1,.3f,&dvd::Params::rate},
 {"sync","SYNC",0,1,1,1,1,&dvd::Params::sync},
 {"division","DIVISION",0,9,1,3,1,&dvd::Params::division},
 {"shape","SHAPE",0,6,1,0,1,&dvd::Params::shape},
 {"depthA","LFO A",-4,4,.01f,0,1,&dvd::Params::depthA},
 {"depthB","LFO B",-4,4,.01f,0,1,&dvd::Params::depthB},
 {"depthAmp","LFO AMP",0,1,.001f,0,1,&dvd::Params::depthAmp},
 {"stereo","STEREO",0,1,.001f,0,1,&dvd::Params::stereo},
 {"swing","SWING",-1,1,.001f,0,1,&dvd::Params::swing},
 {"glide","GLIDE",0,1,.001f,.12f,1,&dvd::Params::glide},
 {"modelA","CELL A MODEL",0,4,1,0,1,&dvd::Params::modelA},
 {"modelB","CELL B MODEL",0,4,1,0,1,&dvd::Params::modelB},
 {"feedback","B TO A",-1,1,.001f,0,1,&dvd::Params::feedback},
 {"damping","DAMP FREQ",100,16000,1,2600,.32f,&dvd::Params::damping},
 {"resDrive","RES DRIVE",0,1,.001f,0,1,&dvd::Params::resDrive},
 {"match","LEVEL MATCH",0,1,.001f,0,1,&dvd::Params::match},
 {"step1","1",-1,1,.01f,1,1,&dvd::Params::step1},
 {"step2","2",-1,1,.01f,-.5f,1,&dvd::Params::step2},
 {"step3","3",-1,1,.01f,.5f,1,&dvd::Params::step3},
 {"step4","4",-1,1,.01f,-1,1,&dvd::Params::step4},
 {"step5","5",-1,1,.01f,.8f,1,&dvd::Params::step5},
 {"step6","6",-1,1,.01f,-.3f,1,&dvd::Params::step6},
 {"step7","7",-1,1,.01f,.3f,1,&dvd::Params::step7},
 {"step8","8",-1,1,.01f,-.7f,1,&dvd::Params::step8}
};
static AudioProcessorValueTreeState::ParameterLayout layout(){
 AudioProcessorValueTreeState::ParameterLayout l;
 for(auto& s:specs) l.add(std::make_unique<AudioParameterFloat>(ParameterID{s.id,1},s.name,NormalisableRange<float>(s.lo,s.hi,s.step,s.skew),s.def));
 return l;
}
static constexpr size_t count=sizeof(specs)/sizeof(specs[0]);
class Editor;
class Processor final:public AudioProcessor {
 public:
 AudioProcessorValueTreeState tree{*this,nullptr,"DVD_FILTER",layout()};
 dvd::Engine engine; std::unique_ptr<dsp::Oversampling<float>> os;
 std::atomic<float> peakIn{0},peakOut{0},livePhase{0},liveA{850},liveB{2400},liveMod{0}; std::atomic<double> plotRate{192000};
 dvd::Params current{}; double smoothing=0.001;
 Processor():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)){}
 const String getName()const override{return "dvd.filterbank";}
 bool acceptsMidi()const override{return false;} bool producesMidi()const override{return false;} bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return .2;}
 int getNumPrograms()override{return 1;} int getCurrentProgram()override{return 0;} void setCurrentProgram(int)override{} const String getProgramName(int)override{return {};}void changeProgramName(int,const String&)override{}
 bool isBusesLayoutSupported(const BusesLayout& l)const override {auto o=l.getMainOutputChannelSet();return o==l.getMainInputChannelSet()&&(o==AudioChannelSet::mono()||o==AudioChannelSet::stereo());}
 dvd::Params read()const {dvd::Params p;for(auto& s:specs)p.*(s.field)=tree.getRawParameterValue(s.id)->load();return p;}
 void prepareToPlay(double sr,int n)override{
  os=std::make_unique<dsp::Oversampling<float>>(getTotalNumOutputChannels(),2,dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,true,true);
  os->initProcessing(size_t(n));os->reset();setLatencySamples(int(os->getLatencyInSamples()));
  engine.prepare(sr*4);plotRate.store(sr*4);current=read();smoothing=1-std::exp(-1/(sr*4*.012));
 }
 void releaseResources()override{os.reset();}
 void processBlock(AudioBuffer<float>& buf,MidiBuffer&)override{
  ScopedNoDenormals no; if(!os||buf.getNumSamples()==0)return;
  auto n=buf.getNumChannels();float a=0,b=0;
  for(int c=0;c<n;++c)a=std::max(a,buf.getMagnitude(c,0,buf.getNumSamples()));
  dsp::AudioBlock<float> block(buf);auto up=os->processSamplesUp(block);auto target=read();
  double bpm=120,ppq=0;bool locked=false;
  if(auto* ph=getPlayHead())if(auto pos=ph->getPosition()){
   if(auto b=pos->getBpm())bpm=*b;
   if(auto q=pos->getPpqPosition()){ppq=*q;locked=pos->getIsPlaying();}
  }
  current.sync=target.sync;current.division=target.division;
  engine.set(current);engine.setClock(bpm,ppq,locked);
  for(size_t j=0;j<up.getNumSamples();++j){
   for(auto& s:specs){auto& v=current.*(s.field);auto t=target.*(s.field);v=s.step==1&&s.lo>=0&&s.hi<=11?t:v+smoothing*(t-v);}
   engine.set(current);
   for(int c=0;c<n;++c){auto* x=up.getChannelPointer(size_t(c));x[j]=float(engine.run(x[j],c));}
   if(n==1)engine.nextMono();
  }
  os->processSamplesDown(block);
  for(int c=0;c<n;++c)b=std::max(b,buf.getMagnitude(c,0,buf.getNumSamples()));
  peakIn.store(a);peakOut.store(b);livePhase.store(float(engine.getPhase()));liveA.store(float(engine.getA()));liveB.store(float(engine.getB()));liveMod.store(float(engine.getMod()));
 }
 bool hasEditor()const override{return true;} AudioProcessorEditor* createEditor()override;
 void getStateInformation(MemoryBlock& dest)override{auto xml=tree.copyState().createXml();copyXmlToBinary(*xml,dest);}
 void setStateInformation(const void* data,int bytes)override{auto xml=getXmlFromBinary(data,bytes);if(xml&&xml->hasTagName(tree.state.getType()))tree.replaceState(ValueTree::fromXml(*xml));}
};
namespace design {
 const Colour bg(0xffc7c9c4),panel(0xffd5d7d1),paper(0xffe6e8df),ink(0xff232b30),blue(0xff2449cb),faint(0xff9fa6a1),screen(0xff15243b),mint(0xffa6e2c4);
 inline void label(Graphics&g,Rectangle<int> r,String s,float size,Colour colour=ink,Justification j=Justification::centredLeft){g.setColour(colour);g.setFont(FontOptions(size));g.drawText(s,r,j);}
 struct KnobLook:LookAndFeel_V4{
  void drawRotarySlider(Graphics&g,int x,int y,int w,int h,float pos,float start,float end,Slider&)override{
   auto box=Rectangle<float>(float(x),float(y),float(w),float(h)).reduced(9);float rad=std::min(box.getWidth(),box.getHeight())*.5f;auto c=box.getCentre();
   Path track;track.addCentredArc(c.x,c.y,rad,rad,0,start,end,true);g.setColour(faint);g.strokePath(track,PathStrokeType(2));
   Path active;active.addCentredArc(c.x,c.y,rad,rad,0,start,start+(end-start)*pos,true);g.setColour(blue);g.strokePath(active,PathStrokeType(3));
   g.setColour(ink);g.fillEllipse(c.x-rad+6,c.y-rad+6,2*rad-12,2*rad-12);
   g.setColour(paper);g.fillEllipse(c.x-rad+9,c.y-rad+9,2*rad-18,2*rad-18);
   auto angle=start+(end-start)*pos;g.setColour(blue);g.drawLine(c.x,c.y,c.x+std::sin(angle)*(rad-11),c.y-std::cos(angle)*(rad-11),2.5f);
  }
 };
}
class Editor final:public AudioProcessorEditor,private Timer{
 Processor& p; design::KnobLook look;
 std::array<std::unique_ptr<Slider>,count> knobs;
 std::array<std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment>,count> links;
 std::array<Rectangle<int>,count> places{};
 Rectangle<int> graph{26,285,790,126}, wavebox{26,470,386,87};
 std::array<Rectangle<int>,8> stepRects{};
 std::unique_ptr<ComboBox> presets;
 void place(const char* id,int x,int y,int w,int h){for(size_t i=0;i<count;++i)if(String(specs[i].id)==id)places[i]={x,y,w,h};}
 void param(const char* id,double val){if(auto* a=p.tree.getParameter(id)){a->beginChangeGesture();a->setValueNotifyingHost(a->convertTo0to1(float(val)));a->endChangeGesture();}}
 void loadPreset(int n){
  for(const auto& s:specs)param(s.id,s.def);
  if(n==2){param("drive",14);param("f1",430);param("f2",2100);param("r1",.75);param("r2",.54);param("m2",1);param("route",.45);param("boost",6);param("cut",3);param("depthA",1.3);param("depthB",-.7);param("division",5);}
  if(n==3){param("drive",17);param("route",.33);param("m1",1);param("m2",1);param("f1",900);param("f2",3300);param("r1",.72);param("shape",6);param("depthA",2.5);param("depthB",-1.2);param("depthAmp",.33);param("division",5);param("swing",.3);}
  if(n==4){param("drive",24);param("f1",1200);param("f2",2800);param("m1",2);param("m2",1);param("route",.75);param("fm",.42);param("crossfm",.71);param("interdrive",9);param("am",.2);param("envB",.55);param("output",-8);}
  if(n>=6){param("match",1);param("output",-2);param("mix",.85);}
  if(n==6){param("modelA",1);param("modelB",1);param("drive",10);param("f1",1500);param("f2",5400);param("boost",5);param("cut",3);param("env",.5);param("feedback",.12);}
  if(n==7){param("modelA",2);param("modelB",1);param("r1",.71);param("f1",380);param("f2",3200);param("resDrive",.38);param("feedback",-.25);param("depthA",1.4);param("division",5);param("output",-6);}
  if(n==8){param("modelA",3);param("modelB",3);param("m1",1);param("m2",1);param("route",.12);param("f1",1400);param("link",1);param("ratio",5);param("depthA",.7);param("depthB",-.7);param("stereo",.6);param("division",6);}
  if(n==9){param("modelA",4);param("modelB",2);param("drive",16);param("m2",1);param("f1",1900);param("f2",720);param("feedback",.41);param("damping",1050);param("crossfm",.42);param("route",.68);param("output",-5);}
  if(n==5){param("drive",8);param("f1",600);param("f2",2400);param("link",1);param("ratio",8);param("shape",5);param("depthA",1.1);param("depthB",.65);param("division",6);param("stereo",.5);param("mix",.75);}
 }
 public:
 explicit Editor(Processor& proc):AudioProcessorEditor(proc),p(proc){
  setSize(1160,760);
  place("modelA",468,231,110,46);place("modelB",669,231,110,46);
  place("feedback",147,665,132,81);place("damping",305,665,132,81);
  place("resDrive",462,665,132,81);place("match",620,665,132,81);
  // Large cutoff and route controls, small auxiliary knobs, sliders for rhythm.
  place("drive",28,102,90,120);place("fm",117,126,69,96);place("am",186,126,69,96);
  place("f1",285,104,121,128);place("r1",405,122,78,105);place("m1",485,122,90,105);
  place("f2",600,104,121,128);place("r2",721,122,78,105);place("m2",799,122,90,105);
  place("route",910,102,104,122);place("balance",1020,102,105,122);
  place("interdrive",30,234,79,43);place("crossfm",115,234,79,43);
  place("link",280,234,75,43);place("ratio",361,234,94,43);
  place("mix",925,234,88,43);place("output",1020,234,100,43);
  place("low",842,309,94,99);place("boost",940,309,94,99);place("cut",1038,309,94,99);
  place("high",842,424,94,92);place("air",940,424,94,92);place("order",1040,436,86,76);
  place("shape",28,565,92,85);place("rate",123,565,87,85);place("sync",212,565,82,85);place("division",298,565,99,85);
  place("depthA",430,467,86,97);place("depthB",522,467,86,97);place("depthAmp",614,467,86,97);place("stereo",706,467,88,97);
  place("env",430,577,86,85);place("envB",522,577,86,85);place("attack",614,577,86,85);place("release",706,577,88,85);
  place("swing",842,669,90,77);place("glide",940,669,90,77);
  for(int n=0;n<8;++n){int x=840+n*37;stepRects[n]={x,554,32,104};place(("step"+std::to_string(n+1)).c_str(),x,554,32,104);}
  for(size_t i=0;i<count;++i){
   const auto& s=specs[i];auto k=std::make_unique<Slider>();bool step=i>=count-8,compact=places[i].getHeight()<50;
   k->setSliderStyle(step?Slider::LinearVertical:compact?Slider::LinearHorizontal:Slider::RotaryHorizontalVerticalDrag);
   k->setTextBoxStyle(step?Slider::NoTextBox:Slider::TextBoxBelow,false,std::min(86,places[i].getWidth()-4),17);
   k->setLookAndFeel(&look);k->setDoubleClickReturnValue(true,s.def);
   k->setColour(Slider::textBoxTextColourId,design::ink);k->setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);k->setColour(Slider::textBoxBackgroundColourId,design::paper);
   k->setColour(Slider::trackColourId,design::blue);k->setColour(Slider::thumbColourId,design::blue);k->setColour(Slider::backgroundColourId,design::faint);
   String id(s.id);
   if(id=="modelA"||id=="modelB"){
    k->textFromValueFunction=[](double v){return StringArray{"Classic","Pressure","Scream","Aerial","Erosion"}[jlimit(0,4,int(v))];};
    k->setTextBoxIsEditable(false);
   }
   if(id=="damping")k->setTextValueSuffix(" Hz");
   if(id=="m1"||id=="m2")k->textFromValueFunction=[](double v){StringArray a{"LP","BP","HP","NOTCH"};int n=jlimit(0,3,int(v));double t=v-n;return t<.02||n==3?a[n]:a[n]+">"+a[n+1];};
   if(id=="order"||id=="link"||id=="sync")k->textFromValueFunction=[](double v){return String(v>.5?"ON":"OFF");};
   if(id=="ratio")k->textFromValueFunction=[](double v){return StringArray{"AUTO","1/4","1/2","2/3","1:1","3:2","2:1","3:1","4:1","5:1","6:1","8:1"}[jlimit(0,11,int(v))];};
   if(id=="division")k->textFromValueFunction=[](double v){return StringArray{"1/32","1/16","1/8","1/4","1/2","1 BAR","2 BAR","4 BAR","1/4T","1/4D"}[jlimit(0,9,int(v))];};
   if(id=="shape")k->textFromValueFunction=[](double v){return StringArray{"SINE","TRI","RAMP","FALL","PULSE","S&H","RHYTHM"}[jlimit(0,6,int(v))];};
   if(id=="f1"||id=="f2"||id=="low"||id=="high"||id=="rate")k->setTextValueSuffix(" Hz");
   if(id=="drive"||id=="boost"||id=="cut"||id=="air"||id=="output"||id=="interdrive")k->setTextValueSuffix(" dB");
   if(id=="attack"||id=="release")k->setTextValueSuffix(" ms");
   if(id=="depthA"||id=="depthB")k->setTextValueSuffix(" oct");
   if(id=="m1"||id=="m2"||id=="ratio"||id=="division"||id=="shape"||id=="order"||id=="link"||id=="sync")k->setTextBoxIsEditable(false);
   addAndMakeVisible(*k);knobs[i]=std::move(k);links[i]=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.tree,s.id,*knobs[i]);
  }
  presets=std::make_unique<ComboBox>();presets->addItem("INIT / COIL",1);presets->addItem("DUB CURRENT",2);presets->addItem("RHYTHM MACHINE",3);presets->addItem("CORROSION",4);presets->addItem("DRIFT FIELD",5);presets->addItem("PRESSURE BUS",6);presets->addItem("SCREAM SWEEP",7);presets->addItem("AERIAL PAIR",8);presets->addItem("ERODED RETURN",9);presets->setTextWhenNothingSelected("Load patch...");presets->onChange=[this]{loadPreset(presets->getSelectedId());presets->setSelectedId(0,dontSendNotification);};addAndMakeVisible(*presets);
  resized();startTimerHz(24);
 }
 ~Editor()override{stopTimer();for(auto& k:knobs)k->setLookAndFeel(nullptr);}
 void resized()override{for(size_t i=0;i<knobs.size();++i)if(knobs[i])knobs[i]->setBounds(places[i].withTrimmedTop(15));if(presets)presets->setBounds(901,14,230,30);}
 void timerCallback()override{repaint();}
 void paint(Graphics&g)override{
  using namespace design;
  g.fillAll(bg);g.setColour(ink);g.fillRect(0,0,getWidth(),58);
  label(g,{23,5,275,48},"dvd.filterbank",29,paper);label(g,{320,9,510,40},"HYBRID LABORATORY / DUAL NONLINEAR PROCESSOR",12,paper);
  auto section=[&](Rectangle<int> r,String name){g.setColour(panel);g.fillRect(r);g.setColour(faint);g.drawRect(r);auto title=r.removeFromTop(25).reduced(9,0);label(g,title,name,12);};
  section({17,69,249,210},"INPUT / EXCITATION");section({274,69,310,210},"01 / CELL A");section({592,69,299,210},"02 / CELL B");section({899,69,244,210},"ROUTING / OUTPUT");
  section({17,280,805,140},"CORE RESPONSE / EXCLUDES COLOUR AND FEEDBACK");
  section({831,280,312,246},"PASSIVE-STYLE EQ");
  section({17,435,805,315},"MODULATION / ENVELOPE");
  section({831,535,312,215},"RHYTHM / 8 STEPS");
  auto q=p.read();auto sr=p.plotRate.load();
  Rectangle<int> chart(26,306,787,103);g.setColour(screen);g.fillRect(chart);
  for(int f:{30,100,300,1000,3000,10000}){float xx=chart.getX()+chart.getWidth()*float(std::log(f/20.)/std::log(1000.));g.setColour(Colour(0xff41526a));g.drawVerticalLine(int(xx),float(chart.getY()),float(chart.getBottom()));label(g,{int(xx)+3,chart.getY(),40,14},f<1000?String(f):String(f/1000)+"k",9,mint);}
  g.setColour(Colour(0xff53667d));g.drawHorizontalLine(chart.getCentreY(),chart.getX(),chart.getRight());
  q.f1=p.liveA.load();q.f2=p.liveB.load();q.link=0;
  auto curve=[&](int which,Colour color){Path path;for(int x=0;x<chart.getWidth();++x){double f=20*std::pow(1000.,double(x)/chart.getWidth());std::complex<double> h=which==0?dvd::filterResponse(f,q.f1,q.r1,q.m1,sr):which==1?dvd::filterResponse(f,q.f2,q.r2,q.m2,sr):dvd::response(q,f,sr);float y=chart.getCentreY()-float(dvd::lim(20*std::log10(std::max(.0001,std::abs(h))),-26,26))*1.65f;if(x==0)path.startNewSubPath(float(chart.getX()),y);else path.lineTo(float(chart.getX()+x),y);}g.setColour(color);g.strokePath(path,PathStrokeType(which==2?2.f:1.f));};
  curve(0,Colour(0xffb3abb2));curve(1,Colour(0xff829fee));curve(2,mint);
  auto meter=[&](int x,float v,Colour col){g.setColour(screen);g.fillRect(x,88,65,6);float k=float(dvd::lim((20*std::log10(std::max(.00001f,v))+60)/60,0,1));g.setColour(v>1?Colours::orange:col);g.fillRect(x,88,int(k*65),6);};
  meter(183,p.peakIn.load(),blue);meter(1062,p.peakOut.load(),blue);
  auto mod=p.read();
  g.setColour(screen);g.fillRect(wavebox);g.setColour(Colour(0xff41526a));g.drawHorizontalLine(wavebox.getCentreY(),wavebox.getX(),wavebox.getRight());
  Path w;for(int i=0;i<wavebox.getWidth();++i){float y=wavebox.getCentreY()-float(dvd::wave(mod,double(i)/wavebox.getWidth()))*(wavebox.getHeight()*.42f);if(i==0)w.startNewSubPath(float(wavebox.getX()),y);else w.lineTo(float(wavebox.getX()+i),y);}
  g.setColour(mint);g.strokePath(w,PathStrokeType(1.8f));float cursor=wavebox.getX()+p.livePhase.load()*wavebox.getWidth();g.setColour(Colours::white);g.drawVerticalLine(int(cursor),float(wavebox.getY()),float(wavebox.getBottom()));
  if(int(mod.shape)==6){int n=std::min(7,int(p.livePhase.load()*8));g.setColour(blue.withAlpha(.22f));g.fillRect(stepRects[n]);}
  for(size_t i=0;i<count;++i){auto r=places[i];label(g,{r.getX(),r.getY(),r.getWidth(),15},specs[i].name,10,ink,Justification::centred);}
  label(g,{29,684,115,22},"EXCITATION",13,blue);
  label(g,{29,706,115,20},"B return to A",11);
 }
};
AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor;}
