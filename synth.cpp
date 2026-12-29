#include "DistrhoPlugin.hpp"
#include "presets.h"
#include <cmath>
#include <vector>
START_NAMESPACE_DISTRHO
struct Def{const char*n;float d,lo,hi;};
enum{PRE,ATK,DEC,SUS,REL,VOL,VOICES,BEND,TUNE,VEL,CUT,CHO,REV,DLY,DIST,F0,F1,F2,G0,G1,G2,Q0,Q1,Q2,FX0,FX1,FX2,AM0,AM1,AM2,NP};
static const Def D[NP]={{"Preset",0,0,0},{"Attack",15,0,100},{"Decay",35,0,100},{"Sustain",70,0,100},{"Release",40,0,100},{"Volume",80,0,100},{"Voices",50,0,100},{"Pitch bend",50,0,100},{"Tune",50,0,100},{"Velocity",75,0,100},{"Cutoff",100,0,100},{"Chorus",0,0,100},{"Reverb",15,0,100},{"Delay",0,0,100},{"Distortion",0,0,100},
{"Low Freq",120,20,20000},{"Mid Freq",1000,20,20000},{"High Freq",6000,20,20000},{"Low Gain",3,-12,12},{"Mid Gain",-2,-12,12},{"High Gain",4,-12,12},{"Low Q",1,.3f,8},{"Mid Q",1.5f,.3f,8},{"High Q",1,.3f,8},{"FX 1",0,0,7},{"FX 2",0,0,7},{"FX 3",0,0,7},{"Amount 1",50,0,100},{"Amount 2",50,0,100},{"Amount 3",50,0,100}};
struct Biquad{float b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
 void set(float B0,float B1,float B2,float A0,float A1,float A2){b0=B0/A0;b1=B1/A0;b2=B2/A0;a1=A1/A0;a2=A2/A0;}
 void make(int type,float f,float q,float db,float sr){f=std::fmin(f,sr*.45f);float w=6.2831853f*f/sr,c=std::cos(w),al=std::sin(w)/(2*q),A=std::pow(10.f,db/40);
  if(type==0)set((1-c)/2,1-c,(1-c)/2,1+al,-2*c,1-al);else if(type==1)set(al,0,-al,1+al,-2*c,1-al);else set(1+al*A,-2*c,1-al*A,1+al/A,-2*c,1-al/A);}
 float run(float x){float y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;return y;}};
struct Voice{bool on=false,held=false;int note=0;uint32_t age=0;float p1=0,p2=0,pm=0,lfo=0,env=0,vel=1,t=0,cenv=0;Biquad lp,form[2];};
struct Line{std::vector<float>b;int w=0;void init(int n){b.assign(n,0);w=0;}
 float read(float d){float r=w-d;while(r<0)r+=b.size();int i=(int)r;float f=r-i;return b[i%b.size()]*(1-f)+b[(i+1)%b.size()]*f;}
 void write(float x){b[w]=x;w=(w+1)%b.size();}};
static float blep(float t,float dt){if(t<dt){t/=dt;return t+t-t*t-1;}if(t>1-dt){t=(t-1)/dt;return t*t+t+t+1;}return 0;}
static float osc(int w,float p,float dt){p-=std::floor(p);
 if(w==0)return 2*p-1-blep(p,dt);
 if(w==1)return (p<.5f?1.f:-1.f)+blep(p,dt)-blep(std::fmod(p+.5f,1.f),dt);
 if(w==2)return std::sin(6.2831853f*p);
 return 4*std::fabs(p-.5f)-1;}
struct Slot{Line d,c[4];Biquad ap;float lfo=0,env=0;
 void init(float sr){d.init(int(sr*.4f));const int n[4]={1116,1277,1422,1557};for(int i=0;i<4;i++)c[i].init(int(n[i]*sr/44100));ap=Biquad();lfo=env=0;}
 float run(int t,float a,float x,float sr){
  if(t==1){float w=0;for(auto&l:c){float y=l.read(l.b.size()-1);l.write(x*.25f+y*.8f);w+=y;}return x*(1-a*.4f)+w*a*.5f;}
  if(t==2||t==6){lfo+=(t==2?.8f:.25f)/sr;lfo-=std::floor(lfo);float y=d.read(sr*((t==2?.008f:.002f)+std::sin(6.2831853f*lfo)*(t==2?.002f:.0008f)));d.write(x+(t==6?y*.7f:0));return x+y*a*.7f;}
  if(t==3){float y=d.read(sr*.375f);d.write(x+y*.45f);return x+y*a*.7f;}
  if(t==4)return x+a*(std::tanh(x*(1+20*a))*.6f-x);
  if(t==5){lfo+=.5f/sr;lfo-=std::floor(lfo);float f=800+600*std::sin(6.2831853f*lfo),w=6.2831853f*f/sr,k=std::cos(w),al=std::sin(w)/2;ap.set(1-al,-2*k,1+al,1+al,-2*k,1-al);return x+ap.run(x)*a*.9f;}
  if(t==7){env=std::fmax(std::fabs(x),env*(1-1/(sr*.25f)));float th=std::pow(10.f,-1.5f*a),g=env>th?std::pow(env/th,-.75f):1;return x*g*std::pow(10.f,.6f*a);}
  return x;}};
