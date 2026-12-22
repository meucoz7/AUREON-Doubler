// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <future>
struct ReleaseCheck {
 static String version(){return "0.6.0";}
 static int64 number(String v){
  auto parts=StringArray::fromTokens(v,".",String());
  if(parts.size()!=3)return -1;
  int64 n=0;for(auto piece:parts){
   if(piece.isEmpty()||piece.length()>5||!piece.containsOnly("0123456789"))return -1;
   n=n*100000+piece.getIntValue();
  }return n;
 }
 static bool web(String s){return s.startsWith("https://")&&URL(s).getDomain().isNotEmpty()&&!s.containsAnyOf(" \r\n\t@");}
 static File settings(){return File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("AUREON/Doubler");}
 File prefs=settings().getChildFile("updates-off"),local;
 String site,github,donate,wallet,network,latest,status;
 bool automatic=true,notify=false,manual=false,hidden=false;
 std::future<String> pending;
 static String u(const char* x){return String::fromUTF8(x);}
 ReleaseCheck(){
  File config=File::getSpecialLocation(File::currentExecutableFile).getParentDirectory().getSiblingFile("Resources").getChildFile("project.json");
  if(!config.existsAsFile())config=File::getSpecialLocation(File::currentExecutableFile).getSiblingFile("project.json");
  auto obj=JSON::parse(config);
  auto field=[&](String key){return obj.getProperty(key,"").toString().trim();};
  site=field("site").trimCharactersAtEnd("/");if(!web(site)||site.containsAnyOf("?#"))site.clear();
  github=field("github");if(!github.startsWith("https://github.com/")||!web(github))github.clear();
  donate=field("support");if(!web(donate))donate.clear();
  wallet=field("wallet");network=field("network");if(network.isEmpty()||wallet.containsAnyOf(" \r\n\t"))wallet.clear();
  auto path=field("preview");if(path.length()>3&&path[1]==':'&&File::isAbsolutePath(path)&&File(path).getChildFile("index.html").existsAsFile())local=File(path);
  automatic=!prefs.existsAsFile();
  if(!available())status=u("Канал обновлений пока не настроен");
  else if(automatic)check(false);else status=u("Автопроверка отключена");
 }
 bool available()const{return site.isNotEmpty()||local!=File();}
 void page(String anchor){
  if(site.isNotEmpty())URL(site+"/"+(anchor.isEmpty()?String():"doubler.html"+anchor)).launchInDefaultBrowser();
  else if(local!=File())URL(local.getChildFile(anchor.isEmpty()?"index.html":"doubler.html")).launchInDefaultBrowser();
 }
 void toggle(){
  bool ok=automatic?(settings().createDirectory().wasOk()&&prefs.replaceWithText("off")):prefs.deleteFile();
  if(!ok){status=u("Не удалось сохранить настройку");return;}
  automatic=!automatic;if(automatic)check(true);else{notify=false;status=u("Автопроверка отключена");}
 }
 static String readFeed(String base,File root){
  String data;
  if(base.isEmpty()){
   auto f=root.getChildFile("latest.json");if(f.getSize()>16384)return {};data=f.loadFileAsString();
  }else{
   int code=0;
   auto stream=URL(base+"/latest.json").createInputStream(URL::InputStreamOptions(URL::ParameterHandling::inAddress).withConnectionTimeoutMs(3000).withNumRedirectsToFollow(0).withStatusCode(&code).withExtraHeaders("Cache-Control: no-cache\r\n"));
   if(!stream||code!=200)return {};
   MemoryBlock bytes;stream->readIntoMemoryBlock(bytes,16385);if(bytes.getSize()>16384)return {};data=bytes.toString();
  }
  auto json=JSON::parse(data);
  if(json.getProperty("product","").toString()!="aureon-doubler-win64")return {};
  auto v=json.getProperty("version","").toString();return number(v)<0?String():v;
 }
 void check(bool requested){
  if(!available()||pending.valid())return;
  manual=requested;status=u("Проверяю версию…");
  pending=std::async(std::launch::async,readFeed,site,local);
 }
 void poll(){
  if(!pending.valid()||pending.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return;
  String v;try{v=pending.get();}catch(...){}
  if(v.isEmpty()){status=u("Проверка не удалась. Попробуй позже.");return;}
  latest=v;notify=number(v)>number(version());
  status=notify?u("Доступна версия  ")+v:u("Установлена актуальная версия");
  if(notify&&(manual||automatic))hidden=false;
 }
};
