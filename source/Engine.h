// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <vector>
#include <array>
#include <algorithm>
#include <cmath>
namespace au {
using V=std::vector<float>;
struct Settings { int key=0,interval=0; float time=22,cents=12,human=60; int seed=0,doubles=2; };
struct Result { std::array<V,5> wav; int key=0; };
inline double read(const V& x,double p){
 if(p<0||p>=x.size()-1)return 0;
 int i=int(p);return x[i]+(x[i+1]-x[i])*(p-i);
}
// A continuous time map keeps consonants, breath and vibrato in one signal.
// The derivative of the delay, not a series of splices, sets the pitch offset.
inline void doubleTake(const V& x,V& y,double sr,const Settings& s,int side){
 constexpr int bins=1024,half=12;
 static const auto table=[](){
  std::array<std::array<float,24>,1025> a{};
  for(int j=0;j<=1024;j++){
   double sum=0;
   for(int k=-11;k<=12;k++){
    double u=3.141592653589793*(k-j/1024.);
    double w=std::abs(u)<1e-10?1.:sin(u)/u*(.42+.5*cos(u/12)+.08*cos(u/6));
    a[j][k+11]=float(w);sum+=w;
   }
   for(auto& c:a[j])c/=float(sum);
  }
  return a;
 }();
 y.resize(x.size());
 double human=s.human*.01,phase=side*2.35+s.seed*2.399963;
 double scale=(1-std::exp2(-s.cents/1200.));
 double speed=std::array<double,4>{3.17,3.83,2.77,4.27}[side];
 double base=.001*s.time*std::array<double,4>{.58,1.06,.82,1.31}[side];
 for(int i=0;i<int(x.size());++i){
  double t=i/sr;
  double drift=.60*sin(speed*t+phase)/speed+
    human*(.25*sin(8.9*t+phase*1.6)/8.9+.15*sin(19.2*t+phase*.75)/19.2);
  double pos=i-sr*(base+scale*drift);
  int at=int(floor(pos));double frac=(pos-at)*bins;
  int j=std::min(bins-1,int(frac));float f=float(frac-j);
  double v=0;
  for(int k=0;k<2*half;k++){
   int src=at+k-half+1;if(src<0||src>=int(x.size()))continue;
   v+=x[src]*(table[j][k]+f*(table[j+1][k]-table[j][k]));
  }
  double gain=1+.042*human*sin(5.2*t+phase);
  double edge=std::clamp(std::min(pos,double(x.size()-1-i))/(.002*sr),0.,1.);
  y[i]=float(std::clamp(v*gain*edge,-.99999,.99999));
 }
}
inline Result generate(const V& x,double sr,Settings s){
 int n=int(x.size()),hop=int(sr*.005),dec=std::max(1,int(sr/12000)),frames=n/hop+1;
 double rate=sr/dec;
 V low(n/dec+1),freq(frames),cert(frames),hist(12);
 for(int i=0;i<n;++i)low[i/dec]+=x[i]/dec;
 int maxlag=int(rate/68),minlag=int(rate/950),w=int(rate*.015);
 V diff(maxlag+2);
 for(int f=0;f<frames;++f){
  int i=f*hop/dec-w;
  if(i<0||i+w+maxlag+2>=int(low.size()))continue;
  double total=0;
  for(int k=1;k<=maxlag+1;k++){
   double sum=0;
   for(int j=0;j<w;j++){double a=low[i+j]-low[i+j+k];sum+=a*a;}
   total+=sum;diff[k]=total>1e-8?float(sum*k/total):1;
  }
  int best=minlag;
  for(int k=minlag;k<=maxlag;k++){
   if(diff[k]<diff[best])best=k;
   if(diff[k]<.16 && diff[k]<=diff[k+1]){best=k;break;}
  }
  if(diff[best]>.35)continue;
  double a=diff[best-1],b=diff[best],c=diff[best+1];
  double hz=rate/(best+std::clamp(.5*(a-c)/(a+c-2*b+1e-12),-.5,.5));
  freq[f]=float(hz);cert[f]=float(std::clamp((.35-b)*5.,0.,1.));
  hist[int(std::round(69+12*std::log2(hz/440)))%12]+=cert[f];
 }
 Result out;
 const int major[]={0,2,4,5,7,9,11},minor[]={0,2,3,5,7,8,10};
 double top=-1;
 for(int k=0;k<24;k++){
  double score=0;for(int d=0;d<7;d++)score+=hist[(k+(k<12?major:minor)[d])%12]*(d==0?1.27:d==4?1.13:1.);
  if(score>top){top=score;out.key=k;}
 }
 if(s.key)out.key=s.key-1;
 auto scale=out.key<12?major:minor;
 V shift(frames),voice(frames);
 double prev=-100;
 for(int f=0;f<frames;f++){
  if(freq[f]<1)continue;
  double note=69+12*std::log2(freq[f]/440.)-out.key%12;
  int deg=0; double dist=100;
  for(int j=0;j<70;j++){
   int m=j/7*12+scale[j%7];double delta=std::abs(note-m)-(prev==m?.22:0);
   if(delta<dist){dist=delta;deg=j;}
  }
  prev=deg/7*12+scale[deg%7];
  int target=deg+std::array<int,5>{2,-2,4,7,-7}[s.interval==5?0:s.interval];
  shift[f]=float(target/7*12+scale[target%7]-prev);
 }
 for(int f=0;f<frames;f++){
  double val=0,wt=0;
  for(int j=std::max(0,f-4);j<=std::min(frames-1,f+4);j++){
   double t=(5-std::abs(j-f))*cert[j];val+=t*shift[j];wt+=t;
  }
  voice[f]=float(std::min(1.,wt/20));if(wt)shift[f]=float(val/wt);
 }
 // Interpolate analysis periods through consonants. Keep their original broadband sound.
 double last=180;
 for(auto& h:freq){if(h>0)last=h;else h=float(last);}
 std::vector<double> marks;
 for(double p=0;p<n+sr*.04;p+=sr/std::max(68.,read(freq,p/hop)))marks.push_back(p);
 for(int side=0;side<s.doubles;side++)doubleTake(x,out.wav[side],sr,s,side);
 if(s.interval==5)return out;
 {
  auto& y=out.wav[s.doubles]; y.resize(n);V norm(n);
  double phase=2*2.7+s.seed*1.735,h=s.human*.01;
  auto delay=[&](double t){return .001*sr*s.time*(.35+h*(.27*sin(t*4.8+phase)+.17*sin(t*8.21+phase*2)));};
  size_t mi=0;
  for(double p=0;p<n;){
   double t=p/sr,src=std::max(0.,p-delay(t));
   while(mi+1<marks.size() && marks[mi+1]+marks[mi]<2*src)++mi;
   double center=marks[mi],period=sr/std::max(68.,read(freq,center/hop));
   double cents=s.cents*(0.+h*(.56*sin(6.7*t+phase)+.31*sin(13*t+phase)+.13*sin(29*t+phase)));
   double ratio=std::exp2((cents*.01+read(shift,src/hop))/12);
   double radius=period*std::max(1.,1./ratio);
   for(int i=std::max(0,int(p-radius)+1);i<n&&i<p+radius;i++){
    double u=(i-p)/radius;float gain=float((1-u*u)*(1-u*u));
    y[i]+=gain*float(read(x,center+i-p));norm[i]+=gain;
   }
   p+=period/ratio;
  }
  for(int i=0;i<n;i++){
   double src=i-delay(i/sr),mix=read(voice,src/hop);
   double v=mix*y[i]/std::max(.001f,norm[i])+(1-mix)*read(x,src);
   y[i]=float(std::clamp(v*(1+.07*h*sin(9*i/sr+phase))*std::clamp(std::min(src,n-1.-i)/(.003*sr),0.,1.),-.999,.999));
  }
 }
 return out;
}
}

