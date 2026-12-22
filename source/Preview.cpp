// SPDX-License-Identifier: AGPL-3.0-only
#include <iostream>
#include "Aureon.inc"
int main(int argc,char** argv){
 if(argc<2)return 2;
 ScopedJuceInitialiser_GUI setup;
 if(argc>2 && String(argv[2])=="fonts"){
  Font f(FontOptions("Segoe UI","Semibold",19.f));
  std::cout<<f.getAvailableStyles().joinIntoString(", ")<<" / "<<f.getTypefacePtr()->getStyle()<<std::endl;
  return 0;
 }
 Proc p;
if(argc>2 && String(argv[2])=="test"){
  auto dest=File::getCurrentWorkingDirectory().getChildFile(String(argv[1]));dest.createDirectory();
  for(int n=1;n<=4;n++)for(int h=0;h<=1;h++){
   auto bank=std::make_shared<Bank>();
   if(!bank->load(File::getCurrentWorkingDirectory().getChildFile(String(argv[3]))))return 20;
   p.settings.doubles=n;p.settings.interval=h?0:5;p.settings.seed=1;
   if(!bank->render(p.settings,dest)||bank->paths.size()!=n+h)return 21;
   p.replace(bank);MemoryBlock mb;p.getStateInformation(mb);Proc q;q.setStateInformation(mb.getData(),int(mb.getSize()));
   if(q.settings.doubles!=n||q.bank->cfg.doubles!=n||q.bank->paths.size()!=n+h)return 22;
   AudioBuffer<float> data(2,8192);MidiBuffer midi;q.prepareToPlay(bank->rate,8192);
   for(int m=1;m<=n+h+1;m++){
    data.clear();q.play(m==n+h+1?6:m);q.processBlock(data,midi);
    auto peak=data.getMagnitude(0,8192);if(!(peak>0&&peak<=1))return 23;
   }
   UI ui(q);ui.tick=1.6f;
   for(int page:{0,3}){
    ui.pane=page;Image snap=ui.createComponentSnapshot(ui.getLocalBounds(),true,1.f);
    FileOutputStream out(dest.getChildFile(String(n)+"-"+String(h)+"-"+String(page)+".png"));out.setPosition(0);out.truncate();
    if(!PNGImageFormat().writeImageToStream(snap,out))return 24;
    if(page==0)for(int j=0;j<n+h;j++)if(ui.hit(ui.areas[74+j].getCentre())!=74+j)return 25;
    if(page==3)for(int j=0;j<4;j++)if(ui.hit(ui.areas[79+j].getCentre())!=79+j)return 26;
   }
   std::cout<<n<<" + "<<h<<" : "<<bank->dir.getFileName()<<std::endl;
  }
  return 0;
 }

 auto a=p.bank;
 a->paths.add("L");a->paths.add("R");a->paths.add("H");a->result.key=18;
 a->src.resize(48000);
 UI view(p);view.tick=1.6f;
 if(argc>3 && String(argv[2])=="pane"){view.pane=String(argv[3]).getIntValue();view.s.doubles=4;a->cfg.doubles=4;a->paths.add("L2");a->paths.add("R2");}
 else if(argc>2){view.pane=65; for(int j=0;j<100&&view.updates.pending.valid();j++){Thread::sleep(50);view.updates.poll();}
 if(argc>3&&view.updates.latest!=String(argv[3]))return 5;
 if(argc>4&&(view.updates.notify!=(String(argv[4])=="yes")))return 6;}
 Image img=view.createComponentSnapshot(view.getLocalBounds(),true,2.f);
 File f=File::getCurrentWorkingDirectory().getChildFile(String::fromUTF8(argv[1]));
 FileOutputStream out(f);out.setPosition(0);out.truncate();
 return PNGImageFormat().writeImageToStream(img,out)?0:3;
}