class Sutk:public Plugin{
 Slot slot[3];
 float v[NP];Voice vs[16];Biquad eq[2][3];Line cho,dly,comb[2][4],ap[2][2];float damp[2][4]={},clfo=0;uint32_t age=0,seed=1;
public:
 Sutk():Plugin(NP,0,0){for(int i=0;i<NP;i++)v[i]=D[i].d;reset();}
protected:
 const char*getLabel()const override{return "SutkiewiczSynth";}
 const char*getMaker()const override{return "Sutkiewicz";}
 const char*getLicense()const override{return "ISC";}
 uint32_t getVersion()const override{return d_version(1,0,0);}
 void initParameter(uint32_t i,Parameter&p)override{p.hints=kParameterIsAutomatable;p.name=D[i].n;String s(D[i].n);s.toBasic();p.symbol=s;p.ranges.def=D[i].d;p.ranges.min=D[i].lo;p.ranges.max=D[i].hi;
  if(i==PRE){p.hints|=kParameterIsInteger;p.ranges.max=NPRESETS-1;auto*e=new ParameterEnumerationValue[NPRESETS];for(int k=0;k<NPRESETS;k++){e[k].value=k;e[k].label=PRESETS[k].name;}p.enumValues.count=NPRESETS;p.enumValues.restrictedMode=true;p.enumValues.values=e;}}
 float getParameterValue(uint32_t i)const override{return v[i];}
 void setParameterValue(uint32_t i,float x)override{v[i]=x;}
 void reset(){float k=getSampleRate()/44100.f;cho.init(int(2000*k));dly.init(int(getSampleRate()*.4));
  const int c[4]={1116,1277,1422,1557},a[2]={556,341};for(int ch=0;ch<2;ch++){for(int j=0;j<4;j++)comb[ch][j].init(int((c[j]+ch*23)*k));for(int j=0;j<2;j++)ap[ch][j].init(int((a[j]+ch*23)*k));}
  for(auto&x:vs)x=Voice();for(auto&f:slot)f.init(getSampleRate());}
 void activate()override{reset();}
 void sampleRateChanged(double)override{reset();}
 void noteOn(int n,int vel){int max=1+int(v[VOICES]*.15f+.5f);Voice*s=nullptr,*old=&vs[0];int count=0;
  for(auto&x:vs){if(x.on){count++;if(!old->on||x.age<old->age)old=&x;}else if(!s)s=&x;}
  if(count>=max||!s)s=old;*s=Voice();s->on=s->held=true;s->note=n;s->age=++age;s->vel=vel/100.f;}
 void render(float*L,float*R,uint32_t from,uint32_t to){
  const Preset&p=PRESETS[int(v[PRE]+.5f)];const float sr=getSampleRate(),cm=std::pow(1000.f,v[CUT]/100-1);
  auto cl=[&](float c){return std::fmax(30.f,std::fmin(18000.f,c*cm));};
  const float A=.002f+p.att+std::pow(v[ATK]/100,3)*5,Dc=(.02f+std::pow(v[DEC]/100,2)*4)*p.dec,S=v[SUS]/100*p.sus,Rl=.01f+p.rel+std::pow(v[REL]/100,2)*4;
  const float dk=1-std::exp(-1/(sr*(Dc/4+.001f))),rk=std::exp(-5/(sr*Rl));
  const bool wob=std::strstr(p.name,"Wobble");
  static const float VF[5][2]={{800,1150},{350,800},{300,2300},{500,900},{550,1800}};
  for(int ch=0;ch<2;ch++)for(int b=0;b<3;b++)eq[ch][b].make(2,v[F0+b],v[Q0+b],v[G0+b],sr);
  for(uint32_t i=from;i<to;i++){float mono=0;
   for(auto&x:vs){if(!x.on)continue;
    float hz=440*std::pow(2.f,(x.note-69+(v[TUNE]-50)*.02f+(v[BEND]-50)*.04f)/12);
    if(((int(x.t*sr))&31)==0){float c=cl(p.cut)+(cl(p.cut*(1+p.sweep))-cl(p.cut))*std::exp(-x.t/(.25f*p.dec+.001f));
     if(wob)c+=cl(p.cut)*4*std::sin(6.2831853f*4*x.t);
     x.lp.make(0,std::fmax(30.f,c),p.sweep>5?2.5f:1.1f,0,sr);
     if(p.vowel)for(int k=0;k<2;k++)x.form[k].make(1,VF[p.vowel-1][k],5,0,sr);}
    float h2=hz*p.ratio*std::pow(2.f,p.det/1200),h1=hz;
    if(p.fm>0){h1+=std::sin(6.2831853f*x.pm)*p.fm*hz;x.pm+=h2/sr;x.pm-=std::floor(x.pm);}
    float s=osc(p.wave,x.p1,std::fabs(h1)/sr+1e-6f)*(1-p.mix)+osc(p.wave,x.p2,h2/sr)*p.mix;
    x.p1+=h1/sr;x.p1-=std::floor(x.p1);x.p2+=h2/sr;x.p2-=std::floor(x.p2);
    if(p.noise>0){seed=seed*196314165u+907633515u;s+=(seed/2147483648.f-1)*std::fmin(p.noise,1.f);}
    s=x.lp.run(s);if(p.vowel)s=x.form[0].run(s)*1.3f+x.form[1].run(s)*.9f;
    float peak=.22f*x.vel*v[VEL]/75;
    if(x.held){if(x.t<A)x.env=peak*x.t/A;else x.env+=(peak*S-x.env)*dk;}else x.env*=rk;
    if(x.env<1e-5f&&(!x.held||(x.t>A&&S==0)))x.on=false;
    mono+=s*x.env;x.t+=1/sr;}
   if(v[DIST]>0){float a=v[DIST]/100;mono+=a*(std::tanh(mono*(1+20*a))*.6f-mono);}
   for(int n=0;n<3;n++)mono=slot[n].run(int(v[FX0+n]+.5f),v[AM0+n]/100,mono,sr);
   float echo=dly.read(sr*.375f);dly.write(mono+echo*.45f);mono+=echo*v[DLY]/100*.7f;
   clfo+=.8f/sr;clfo-=std::floor(clfo);cho.write(mono);
   float out[2];for(int ch=0;ch<2;ch++){
    float m=std::sin(6.2831853f*(clfo+ch*.25f));float x=mono+cho.read(sr*(.008f+.002f*m))*v[CHO]/100*.7f;
    float wet=0;for(int j=0;j<4;j++){Line&c=comb[ch][j];float y=c.read(c.b.size()-1);damp[ch][j]=y*.7f+damp[ch][j]*.3f;c.write(x*.25f+damp[ch][j]*.83f);wet+=y;}
    for(int j=0;j<2;j++){Line&q=ap[ch][j];float d=q.read(q.b.size()-1),y=d-.5f*wet;q.write(wet+.5f*d);wet=y;}
    float a=v[REV]/100;x=x*(1-a*.4f)+wet*a*.6f;
    for(int b=0;b<3;b++)x=eq[ch][b].run(x);
    out[ch]=std::tanh(x*v[VOL]/80);}
   L[i]=out[0];R[i]=out[1];}}
 void run(const float**,float**o,uint32_t n,const MidiEvent*ev,uint32_t ne)override{uint32_t pos=0;
  for(uint32_t i=0;i<ne;i++){const MidiEvent&e=ev[i];if(e.size>3)continue;uint32_t f=e.frame<n?e.frame:n;if(f>pos){render(o[0],o[1],pos,f);pos=f;}
   int st=e.data[0]&0xF0;if(st==0x90&&e.data[2])noteOn(e.data[1],e.data[2]);
   else if(st==0x80||st==0x90){for(auto&x:vs)if(x.on&&x.note==e.data[1])x.held=false;}
   else if(st==0xB0&&(e.data[1]==123||e.data[1]==120))for(auto&x:vs)x.held=false;}
  render(o[0],o[1],pos,n);}
};
Plugin*createPlugin(){return new Sutk();}
END_NAMESPACE_DISTRHO
