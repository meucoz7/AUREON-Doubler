// SPDX-License-Identifier: AGPL-3.0-only
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <future>
#include "Engine.h"
using namespace juce;
using namespace au;
#include "Updates.h"
using R=Rectangle<float>;
const StringArray keys=[](){StringArray a{String::fromUTF8("Авто")}; for(auto tail:{" maj"," min"})for(auto k:{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"})a.add(String(k)+tail);return a;}();
const StringArray intervals{String::fromUTF8("Терция ↑"),String::fromUTF8("Терция ↓"),String::fromUTF8("Квинта ↑"),String::fromUTF8("Октава ↑"),String::fromUTF8("Октава ↓"),String::fromUTF8("Без гармонии")};
File root(){return File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("AUREON/Doubler");}
bool save(File f,const V& x,double sr){
 WavAudioFormat fmt;auto stream=f.createOutputStream();if(!stream)return false;
 std::unique_ptr<AudioFormatWriter> w(fmt.createWriterFor(stream.get(),sr,1,24,{},0));
 if(!w)return false;stream.release();auto data=x.data();return w->writeFromFloatArrays(&data,1,(int)x.size());
}
struct Bank{
 float dryGain=1,mixGain=1;
 String layerName(int j)const{
  if(j==cfg.doubles)return "Harmony";
  if(cfg.doubles==1||(cfg.doubles==3&&j==2))return "C";
  return StringArray{"L","R","L2","R2"}[j];
 }
 template<class At> std::pair<double,double> mix(double lead,At at) const{
  const int count=cfg.doubles;
  double mid=lead+(cfg.interval!=5?.26*at(count):0);
  if(count==1){mid+=.37*at(0);return {mid,mid};}
  double gain=count==2?.37:count==3?.30:.26;
  if(count==3)mid+=.21*at(2);
  double left=mid+gain*at(0),right=mid+gain*at(1);
  if(count==4){left+=.23*at(2)+.09*at(3);right+=.09*at(2)+.23*at(3);}
  return {left,right};
 }
 void matchLevels(){
  if(paths.isEmpty())return;
  double dry=0,wet=0,peak=0;
  for(size_t i=0;i<src.size();i++){
   auto [l,r]=mix(src[i],[&](int j){return result.wav[j][i];});
   dry+=double(src[i])*src[i];wet+=(l*l+r*r)*.5;peak=std::max({peak,std::abs(l),std::abs(r)});
  }
  double k=std::clamp(std::sqrt((dry+1e-10)/(wet+1e-10)),.5,1.4);
  dryGain=float(std::min(1.,.98/(peak*k+1e-10)));mixGain=float(k*dryGain);
 }
 V src;au::Result result;double rate=48000;File file,dir;StringArray paths;Settings cfg;
 bool load(File f){
  AudioFormatManager fm;fm.registerBasicFormats();
  std::unique_ptr<AudioFormatReader> r(fm.createReaderFor(f));
  if(!r||r->sampleRate<16000||r->sampleRate>192000||r->lengthInSamples<r->sampleRate*.1||r->lengthInSamples>r->sampleRate*90)return false;
  rate=r->sampleRate;int n=(int)r->lengthInSamples;AudioBuffer<float> b(2,n);
  if(!r->read(&b,0,n,0,true,true))return false;
  src.resize(n);for(int i=0;i<n;i++){float v=r->numChannels==1?b.getSample(0,i):.5f*(b.getSample(0,i)+b.getSample(1,i));src[i]=std::isfinite(v)?jlimit(-1.f,1.f,v):0;}
  file=f;return true;
 }
 bool render(Settings s,File destination=root()){
  cfg=s;bool harmony=s.interval!=5;
  result=generate(src,rate,s);
  dir=destination.getChildFile(file.getFileNameWithoutExtension().substring(0,40)+"-"+Uuid().toString().substring(0,10));
  if(dir.createDirectory().failed())return false;
  for(int i=0;i<s.doubles+int(harmony);i++){
   auto f=dir.getChildFile("AUREON "+layerName(i)+".wav");
   if(!save(f,result.wav[i],rate))return false;paths.add(f.getFullPathName());
  }matchLevels();return true;
 }
};
struct Proc:AudioProcessor{
 Proc():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)){}
 bool isBusesLayoutSupported(const BusesLayout& l)const override{return l.getMainInputChannelSet()==l.getMainOutputChannelSet()&&(l.getMainInputChannelSet()==AudioChannelSet::mono()||l.getMainInputChannelSet()==AudioChannelSet::stereo());}
 SpinLock lock;std::shared_ptr<Bank> bank=std::make_shared<Bank>();Settings settings;
 std::atomic<int> mode{-1};std::atomic<float> progress{0};double pos=0,rate=44100;
 std::atomic<bool> started{false};std::atomic<float> seconds{0};V rec;int count=0;std::atomic<bool> recording{false},full{false};
 void prepareToPlay(double sr,int)override{if(rate!=sr)recording=false;rate=sr;mode=-1;}
 void releaseResources()override{}
 void processBlock(AudioBuffer<float>& b,MidiBuffer&)override{
  SpinLock::ScopedTryLockType guard(lock);if(!guard.isLocked())return;
  auto& a=*bank;int ch=b.getNumChannels();if(!ch)return;
  bool take=recording&&!full;
  if(take){
   if(auto* host=getPlayHead())if(auto info=host->getPosition())take=info->getIsPlaying();
   if(take)started=true;else if(started)full=true;
  }
  for(int i=0;i<b.getNumSamples();i++){
   if(take){
    if(count<(int)rec.size())rec[count++]=.5f*(b.getSample(0,i)+b.getSample(ch-1,i));
    else full=true;
   }
   int m=mode;if(m<0)continue;
   float l=0,r=0;
   if(m==0||m==6)l=r=float(read(a.src,pos));
   if(m==6&&a.paths.size()){
    auto [ml,mr]=a.mix(l,[&](int j){return read(a.result.wav[j],pos);});
    l=float(a.mixGain*ml);r=float(a.mixGain*mr);
   }else if(m>=1&&m<=a.paths.size())l=r=float(read(a.result.wav[m-1],pos));
   float gain=(m==0?a.dryGain:1.f)*float(std::clamp(std::min(pos,a.src.size()-pos)/(.004*a.rate),0.,1.));
   b.setSample(0,i,(ch==1?.5f*(l+r):l)*gain);if(ch>1)b.setSample(1,i,r*gain);
   pos+=a.rate/rate;if(pos>=a.src.size()){mode=-1;pos=0;}
  }
  if(take)seconds=float(count/rate);
  progress=bank->src.empty()?0.f:float(pos/bank->src.size());
 }
 void play(int m){SpinLock::ScopedLockType guard(lock);pos=0;mode=mode==m?-1:m;}
 void replace(std::shared_ptr<Bank> a){SpinLock::ScopedLockType guard(lock);mode=-1;pos=0;bank.swap(a);}
 const String getName()const override{return "AUREON Doubler";}
 bool acceptsMidi()const override{return false;}bool producesMidi()const override{return false;}
 double getTailLengthSeconds()const override{return 0;}
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}void setCurrentProgram(int)override{}
 const String getProgramName(int)override{return {};}void changeProgramName(int,const String&)override{}
 bool hasEditor()const override{return true;}AudioProcessorEditor* createEditor()override;
 void getStateInformation(MemoryBlock& b)override{
  MemoryOutputStream o(b,false);o.writeString("AD1");o.writeString(bank->file.getFullPathName());
  o.writeInt(settings.key);o.writeInt(settings.interval);o.writeFloat(settings.time);o.writeFloat(settings.cents);o.writeFloat(settings.human);o.writeInt(settings.seed);o.writeInt(bank->result.key);o.writeInt(bank->cfg.interval);o.writeInt(bank->paths.size());for(auto& path:bank->paths)o.writeString(path);o.writeInt(settings.doubles);
 }
 void setStateInformation(const void* d,int n)override{
  MemoryInputStream i(d,n,false);if(i.readString()!="AD1")return;auto path=i.readString();
  settings.key=jlimit(0,24,i.readInt());settings.interval=jlimit(0,5,i.readInt());settings.time=jlimit(0.f,50.f,i.readFloat());settings.cents=jlimit(0.f,30.f,i.readFloat());settings.human=jlimit(0.f,100.f,i.readFloat());settings.seed=i.readInt();
  auto a=std::make_shared<Bank>();if(File::isAbsolutePath(path))a->load(File(path));
  a->result.key=jlimit(0,23,i.readInt());a->cfg.interval=jlimit(0,5,i.readInt());int countW=i.readInt();
  a->cfg.doubles=countW-int(a->cfg.interval!=5);
  if(countW<0||countW>5|| (countW>0&&(a->cfg.doubles<1||a->cfg.doubles>4)))return;
  settings.doubles=countW?a->cfg.doubles:2;
  if(!a->src.empty())for(int j=0;j<countW;j++){
   auto name=i.readString();Bank layer;if(!File::isAbsolutePath(name)||!layer.load(File(name))||layer.src.size()!=a->src.size()){a->paths.clear();break;}
   a->result.wav[j]=std::move(layer.src);a->paths.add(name);a->dir=File(name).getParentDirectory();
  }
  if((a->paths.size()==countW)&&i.getNumBytesRemaining()>=4)settings.doubles=jlimit(1,4,i.readInt());
  a->matchLevels();replace(a);
 }
};

