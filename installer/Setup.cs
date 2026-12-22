// SPDX-License-Identifier: AGPL-3.0-only
using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using System.Reflection;
using System.Globalization;
using System.Runtime.InteropServices;
using Microsoft.Win32;
[assembly: AssemblyTitle("AUREON Doubler Setup")]
[assembly: AssemblyCompany("AUREON")]
[assembly: AssemblyVersion("0.6.2.0")]
class Setup:Form{
 const string product="AUREON Doubler", version="0.6.2";
 const string key=@"Software\Microsoft\Windows\CurrentVersion\Uninstall\AUREON Doubler";
 static string home=Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
 static string folder=Path.Combine(home,@"Programs\Common\VST3\AUREON Doubler.vst3");
 static string cache=Path.Combine(home,@"AUREON\Doubler\Setup.exe");
 static string dll=Path.Combine(folder,@"Contents\x86_64-win\AUREON Doubler.vst3");
 static string info=Path.Combine(folder,@"Contents\Resources\moduleinfo.json");
 bool ru=CultureInfo.CurrentUICulture.TwoLetterISOLanguageName=="ru",remove,done,working;
 Rectangle action=new Rectangle(424,366,294,48),lang=new Rectangle(637,20,51,32),close=new Rectangle(709,18,42,38),del=new Rectangle(424,422,294,30);
 string error="";Point hover=new Point(-1,-1),drag;bool moving;
 Color ice=Color.FromArgb(146,221,255),mint=Color.FromArgb(123,245,206),dim=Color.FromArgb(159,175,199),white=Color.FromArgb(237,245,255);
 float time=0;Timer timer=new Timer();
 string L(string a,string b){return ru?a:b;}
 protected override void Dispose(bool disposing){
  if(disposing)timer.Dispose();
  base.Dispose(disposing);
 }
 Setup(bool uninstall){
  Text=product+" Setup";remove=uninstall;DoubleBuffered=true;FormBorderStyle=FormBorderStyle.None;StartPosition=FormStartPosition.CenterScreen;
  ClientSize=new Size(770,470);BackColor=Color.FromArgb(9,12,21);AutoScaleMode=AutoScaleMode.None;
  Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);KeyPreview=true;
  timer.Interval=36;timer.Tick+=delegate{time+=.036f;Invalidate(new Rectangle(0,60,395,406));};timer.Start();
 }
 void label(Graphics g,string text,int x,int y,int w,int h,float size,Color c,bool bold=false,bool center=false,bool control=false){
  using(var f=new Font(control||bold?"Segoe UI Semibold":"Segoe UI",size,FontStyle.Regular,GraphicsUnit.Pixel))
  using(var brush=new SolidBrush(c))
  using(var sf=new StringFormat()){sf.Alignment=center?StringAlignment.Center:StringAlignment.Near;sf.LineAlignment=StringAlignment.Center;sf.Trimming=StringTrimming.EllipsisCharacter;g.DrawString(text,f,brush,new RectangleF(x,y,w,h),sf);}
 }
 void button(Graphics g,Rectangle b,string text,Color color){
  bool hot=b.Contains(hover);
  using(var p=new GraphicsPath()){
   p.AddArc(b.X,b.Y,b.Height,b.Height,90,180);p.AddArc(b.Right-b.Height,b.Y,b.Height,b.Height,-90,180);p.CloseFigure();
   using(var fill=new SolidBrush(Color.FromArgb(hot?55:27,color)))g.FillPath(fill,p);
   using(var pen=new Pen(Color.FromArgb(hot?240:143,color),1.2f))g.DrawPath(pen,p);
  }
  label(g,text,b.X,b.Y,b.Width,b.Height,b.Height>40?17:14,color,false,true,true);
 }
 protected override void OnPaint(PaintEventArgs ev){
  Graphics g=ev.Graphics;g.SmoothingMode=SmoothingMode.AntiAlias;g.TextRenderingHint=System.Drawing.Text.TextRenderingHint.AntiAliasGridFit;
  using(var p=new Pen(Color.FromArgb(50,65,84)))g.DrawRectangle(p,0,0,769,469);
  for(int j=0;j<3;j++)using(var p=new Pen(j==1?mint:ice,3))g.DrawLine(p,29+j*6,45,38+j*6,25);
  label(g,"A U R E O N",63,18,166,35,17,white,true);
  button(g,lang,ru?"EN":"RU",ice);
  label(g,"×",709,18,42,38,25,close.Contains(hover)?white:dim,false,true);
  double v=time;float cx=201,cy=236;
  using(var halo=new GraphicsPath()){halo.AddEllipse(11,54,380,364);using(var glow=new PathGradientBrush(halo)){glow.CenterColor=Color.FromArgb(49,ice);glow.SurroundColors=new[]{Color.Transparent};g.FillPath(glow,halo);}}
  for(int j=0;j<21;j++){
   var pts=new PointF[99];
   for(int i=0;i<pts.Length;i++){float x=4*i;pts[i]=new PointF(x,cy+(float)(27*Math.Sin(.022*x+.46*v+j*.08)+13*Math.Cos(.031*x-.28*v+j*.04)+(j-10)*1.8));}
   using(var pen=new Pen(Color.FromArgb(17,ice),.72f))g.DrawLines(pen,pts);
  }
  for(int j=0;j<26;j++){
   var pts=new PointF[181];
   for(int k=0;k<=180;k++){double a=Math.PI*k/90,r=102+j*.78+(5+3*Math.Sin(v))*Math.Sin(3*a+v+j*.093)+4*Math.Cos(5*a-v*.8-j*.13)+3*Math.Sin(2*a+v*.54);
    pts[k]=new PointF(cx+(float)(r*Math.Sin(a)),cy-(float)(r*Math.Cos(a)));}
   using(var pen=new Pen(Color.FromArgb(j==0||j==25?215:39,121+3*j,241-3*j,213+j),j==0||j==25?1.4f:.82f))g.DrawLines(pen,pts);
   if(j==13)foreach(int index in new[]{0,45,135}){
    var pt=pts[(index+180+(int)(3*Math.Sin(v+index)))%180];Color c=index==0?Color.FromArgb(201,173,255):index==45?ice:mint;
    for(int k=18;k>3;k-=3)using(var br=new SolidBrush(Color.FromArgb(27,c)))g.FillEllipse(br,pt.X-k,pt.Y-k,2*k,2*k);
    using(var br=new SolidBrush(c))g.FillEllipse(br,pt.X-5,pt.Y-5,10,10);
   }
  }
  label(g,"Doubler",80,211,242,41,31,white,true,true);label(g,"V S T 3    /    x 6 4",80,251,242,23,12,ice,false,true);
  label(g,"AUREON    /    "+version,80,406,242,24,12,dim,false,true);
  label(g,remove?L("УДАЛЕНИЕ","UNINSTALL"):L("УСТАНОВКА","SETUP"),424,84,310,25,13,mint,true);
  label(g,done?L("Готово","All done"):product,422,114,330,49,32,white,true);
  string note=done?(remove?L("Плагин удалён. Аудиофайлы сохранены.","Plugin removed. Your audio files are intact."):L("Открой DAW и найди AUREON Doubler в списке эффектов VST3. При необходимости обнови список плагинов.","Open your DAW and look for AUREON Doubler in the VST3 effects list. Rescan plugins if needed.")):
   remove?L("Закрой DAW перед удалением. Твои записи, проекты и созданные слои останутся на месте.","Close your DAW before removal. Recordings, projects and rendered layers will be kept."):
   L("До четырёх даблов и гармония из одной записи. Перед установкой закрой DAW.","Create up to four doubles and a harmony from one take. Close your DAW before installing.");
  label(g,note,424,166,306,96,16,white);
  label(g,error.Length>0?error:L("Папка VST3 текущего пользователя","Current user's VST3 folder"),424,270,309,42,14,error.Length>0?Color.LightSalmon:dim);
  label(g,@"%LOCALAPPDATA%\Programs\Common\VST3",424,309,326,31,13,ice);
  button(g,action,done?L("Закрыть","Close"):working?L("Подожди…","Working…"):remove?L("Удалить плагин","Uninstall plugin"):File.Exists(dll)?L("Обновить плагин","Update plugin"):L("Установить","Install"),remove?Color.LightSalmon:mint);
  if(!done&&File.Exists(dll))label(g,remove?L("Назад","Back"):L("Удалить плагин","Uninstall plugin"),del.X,del.Y,del.Width,del.Height,14,del.Contains(hover)?ice:dim,false,true,true);
 }
 protected override void OnMouseDown(MouseEventArgs e){
  if(e.Button!=MouseButtons.Left)return;
  drag=e.Location;moving=e.Y<64&&!lang.Contains(drag)&&!close.Contains(drag);
 }
 protected override void OnMouseMove(MouseEventArgs e){
  if(moving){Left+=e.X-drag.X;Top+=e.Y-drag.Y;return;}
  hover=e.Location;Cursor=action.Contains(hover)||lang.Contains(hover)||close.Contains(hover)||(!done&&File.Exists(dll)&&del.Contains(hover))?Cursors.Hand:Cursors.Default;Invalidate();
 }
 protected override void OnMouseUp(MouseEventArgs e){
  bool moved=moving;moving=false;if(moved||working||e.Button!=MouseButtons.Left)return;
  if(close.Contains(e.Location)){Close();return;}
  if(lang.Contains(e.Location))ru=!ru;
  if(!done&&del.Contains(e.Location)&&File.Exists(dll)){remove=!remove;error="";}
  if(action.Contains(e.Location)&&action.Contains(drag))Run();
  Invalidate();
 }
 protected override void OnKeyDown(KeyEventArgs e){if(e.KeyCode==Keys.Escape)Close();if(e.KeyCode==Keys.Enter&&!working)Run();}
 void Run(){
  if(done){Close();return;}
  working=true;Refresh();
  try{Apply(remove);done=true;error="";}
  catch(IOException){error=L("Закрой DAW и проверь доступ к папке.","Close your DAW and check folder access.");}
  catch(Exception e){error=L("Ошибка установки","Setup error");MessageBox.Show(this,e.Message,Text);}
  working=false;Invalidate();
 }
 static void Apply(bool uninstall){
  string id=Guid.NewGuid().ToString("N");
  string[] files={dll,info,Path.Combine(Path.GetDirectoryName(info),"project.json"),cache};
  string[] data={"effect","metadata","project",null};
  int n=uninstall||String.Equals(cache,Application.ExecutablePath,StringComparison.OrdinalIgnoreCase)?3:4;
  bool[] installed=new bool[n];bool ok=false;
  try{
   for(int i=0;i<n;i++){
    string target=files[i],temp=target+"."+id;
    if(!uninstall){
     Directory.CreateDirectory(Path.GetDirectoryName(target));
     if(i==3)File.Copy(Application.ExecutablePath,temp);
     else using(Stream input=Assembly.GetExecutingAssembly().GetManifestResourceStream(data[i]))
      using(Stream output=File.Open(temp,FileMode.CreateNew,FileAccess.Write))input.CopyTo(output);
    }
    if(File.Exists(target)){
     using(File.Open(target,FileMode.Open,FileAccess.ReadWrite,FileShare.None)){}
     File.Move(target,temp+".old");
    }
    if(!uninstall){File.Move(temp,target);installed[i]=true;}
   }
#if !TEST
   if(uninstall)Registry.CurrentUser.DeleteSubKeyTree(key,false);
   else using(RegistryKey k=Registry.CurrentUser.CreateSubKey(key)){
    k.SetValue("DisplayName",product+" (VST3)");k.SetValue("DisplayVersion",version);k.SetValue("Publisher","AUREON");k.SetValue("InstallLocation",folder);
    k.SetValue("DisplayIcon",cache);k.SetValue("UninstallString","\""+cache+"\" /uninstall");
    k.SetValue("NoModify",1);k.SetValue("NoRepair",1);
   }
#endif
   ok=true;
  }finally{
   for(int i=n-1;i>=0;i--){
    string target=files[i],temp=target+"."+id,backup=temp+".old";
    if(!ok){if(installed[i])File.Delete(target);if(File.Exists(backup))File.Move(backup,target);}
    else if(File.Exists(backup))File.Delete(backup);
    if(File.Exists(temp))File.Delete(temp);
   }
  }
  if(uninstall){
   foreach(string dir in new[]{Path.GetDirectoryName(dll),Path.GetDirectoryName(info),Path.Combine(folder,"Contents"),folder})
    try{if(Directory.Exists(dir)&&Directory.GetFileSystemEntries(dir).Length==0)Directory.Delete(dir);}catch(IOException){}
   if(!String.Equals(cache,Application.ExecutablePath,StringComparison.OrdinalIgnoreCase)&&File.Exists(cache))File.Delete(cache);
  }
 }
 [STAThread]static int Main(string[] args){
  Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
#if TEST
  home=Path.Combine(Environment.CurrentDirectory,"trial-"+Guid.NewGuid().ToString("N"));
  folder=Path.Combine(home,"demo.vst3");cache=Path.Combine(home,"Setup.exe");
  dll=Path.Combine(folder,@"Contents\x86_64-win\AUREON Doubler.vst3");info=Path.Combine(folder,@"Contents\Resources\moduleinfo.json");
  using(var f=new Setup(false))using(var bmp=new Bitmap(770,470)){
   f.ru=true;f.DrawToBitmap(bmp,new Rectangle(0,0,770,470));bmp.Save("setup.png",System.Drawing.Imaging.ImageFormat.Png);
  }
  Apply(false);Apply(false);if(!File.Exists(dll)||!File.Exists(info)||!File.Exists(cache))return 2;
  Console.WriteLine("Installed and updated: "+new FileInfo(dll).Length);
  using(File.OpenRead(info)){try{Apply(false);return 3;}catch(IOException){}}
  if(!File.Exists(dll)||!File.Exists(info))return 4;
  Apply(true);if(Directory.Exists(folder)||File.Exists(cache))return 5;
  Console.WriteLine("Rollback and uninstall OK");return 0;
#else
  Application.Run(new Setup(args.Length>0&&args[0]=="/uninstall"));return 0;
#endif
 }
}