const Colour ice(0xff91e7ff),mint(0xff7cf5c9),lilac(0xffc1a7ff),paper(0xfff0f5ff),dim(0xffa3afbf),dark(0xff0a0d16);
struct UI:AudioProcessorEditor,Timer,FileDragAndDropTarget{
 ReleaseCheck updates;
 Proc& p; Settings& s;std::unique_ptr<FileChooser> picker; std::future<std::shared_ptr<Bank>> job;
 String msg;float tick=0;int hover=-1,down=-1;bool dragged=false,over=false;
 LookAndFeel_V4 theme;
 UI(Proc& pr):AudioProcessorEditor(pr),p(pr),s(p.settings){
  setSize(512,610);setOpaque(true);theme.setColour(PopupMenu::backgroundColourId,Colour(0xff161d2e));theme.setColour(PopupMenu::highlightedBackgroundColourId,Colour(0xff364768));setLookAndFeel(&theme);startTimerHz(30);
 }
 ~UI()override{p.play(-1);p.recording=false;setLookAndFeel(nullptr);}
 bool busy(){return job.valid();}
 void timerCallback()override{
  tick+=.033f;updates.poll();
  if(p.recording&&p.started&&p.seconds>0&&p.seconds==lastSec)++stalled;else stalled=0;
  lastSec=p.seconds;
  if((p.full||stalled>40)&&p.recording)capture();
  if(busy()&&job.wait_for(std::chrono::milliseconds(0))==std::future_status::ready){
   try{auto a=job.get();if(a){p.replace(a);dirty=false;pane=0;msg="";}else msg=String::fromUTF8("Не удалось сохранить WAV");}catch(...){msg=String::fromUTF8("Ошибка обработки");}
  }
  repaint();
 }
 int pane=0,stalled=0;float lastSec=0;bool dirty=false,copied=false;
 std::array<R,83> areas{};
 int hit(Point<float> q){
  for(int i=82;i>=0;i--)if(areas[i].contains(q))return i;
  return -1;
 }
 void paint(Graphics& g)override{
  auto a=p.bank;bool loaded=!a->src.empty(),done=!a->paths.isEmpty(),rec=p.recording;
  const float cx=256,cy=243,pi=MathConstants<float>::pi,t=tick;
  int m=p.mode;auto accent=rec?Colour(0xffff91ad):done?mint:ice;
  areas.fill(R());
  auto txt=[&](R b,String str,float size,Colour c,int align=36,bool bold=false){
   const bool wordmark=str=="A U R E O N";
   const float height=bold?size+1.5f:size+2.f;
   Font f(FontOptions("Segoe UI",wordmark?"Bold":bold?"Semibold":"Regular",height));
   if(!str.isEmpty()&&b.getWidth()>0){
    const auto width=GlyphArrangement::getStringWidth(f,str);
    if(width>b.getWidth())f.setHorizontalScale(jmax(.93f,b.getWidth()/width));
   }
   g.setColour(c);g.setFont(f);g.drawText(str,b,Justification(align),true);
  };
  auto glow=[&](float x,float y,float r,Colour c){
   g.setGradientFill(ColourGradient(c,x,y,c.withAlpha(0.f),x+r,y,true));g.fillEllipse(x-r,y-r,2*r,2*r);
  };
  auto buttonText=[&](R b,const String& title,float size,Colour colour){
   if(title.isEmpty())return;
   Font f(FontOptions("Segoe UI","Semibold",size+3.f));
   float width=GlyphArrangement::getStringWidth(f,title);
   if(width>b.getWidth())f.setHorizontalScale(b.getWidth()/width);
   g.setColour(colour);g.setFont(f);g.drawText(title,b,Justification::centred,false);
  };
  auto pill=[&](int i,R b,String title,bool on=false,Colour c=ice,float size=16.f){
   areas[i]=b;float rad=b.getHeight()*.49f;
   g.setColour(on?c.withAlpha(.125f):hover==i?Colour(0xff1a2333):Colour(0xff0e111c));g.fillRoundedRectangle(b,rad);
   g.setColour(c.withAlpha(on?.68f:hover==i?.5f:.2f));g.drawRoundedRectangle(b.reduced(.6f),rad,1.05f);
   buttonText(b.reduced(7,0),title,size,on||hover==i?c:paper);
  };
  auto arrow=[&](float x,float y,bool up){g.setColour(dim);float h=up?-3.f:3.f;g.drawLine(x-4,y,x,y+h,1.3f);g.drawLine(x,y+h,x+4,y,1.3f);};
  g.fillAll(Colour(0xff080a11));
  glow(56,295,280,Colour(0x102571bc));glow(470,195,270,Colour(0x0f7956d7));
  glow(cx,cy,236,accent.withAlpha(.071f));
  for(int j=0;j<20;j++){
   Path line;
   for(int x=0;x<=512;x+=4){
    float y=cy+20+sin(.014f*x+.46f*t+j*.091f)*29+cos(.023f*x-.27f*t+j*.038f)*14+(j-10)*1.7f;
    if(x)line.lineTo(float(x),y);else line.startNewSubPath(0,y);
   }
   ColourGradient grad(accent.withAlpha(.11f),0,0,lilac.withAlpha(.115f),512,0,false);grad.addColour(.5,accent.withAlpha(0.f));g.setGradientFill(grad);g.strokePath(line,PathStrokeType(.62f));
  }
  for(int j=0;j<51;j++){
   float x=17+fmod(j*113.54f,481.f),y=90+fmod(j*93.345f,302.f)+7*sin(t*.4f+j);
   g.setColour(accent.withAlpha(.11f+.08f*sin(t+j)));g.fillEllipse(x,y,1.5f,1.5f);
  }
  for(int j=0;j<3;j++){g.setColour(j==1?mint:ice);g.drawLine(24+j*5,42,32+j*5,25,2.4f);}
  txt({53,16,130,35},"A U R E O N",17,paper,33,true);
  txt({181,16,150,35},"Doubler",19,paper,36,true);glow(cx,55,7,accent.withAlpha(.29f));g.setColour(accent);g.fillEllipse(cx-2,53,4,4);
  areas[13]={442,14,52,40};buttonText(areas[13],String::fromUTF8("Папка"),15,hover==13?ice:paper);
  g.setColour(dim.withAlpha(.8f));g.drawRoundedRectangle(420,29,16,11,2,1.2f);g.drawLine(421,27,428,27,1.3f);
  areas[13]={410,14,89,40};if(!pane){
   float radius=102.f+(over?9.f:0.f);
   areas[14]={cx-radius+11,cy-radius+11,2*radius-22,2*radius-22};
   bool hot=hover==14||over;
   glow(cx,cy,176,accent.withAlpha(hot?.17f:.09f));
   g.setGradientFill(ColourGradient(Colour(0xff152334),cx-66,cy-98,Colour(0xff090c15),cx+66,cy+100,false));
   g.fillEllipse(cx-radius+8,cy-radius+8,2*radius-16,2*radius-16);
   glow(cx-18,cy-40,115,accent.withAlpha(.073f));
   float v=busy()?t*4.f:t*.87f;
   auto orbit=[&](float u,float strand){
    float r=radius-8.5f+strand*.68f+(5+3*sin(v))*sin(3*u+v+strand*.093f)
      +4*cos(5*u-v*.8f-strand*.13f)+3*sin(2*u+v*.54f);
    return Point<float>(cx+r*sin(u),cy-r*cos(u));
   };
   for(int j=0;j<26;j++){
    Path ring;
    for(int k=0;k<=180;k++){
     auto pt=orbit(k*pi/90.f,float(j));
     if(k)ring.lineTo(pt);else ring.startNewSubPath(pt);
    }
    bool edge=j==0||j==25;
    Colour strand=accent.interpolatedWith(lilac,j/26.f);
    auto start=orbit(v*.67f,12),end=orbit(v*.67f+pi,12);
    if(edge){g.setColour(strand.withAlpha(.055f));g.strokePath(ring,PathStrokeType(6.f));}
    g.setGradientFill(ColourGradient(strand.withAlpha(edge?.96f:.2f),start.x,start.y,
      strand.interpolatedWith(ice,.35f).withAlpha(edge?.48f:.074f),end.x,end.y,false));
    g.strokePath(ring,PathStrokeType(edge?1.38f:.86f));
   }
   {
    for(int j=0;j<132;j++){
     float u=j*pi/66,peak=0;
     if(loaded&&!rec){int k=int(a->src.size()*j/132);for(int q=0;q<32;q++)peak=jmax(peak,std::abs(a->src[k+q]));}
     bool lit=m>=0&&j<132*p.progress;
     float len=(m<0&&!busy()&&!rec?2.5f:5.f)+(j%6==0?4.f:0.f)+10*peak+(rec||busy()?4+4*sin(6*u-5*t):0);
     g.setColour(accent.withAlpha(lit?.92f:done?.14f:.26f));g.drawLine(cx+127*sin(u),cy-127*cos(u),cx+(127+len)*sin(u),cy-(127+len)*cos(u),1.5f);
    }
   }
   String title,sub;
   if(over){title=String::fromUTF8("Отпусти файл");sub=String::fromUTF8("Загрузить вокал");}
   else if(busy()){title=String::fromUTF8("Создаю слои");sub=String::fromUTF8("Анализ вокала…");}
   else if(rec){title=p.started?String(p.seconds.load(),1)+String::fromUTF8(" с"):String::fromUTF8("Ожидание");sub=p.started?String::fromUTF8("Запись с дорожки"):String::fromUTF8("Нажми Play в DAW");}
   else if(done){
    title=String::fromUTF8("Перенести всё");sub=keys[a->result.key+1]+"   /   "+String(a->paths.size())+String::fromUTF8(a->paths.size()==1?" слой":a->paths.size()==5?" слоёв":" слоя");
    float x=cx,y=cy-39;g.setColour(accent);
    for(int j=0;j<4;j++){float dx=sin(j*pi/2),dy=cos(j*pi/2);g.drawLine(x,y,x+10*dx,y+10*dy,1.35f);for(int b:{-1,1})g.drawLine(x+10*dx,y+10*dy,x+6*dx+b*3*dy,y+6*dy+b*3*dx,1.35f);}
   }
   else if(loaded){title=a->file.getFileNameWithoutExtension();sub=String(a->src.size()/a->rate,2)+String::fromUTF8(" с    /    ")+String(a->rate/1000.,1)+String::fromUTF8(" кГц");}
   else{title=String::fromUTF8("Брось вокал");sub=String::fromUTF8("или нажми для записи");}
   txt({cx-91,cy-22,182,32},title,22,paper,36,true);
   txt({cx-99,cy+10,198,24},sub,15,done||rec?accent:dim);
   if(done&&!rec&&!over&&!busy()){
    for(int j=0;j<a->paths.size();j++){
     bool lower=a->cfg.interval==1||a->cfg.interval==4;
     bool harm=j==a->cfg.doubles;
     int count=a->cfg.doubles;
     float polarity=lower?-1.f:1.f;
     float angle=harm?(lower?pi:0.f):count==1?pi*.5f*polarity:
       count==4?std::array<float,4>{-1.13f,1.13f,-2.14f,2.14f}[j]*polarity:
       j==2?(lower?0.f:pi):(j==0?-.5f:.5f)*pi;
     angle+=.082f*sin(v*.87f+j*1.98f);
     auto pin=orbit(angle,13);float x=pin.x,y=pin.y;
     bool vertical=harm||(count==3&&j==2),right=x>cx;
     Colour c=harm?lilac:vertical?paper:right?ice:mint;
     R label=vertical?R(x-69,y+(y>cy?13:-40),138,25):R(right?x+16:x-108,y-14,92,28);
     areas[74+j]=label.getUnion(R(x-18,y-18,36,36));
     txt(label,harm?intervals[a->cfg.interval]:String::fromUTF8("Дабл ")+a->layerName(j),16,c,vertical?36:right?33:34,true);
     bool hi=hover==74+j||m==j+1;glow(x,y,hi?34:24,c.withAlpha(.6f));g.setColour(c.withAlpha(.43f));g.drawEllipse(x-9,y-9,18,18,1);g.setColour(c);g.fillEllipse(x-6,y-6,12,12);g.setColour(paper);g.fillEllipse(x-2.6f,y-2.6f,5.2f,5.2f);
     if(hi){g.setColour(c);g.drawEllipse(x-10,y-10,20,20,1.2f);}
    }
   }
   if(rec)pill(1,{159,425,194,44},p.started?String::fromUTF8("Завершить"):String::fromUTF8("Отменить"),true,accent);
   else if(!loaded){
    pill(0,{163,424,186,45},String::fromUTF8("Открыть файл"),true);
    txt({28,481,456,24},String::fromUTF8("WAV    ·    MP3    ·    FLAC    ·    AIFF"),14,dim);
   }else{
    pill(10,{done?30.f:92.f,426,108,42},m==0?String::fromUTF8("Стоп"):String::fromUTF8("Оригинал"),m==0);
    pill(12,{done?149.f:211.f,425,done?198.f:209.f,44},busy()?String::fromUTF8("Обработка…"):done?String::fromUTF8("Создать заново"):String::fromUTF8("Сгенерировать"),true,accent,17);
    if(done)pill(11,{358,426,124,42},m==6?String::fromUTF8("Стоп"):String::fromUTF8("Микс"),m==6,mint);
    txt({15,479,482,24},done?String::fromUTF8("Нажми на точку, чтобы послушать. Потяни её или центр в DAW."):String::fromUTF8("Для замены перетащи другой файл или открой «Вокал»"),14,dim);
   }
   if(rec)txt({12,481,488,24},String::fromUTF8("Воспроизведи нужный фрагмент и останови транспорт DAW"),14,dim);
   if(msg.isNotEmpty()||dirty)txt({10,505,492,26},msg.isNotEmpty()?msg:String(String::fromUTF8("Обнови слои кнопкой «Создать заново»")),14,Colour(0xffffcb93));
  }

  if(pane){
   areas.fill(R());R panel(19,80,474,448);
   g.setColour(Colour(0xff101420));g.fillRoundedRectangle(panel,22);g.setColour(ice.withAlpha(.18f));g.drawRoundedRectangle(panel,22,1);
   txt({43,95,355,36},pane==65?String::fromUTF8("О проекте"):pane==15?String::fromUTF8("Источник вокала"):pane==3?String::fromUTF8("Слои голоса"):String::fromUTF8("Тональность"),22,paper,33,true);
   pill(16,{393,96,79,34},String::fromUTF8("Готово"),true,ice,15);
   if(pane==65){
    auto U=[](const char* x){return String::fromUTF8(x);};
    glow(107,201,125,ice.withAlpha(.06f));
    txt({43,148,420,28},"AUREON Doubler    /    "+updates.version()+"    /    VST3",17,ice,33,true);
    txt({43,182,425,24},U("Создаёт от одного до четырёх вокальных даблов"),16,paper,33);
    txt({43,205,425,24},U("и гармонию. Обработка выполняется на компьютере."),16,paper,33);
    if(updates.available())pill(66,{43,247,126,37},U("Сайт  ↗"),true,ice,15);
    if(updates.github.isNotEmpty())pill(67,{updates.available()?178.f:43.f,247,updates.available()?126.f:256.f,37},U("GitHub  ↗"),false,ice,15);
    if(updates.donate.isNotEmpty())pill(68,{313,247,156,37},U("Поддержать  ↗"),false,mint,15);
    if(updates.wallet.isNotEmpty()){txt({43,289,423,20},U("Поддержать  /  ")+updates.network,14,mint,33);txt({43,309,424,24},updates.wallet,15,paper,33);if(updates.donate.isEmpty())pill(69,{313,247,156,37},copied?U("Скопировано"):U("Копировать адрес"),true,mint,15);else areas[69]={43,288,424,47};}
    else txt({43,291,426,30},U("Форматы   WAV   ·   MP3   ·   FLAC   ·   AIFF"),14,dim,33);
    g.setColour(dim.withAlpha(.2f));g.drawHorizontalLine(340,43,469);
    txt({43,352,426,29},U("Обновления"),18,paper,33,true);
    txt({43,382,426,27},updates.status,16,updates.notify?mint:dim,33);
    if(updates.available()){
     pill(70,{43,420,198,38},updates.notify?U("Скачать  ↗"):U("Проверить"),true,mint,15);
     pill(71,{251,420,218,38},updates.automatic?U("Автопроверка  ·  Вкл"):U("Автопроверка  ·  Выкл"),updates.automatic,ice,15);
     if(updates.notify)pill(72,{43,470,198,33},U("Не сейчас"),false,ice,14);
     else txt({43,470,428,32},updates.site.isEmpty()?U("Локальная версия сайта"):U("Проверка при открытии окна плагина"),14,dim,33);
    }else txt({43,418,425,32},U("Подключи сайт в настройках project.json"),15,dim,33);
   }else if(pane==15){
    txt({42,151,428,32},loaded?a->file.getFileName():String::fromUTF8("Выбери источник"),19,ice);
    for(int j=0;j<90;j++){float x=78+j*4,h=2;
     if(loaded){int begin=int(j*a->src.size()/90),end=int((j+1)*a->src.size()/90);for(int k=begin;k<end;k+=5)h=jmax(h,31*std::sqrt(std::abs(a->src[k])));}
     else h+=14*std::pow(std::sin(.15f*j+t*.8f),4.f)*std::sin(pi*j/90);g.setColour(ice.withAlpha(.55f));g.fillRoundedRectangle(x,224-h,2,h*2,1);}
    pill(1,{92,277,328,44},String::fromUTF8("Записать с дорожки"),true,mint,17);
    txt({30,331,452,24},String::fromUTF8("Запусти воспроизведение в DAW и останови"),15,dim);
    txt({30,353,452,24},String::fromUTF8("его в конце фразы. Максимум 90 секунд."),15,dim);
    pill(0,{92,409,328,44},String::fromUTF8("Открыть файл"),false,ice,17);
    txt({40,463,432,25},String::fromUTF8("MP3    ·    WAV    ·    AIFF    ·    FLAC"),14,dim);
   }else if(pane==3){
    txt({43,139,147,30},String::fromUTF8("Число даблов"),16,paper,33);
    for(int j=0;j<4;j++)pill(79+j,{195.f+70*j,138,63,31},String(j+1),s.doubles==j+1,mint,16);
    for(int j=0;j<4;j++)pill(30+j,{41.f+109*j,177,103,34},StringArray{String::fromUTF8("Плотно"),String::fromUTF8("Натурально"),String::fromUTF8("Широко"),String::fromUTF8("Воздушно")}[j],s.time==std::array<int,4>{10,22,32,40}[j]&&s.human==std::array<int,4>{25,60,80,95}[j]&&s.cents==std::array<int,4>{6,12,17,9}[j],ice,14);
    for(int j=0;j<3;j++){
     float val=j==0?s.time:j==1?s.cents:s.human,y=247.f+j*43;
     areas[4+j]={140,y-17,260,34};float x=150+240*val/(j==0?50:j==1?30:100);
     txt({43,y-15,94,30},StringArray{String::fromUTF8("Тайминг"),String::fromUTF8("Высота"),String::fromUTF8("Живость")}[j],16,paper,33);
     txt({402,y-15,64,30},String(int(val))+StringArray{String::fromUTF8(" мс")," ct"," %"}[j],15,ice,34);
     g.setColour(Colour(0xff30384a));g.fillRoundedRectangle(150,y-2,240,4,2);g.setColour(ice);g.fillRoundedRectangle(150,y-2,x-150,4,2);glow(x,y,16,ice.withAlpha(.25f));g.setColour(paper);g.fillEllipse(x-6,y-6,12,12);
    }
    txt({43,362,410,28},String::fromUTF8("Гармония"),16,dim,33);
    for(int j=0;j<6;j++)pill(20+j,{41.f+145*(j%3),399.f+46*(j/3),136,36},j==5?String::fromUTF8("Выкл."):intervals[j],s.interval==j,lilac,15);
   }else{
    pill(40,{43,156,426,40},String::fromUTF8("Определить автоматически"),!s.key,ice);
    for(int j=0;j<24;j++){
     if(j%12==0)txt({43,213.f+145*(j/12),420,24},j?String::fromUTF8("Минор"):String::fromUTF8("Мажор"),16,dim,33);
     pill(41+j,{43.f+72*(j%6),248.f+45*(j%12/6)+145*(j/12),64,37},keys[j+1].upToFirstOccurrenceOf(" ",false,false),s.key==j+1,j<12?ice:lilac,16);
    }
   }
  }
  areas[65]={13,12,164,45};
  g.setColour(hover==65||pane==65?mint:dim);g.drawEllipse(152,26,15,15,1);
  txt({152,25,15,16},"i",13,hover==65?mint:dim);
  if(!pane&&updates.notify&&!updates.hidden&&!rec&&!busy()){
   pill(73,{145,63,222,31},String::fromUTF8("Новая версия  ·  ")+updates.latest,true,mint,14);
  }
  for(int j=0;j<3;j++){
   int id=j==0?15:j==1?3:2;
   R b=j==0?R(20,549,135,41):j==1?R(164,549,184,41):R(357,549,135,41);
   String layers=String(s.doubles)+String::fromUTF8(s.doubles==1?" дабл":" дабла");
   if(s.interval!=5)layers+=" + "+intervals[s.interval];
   String name=j==0?String::fromUTF8("Вокал"):j==1?layers:String::fromUTF8("Тон   ")+keys[s.key];
   pill(id,b,"",id==pane,ice,15);buttonText(b.reduced(8,0).withTrimmedRight(17),name,15.5f,id==pane?ice:paper);
   arrow(b.getRight()-18,b.getCentreY()+1,id!=pane);
  }
 }
 void load(File f){
  if(busy()||p.recording)return;
  auto a=std::make_shared<Bank>();if(!a->load(f)){msg=String::fromUTF8("Нужен аудиофайл от 0,1 до 90 с, 16–192 кГц");return;}
  p.replace(a);dirty=false;pane=0;msg="";p.updateHostDisplay();
 }
 void capture(){
  if(!p.recording){
   V buf(int(p.rate*90));SpinLock::ScopedLockType guard(p.lock);p.mode=-1;p.rec.swap(buf);p.started=false;p.seconds=0;p.full=false;p.count=0;p.recording=true;msg="";return;
  }
  {SpinLock::ScopedLockType guard(p.lock);p.recording=false;}
  if(!p.started)return;
  if(p.count<p.rate*.1||std::none_of(p.rec.begin(),p.rec.begin()+p.count,[](float x){return std::abs(x)>.00001f;})){msg=String::fromUTF8("Нет сигнала. Включи воспроизведение в DAW");return;}
  p.rec.resize(p.count);root().createDirectory();auto f=root().getNonexistentChildFile("Capture",".wav");
  if(save(f,p.rec,p.rate))load(f);else msg=String::fromUTF8("Не удалось записать файл");
 }
 void choose(){
  picker=std::make_unique<FileChooser>(String::fromUTF8("Открыть вокал"),File(),"*.mp3;*.wav;*.flac;*.aif;*.aiff");
  picker->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,[this](const FileChooser& fc){if(fc.getResult().existsAsFile())load(fc.getResult());});
 }
 void changed(){dirty=p.bank->paths.size()>0;msg="";p.updateHostDisplay();}
 void mouseMove(const MouseEvent& e)override{hover=hit(e.position);setMouseCursor(hover<0?MouseCursor::NormalCursor:hover>=4&&hover<=6?MouseCursor::LeftRightResizeCursor:MouseCursor::PointingHandCursor);}
 void mouseExit(const MouseEvent&)override{hover=-1;}
 void mouseDown(const MouseEvent& e)override{down=hit(e.position);dragged=false;mouseDrag(e);}
 void mouseDrag(const MouseEvent& e)override{
  if(busy()||p.recording||dragged)return;
  if(down>=4&&down<=6){
   float t=jlimit(0.f,1.f,(e.position.x-150)/240);
   if(down==4)s.time=round(50*t);if(down==5)s.cents=round(30*t);if(down==6)s.human=round(100*t);changed();return;
  }
  if(e.getDistanceFromDragStart()<5)return;
  auto paths=p.bank->paths;
  if(paths.isEmpty()||pane)return;
  if(down>=74&&down<74+paths.size())paths=StringArray{paths[down-74]};else if(down!=14)return;
  dragged=true;DragAndDropContainer::performExternalDragDropOfFiles(paths,false,this);
 }
 void mouseUp(const MouseEvent& e)override{
  int i=down;down=-1;if(dragged||busy()||(hit(e.position)!=i&&!(i>=74&&i<=78&&e.getDistanceFromDragStart()<5)))return;
  if(i==1||(i==14&&(p.recording||p.bank->src.empty()))){pane=0;capture();return;}if(p.recording)return;
  auto a=p.bank;
  if(i>=79&&i<=82){s.doubles=i-78;changed();return;}
  if(i>=74&&i<=78){if(i<74+a->paths.size())p.play(i-73);return;}
  if(i==65||i==73){pane=pane==65?0:65;return;}
  if(i==66){updates.page("");return;}
  if(i==67){URL(updates.github).launchInDefaultBrowser();return;}
  if(i==68){URL(updates.donate).launchInDefaultBrowser();return;}
  if(i==69){SystemClipboard::copyTextToClipboard(updates.wallet);copied=true;return;}
  if(i==70){if(updates.notify)updates.page("#download");else updates.check(true);return;}
  if(i==71){updates.toggle();return;}
  if(i==72){updates.hidden=true;pane=0;return;}
  if(i==13){root().createDirectory();(a->dir.isDirectory()?a->dir:root()).startAsProcess();return;}
  if(i==0){pane=0;choose();return;}
  if(i==2||i==3||i==15){pane=pane==i?0:i;return;}
  if(i==16||i==-1){if(i==16||e.y<80||e.y>528)pane=0;return;}
  if(i>=40){s.key=i-40;changed();pane=0;return;}
  if(i>=30){int j=i-30;s.time=std::array<int,4>{10,22,32,40}[j];s.cents=std::array<int,4>{6,12,17,9}[j];s.human=std::array<int,4>{25,60,80,95}[j];changed();return;}
  if(i>=20){s.interval=i-20;changed();return;}
  if(i<7)return;
  if(a->src.empty()){choose();return;}
  if(i==12){
   p.play(-1);msg="";s.seed=(s.seed+1)%99999;auto cfg=s;
   job=std::async(std::launch::async,[a,cfg](){auto b=std::make_shared<Bank>();b->file=a->file;b->src=a->src;b->rate=a->rate;
    return b->render(cfg)?b:std::shared_ptr<Bank>();});return;
  }
  if(i==10||(i==14&&a->paths.isEmpty()))p.play(0);
  else if((i==11||i==14)&&a->paths.size())p.play(6);

  else msg=String::fromUTF8("Сначала сгенерируй слои");
 }
 bool isInterestedInFileDrag(const StringArray& f)override{return f.size()>0;}
 void fileDragEnter(const StringArray&,int,int)override{pane=0;over=true;}
 void fileDragExit(const StringArray&)override{over=false;}
 void filesDropped(const StringArray& f,int,int)override{over=false;pane=0;if(f.size())load(File(f[0]));}
};
AudioProcessorEditor* Proc::createEditor(){return new UI(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Proc();}

