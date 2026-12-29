using System;
using System.IO;
using System.IO.Compression;
using System.Text;
using System.Linq;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Windows.Forms;
using System.Diagnostics;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Web.Script.Serialization;

public class Profile {
 public string exe="", game="", saves="", args="", resolution="Nativa", screen="Tela cheia", fps="60", icons="Automático", language="Português";
 public bool vsync=true, minimize=true;
 public int volume=100;
 public Dictionary<string,string> keys=new Dictionary<string,string>{{"A","J"},{"B","K"},{"X","U"},{"Y","I"},{"LB","Q"},{"RB","E"},{"LT","R"},{"RT","F"},{"Up","W"},{"Down","S"},{"Left","A"},{"Right","D"}};
 public List<string> mods=new List<string>(), cheats=new List<string>();
}
public class Item {public string id="", name="", description="", unlocked=""; public int points=0; public bool secret=false;}
class Launcher:Form {
 
 static string data=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"UFC4MONS","Launcher");
 static string FileAt(string name){return Path.Combine(data,name);}
 static JavaScriptSerializer json=new JavaScriptSerializer();
 Profile p=new Profile();
 string[] tabs={"Início","Gráficos","Cheats","Troféus","Mods","Controles","Sistema"};
 int page,selected,first,filter;
 bool ready,drag,pressed;
 string note="",binding="";
 DateTime until;
 Process running;
 Point anchor;
 Timer timer=new Timer();
 class Row {public string title,value,help;public Action<int> act;}
 List<Row> rows=new List<Row>();
 class Hit {public Rectangle r; public Action click; public int index;}
 List<Hit> hits=new List<Hit>();
 Point mouse=new Point(-1,-1);
 Graphics g;
 Image arena;
 PrivateFontCollection fonts=new PrivateFontCollection();
 FontFamily headline,body;
 Color lime=Color.FromArgb(206,250,10),white=Color.White,gray=Color.FromArgb(191,194,201),ink=Color.FromArgb(18,18,21);
 [DllImport("user32.dll")] static extern bool SetProcessDPIAware();
 [DllImport("xinput1_4.dll")] static extern int XInputGetState(int index,out Pad state);
 [StructLayout(LayoutKind.Sequential)] struct Pad {public uint seq; public ushort buttons;public byte l,r;public short x,y,u,v;}
 int pad=-1,last;
 static Stream Resource(string key){return typeof(Launcher).Assembly.GetManifestResourceStream(key);}
 FontFamily LoadFont(string key){
  using(var s=Resource(key)){
   byte[] bytes=new BinaryReader(s).ReadBytes((int)s.Length);
   IntPtr ptr=Marshal.AllocCoTaskMem(bytes.Length);
   Marshal.Copy(bytes,0,ptr,bytes.Length); fonts.AddMemoryFont(ptr,bytes.Length);
   return fonts.Families.First(f=>key=="title"?f.Name.Contains("Extra"):f.Name.Contains("Semi"));
  }
 }
 [STAThread] static void Main(string[] args){
  SetProcessDPIAware(); Application.EnableVisualStyles();
  bool proof=args.Contains("--preview");
  if(proof)data=Path.Combine(Path.GetTempPath(),"mons-preview-"+Guid.NewGuid());
  try{
   Directory.CreateDirectory(data);
   using(var app=new Launcher()){
    if(proof){app.Preview();return;}
    Application.Run(app);
   }
  }catch(Exception ex){if(proof)throw;MessageBox.Show(ex.Message,"UFC4MONS");}
 }
 Launcher(){
  Text="UFC4MONS";Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
  FormBorderStyle=FormBorderStyle.None;StartPosition=FormStartPosition.CenterScreen;DoubleBuffered=true;BackColor=Color.Black;
  var area=Screen.PrimaryScreen.WorkingArea;
  int w=Math.Min(1440,Math.Min(area.Width,area.Height*16/9));
  ClientSize=new Size(w,w*9/16);
  headline=LoadFont("title");body=LoadFont("body");arena=Image.FromStream(Resource("arena"));
  if(File.Exists(FileAt("profile.json"))){
   try{p=json.Deserialize<Profile>(File.ReadAllText(FileAt("profile.json")));if(p==null||p.keys==null||p.mods==null||p.cheats==null)throw new Exception();}
   catch{File.Copy(FileAt("profile.json"),FileAt("invalid-"+DateTime.UtcNow.Ticks+".json"));p=new Profile();Tell("Perfil inválido. Uma cópia foi preservada.");}
  }
  AutoDetectRuntime();
  Directory.CreateDirectory(FileAt("mods"));Directory.CreateDirectory(FileAt("backups"));
  Go(0);
  timer.Interval=60;timer.Tick+=(s,e)=>Tick();timer.Start();
 }
 void Save(){
  string dest=FileAt("profile.json"),tmp=dest+".tmp";
  File.WriteAllText(tmp,json.Serialize(p),new UTF8Encoding(false));
  if(File.Exists(dest))File.Replace(tmp,dest,null);else File.Move(tmp,dest);
 }
 void Tell(string s){note=s;until=DateTime.Now.AddSeconds(5);Invalidate();}
 void Run(Action a){
  try{a();}catch(Exception e){Tell(e.Message);}
  Invalidate();
 }
 void Arguments(){
  using(var dialog=new Form{Text="Argumentos de inicialização",ClientSize=new Size(560,112),StartPosition=FormStartPosition.CenterParent,FormBorderStyle=FormBorderStyle.FixedDialog,MaximizeBox=false,MinimizeBox=false}){
   var input=new TextBox{Text=p.args,Bounds=new Rectangle(16,18,528,30),Font=SystemFonts.MessageBoxFont};
   var ok=new Button{Text="Salvar",Bounds=new Rectangle(438,60,106,34),DialogResult=DialogResult.OK};
   var cancel=new Button{Text="Cancelar",Bounds=new Rectangle(320,60,106,34),DialogResult=DialogResult.Cancel};
   dialog.Controls.AddRange(new Control[]{input,ok,cancel});dialog.AcceptButton=ok;dialog.CancelButton=cancel;
   if(dialog.ShowDialog(this)==DialogResult.OK)p.args=input.Text;
  }
 }
 void Browse(bool exe){
  using(var d=new OpenFileDialog{Title=exe?"Selecione o aplicativo de inicialização":"Selecione a imagem ou o arquivo do jogo",Filter=exe?"Aplicativo|*.exe":"Todos os arquivos|*.*"}){
   if(d.ShowDialog(this)!=DialogResult.OK)return;
   if(exe){
    if(String.Equals(Path.GetFullPath(d.FileName),Path.GetFullPath(Application.ExecutablePath),StringComparison.OrdinalIgnoreCase))throw new Exception("Escolha o aplicativo de inicialização.");
    p.exe=d.FileName;
   }else p.game=d.FileName;
   Save();RefreshRows();if(page==0)SelectRow(1);
  }
 }
 void Folder(bool saves){
  using(var d=new FolderBrowserDialog{Description=saves?"Pasta dos saves":"Pasta do jogo",ShowNewFolderButton=false}){
   if(d.ShowDialog(this)!=DialogResult.OK)return;
   if(saves)p.saves=d.SelectedPath;else p.game=d.SelectedPath;
   Save();RefreshRows();
  }
 }
 bool ValidGame(){return String.IsNullOrEmpty(p.game)||File.Exists(p.game)||Directory.Exists(p.game);}
 bool ValidExe(){return File.Exists(p.exe)&&String.Equals(Path.GetExtension(p.exe),".exe",StringComparison.OrdinalIgnoreCase)&&!String.Equals(Path.GetFullPath(p.exe),Path.GetFullPath(Application.ExecutablePath),StringComparison.OrdinalIgnoreCase);}
 void AutoDetectRuntime(){
  if(ValidExe())return;
  string here=Path.GetDirectoryName(Application.ExecutablePath);
  foreach(string rel in new[]{"sacredfire-game.exe","bin\\sacredfire-game.exe","..\\bin\\sacredfire-game.exe","..\\..\\out\\windows\\bin\\sacredfire-game.exe"}){
   string c=Path.GetFullPath(Path.Combine(here,rel));
   if(File.Exists(c)){p.exe=c;if(String.IsNullOrEmpty(p.args))p.args="--app0 {game}";break;}
  }
 }
 void Play(){
  if(running!=null){Tell("O jogo já está aberto.");return;}
  if(!ValidExe()){Browse(true);if(ValidExe())Tell("Executável selecionado. Pressione Jogar para iniciar.");return;}
  if(!ValidGame()){Go(6);Tell("Selecione novamente os dados do jogo.");return;}
  Save();
  string effArgs=p.args;
  if(String.IsNullOrEmpty(effArgs)&&!String.IsNullOrEmpty(p.game)&&Path.GetFileName(p.exe).Equals("sacredfire-game.exe",StringComparison.OrdinalIgnoreCase))
   effArgs="--app0 {game}";
  if(effArgs.Contains("{game}")&&String.IsNullOrEmpty(p.game)){Go(6);Tell("Selecione os dados de PS4 em Sistema.");return;}
  string game=p.game??"";
  if(game.EndsWith("\\"))game+="\\";
  string args=effArgs.Replace("{profile}","\""+FileAt("profile.json")+"\"").Replace("{game}","\""+game+"\"");
  var info=new ProcessStartInfo(p.exe,args){UseShellExecute=false,WorkingDirectory=Path.GetDirectoryName(p.exe)};
  info.EnvironmentVariables["UFC4MONS_PROFILE"]=FileAt("profile.json");
  info.EnvironmentVariables["UFC4MONS_DATA"]=data;
  info.EnvironmentVariables["UFC4MONS_GAME"]=p.game;
  // Translate UFC4MONS launcher profile to validated UFC 4 runtime environment variables.
  int rw=1920,rh=1080;
  if(p.resolution.Contains("1280")){rw=1280;rh=720;}
  else if(p.resolution.Contains("1600")){rw=1600;rh=900;}
  else if(p.resolution.Contains("2560")){rw=2560;rh=1440;}
  else if(p.resolution.Contains("3840")){rw=3840;rh=2160;}
  info.EnvironmentVariables["BB_INTERNAL_WIDTH"]=rw.ToString();
  info.EnvironmentVariables["BB_INTERNAL_HEIGHT"]=rh.ToString();
  info.EnvironmentVariables["BB_FULLSCREEN"]=p.screen=="Janela"?"0":"1";
  info.EnvironmentVariables["BB_FPS_LIMIT"]=p.fps=="Livre"?"0":p.fps;
  info.EnvironmentVariables["BB_PRESENT_MODE"]=p.vsync?"Fifo":"Mailbox";
  info.EnvironmentVariables["BB_VBLANK_HZ"]="480";
  info.EnvironmentVariables["BB_FLIP_RATE"]="0";
  info.EnvironmentVariables["BB_PREUPLOAD"]="1";
  info.EnvironmentVariables["BB_HONEST_LABELS"]="1";
  info.EnvironmentVariables["BB_COPY_GPU_BUFFERS"]="1";
  info.EnvironmentVariables["BB_READBACKS"]="2";
  info.EnvironmentVariables["BB_READBACK_LINEAR"]="1";
  info.EnvironmentVariables["BB_READBACK_LINEAR_ONLY"]="s";
  info.EnvironmentVariables["BB_GPU_WRITE_TWINS"]="0";
  info.EnvironmentVariables["BB_ALPHA_TO_MASK"]="1";
  info.EnvironmentVariables["BB_WRITE_STEP"]="1";
  info.EnvironmentVariables["BB_WRITE_WINDOW"]="1";
  info.EnvironmentVariables["BB_WRITE_WINDOW_MAX_BYTES"]="256";
  info.EnvironmentVariables["BB_TIMER_SLEEP"]="1";
  info.EnvironmentVariables["BB_TIMER_SPIN_US"]="200";
  info.EnvironmentVariables["BB_GUEST_MXCSR"]="1";
  info.EnvironmentVariables["BB_BP5240"]="1";
  info.EnvironmentVariables["BB_GC_STALE_SECONDS"]="60";
  info.EnvironmentVariables["BB_PREP_WORKERS"]="4";
  info.EnvironmentVariables["UFC4_DLC_UNLOCK"]="0";
  info.EnvironmentVariables["UFC4_VANITY_UNLOCK"]="0";
  running=Process.Start(info);
  if(p.minimize)WindowState=FormWindowState.Minimized;
  Invalidate();
 }
 void Backup(){
  if(!Directory.Exists(p.saves))throw new Exception("Escolha uma pasta de saves em Sistema.");
  string folder=Path.GetFullPath(p.saves).TrimEnd('\\')+"\\";
  if(FileAt("backups").StartsWith(folder,StringComparison.OrdinalIgnoreCase))throw new Exception("Escolha apenas a pasta dos saves.");
  string dest=FileAt("backups\\Saves-"+DateTime.Now.ToString("yyyyMMdd-HHmmss-fff")+".zip");
  ZipFile.CreateFromDirectory(folder,dest+".partial");File.Move(dest+".partial",dest);Tell("Backup salvo em "+Path.GetFileName(dest));
 }
 void Open(string path){Process.Start(new ProcessStartInfo(path){UseShellExecute=true});}
 void Add(string label,string value,string help,Action<int> action){rows.Add(new Row{title=label,value=value,help=help,act=action});}
 void Cycle(string title,string value,string help,Action<string> set,params string[] values){
  Add(title,"‹    "+value+"    ›",help,d=>set(values[(Array.IndexOf(values,value)+d+values.Length)%values.Length]));
 }
 void Toggle(string label,bool on,string help,Action<bool> set){Add(label,on?"Ativado":"Desativado",help,d=>set(!on));}
 static void Mark(List<string> list,string id,bool on){if(on)list.Add(id);else list.Remove(id);}
 List<Item> Items(string name){
  if(!File.Exists(FileAt(name)))return new List<Item>();
  try{return json.Deserialize<List<Item>>(File.ReadAllText(FileAt(name))).Where(x=>x!=null&&!String.IsNullOrWhiteSpace(x.id)&&!String.IsNullOrWhiteSpace(x.name)).GroupBy(x=>x.id).Select(x=>x.First()).ToList();}
  catch{Tell("Não foi possível ler "+name);return new List<Item>();}
 }
 string Short(string path){return String.IsNullOrEmpty(path)?"Selecionar…":Path.GetFileName(path.TrimEnd('\\'));}
 void Go(int n){page=(n+tabs.Length)%tabs.Length;selected=page==0&&ValidExe()?1:0;first=0;binding="";note="";RefreshRows();Invalidate();}
 void RefreshRows(){
  rows.Clear();ready=ValidExe()&&ValidGame();
  switch(page){
   case 0:
    Add("Executável",Short(p.exe),p.exe,d=>Browse(true));
    Add("Jogar","","",d=>Play());break;
   case 1:
    Cycle("Modo de exibição",p.screen,"Como o jogo deve ocupar a tela.",v=>p.screen=v,"Tela cheia","Janela","Sem bordas");
    Cycle("Resolução",p.resolution,"Nativa usa a resolução do monitor.",v=>p.resolution=v,"Nativa","1280 × 720","1600 × 900","1920 × 1080","2560 × 1440","3840 × 2160");
    Cycle("Limite de quadros",p.fps,"Quadros por segundo solicitados ao jogo.",v=>p.fps=v,"30","60","90","120","144","Livre");
    Toggle("Sincronização vertical",p.vsync,"Sincroniza a apresentação com o monitor.",v=>p.vsync=v);
    Cycle("Idioma do jogo",p.language,"O idioma precisa estar disponível na instalação.",v=>p.language=v,"Português","English","Español");
    Cycle("Volume geral",p.volume+"%","Volume solicitado ao jogo.",v=>p.volume=int.Parse(v.TrimEnd('%')),Enumerable.Range(0,11).Select(i=>i*10+"%").ToArray());break;
   case 2:
    foreach(var item in Items("cheats.json")){var x=item;Toggle(x.name,p.cheats.Contains(x.id),x.description,v=>Mark(p.cheats,x.id,v));}
    if(rows.Count==0)Add("Nenhum cheat disponível","Abrir pasta","O jogo fornece as opções pelo arquivo cheats.json.",d=>Open(data));
    else Add("Desativar todos","","Remove todas as opções selecionadas.",d=>p.cheats.Clear());break;
   case 3:
    var all=Items("trophies.json");
    Cycle("Troféus   "+all.Count(x=>!String.IsNullOrEmpty(x.unlocked))+" / "+all.Count,new[]{"Todos","Conquistados","Bloqueados"}[filter],"Progresso registrado pelo jogo.",v=>filter=v=="Todos"?0:v=="Conquistados"?1:2,"Todos","Conquistados","Bloqueados");
    foreach(var x in all){
     bool won=!String.IsNullOrEmpty(x.unlocked);
     if(filter!=0&&filter!=(won?1:2))continue;
     bool hide=x.secret&&!won;
     Add(hide?"Troféu secreto":x.name,(won?x.unlocked:"Bloqueado")+"   /   "+x.points+" G",hide?"Continue jogando para revelar este troféu.":x.description,null);
    }
    if(rows.Count==1)Add(all.Count==0?"Aguardando dados do jogo":"Nenhum resultado","Atualizar","O progresso é lido de trophies.json.",d=>RefreshRows());break;
   case 4:
    Add("Pasta de mods","Abrir pasta","Coloque cada mod em uma subpasta e atualize a lista.",d=>Open(FileAt("mods")));
    Add("Atualizar lista","Recarregar","Os mods ativos são enviados no perfil.",d=>RefreshRows());
    foreach(string folder in Directory.GetDirectories(FileAt("mods")).OrderBy(x=>x)){
     string id=Path.GetFileName(folder);Toggle(id,p.mods.Contains(id),folder,v=>Mark(p.mods,id,v));
    }break;
   case 5:
    Cycle("Ícones de controle",p.icons,"Preferência de ícones para o jogo.",v=>p.icons=v,"Automático","Xbox","PlayStation","Switch","Teclado");
    Add("Restaurar teclado","Padrão","Volta ao mapeamento inicial.",d=>p.keys=new Profile().keys);
    foreach(string key in p.keys.Keys){string k=key;Add("Botão  "+k,p.keys[k],"Enter para remapear. Teclas repetidas trocam de posição.",d=>binding=k);}break;
   case 6:
    Add("Aplicativo de inicialização",Short(p.exe),p.exe,d=>Browse(true));
    Add("Adicionar à Steam","SteamGridDB","Cria atalho EA SPORTS UFC 4 na Steam com capas (SteamGridDB ou arte UFC4MONS).",d=>Tell(SteamIntegration.AddToSteam(Application.ExecutablePath,data,arena,headline)));
    Add("Argumentos de inicialização",String.IsNullOrEmpty(p.args)?"Editar…":p.args,"Use {game} para os dados de PS4 e {profile} para o perfil, sem aspas.",d=>Arguments());
    Add("Pasta do jogo de PS4",Short(p.game),p.game,d=>Folder(false));
    Add("Arquivo do jogo de PS4","Selecionar…","Selecione uma imagem ou arquivo aceito pelo jogo.",d=>Browse(false));
    Add("Limpar caminho dos dados","Limpar","Mantém todos os arquivos no disco.",d=>p.game="");
    Toggle("Minimizar ao jogar",p.minimize,"O launcher volta quando o jogo fecha.",v=>p.minimize=v);
    Add("Pasta de saves",Short(p.saves),p.saves,d=>Folder(true));
    Add("Criar backup","Salvar ZIP","Copia a pasta de saves para um novo arquivo ZIP.",d=>Backup());
    Add("Backups","Abrir pasta","Extraia o ZIP em uma pasta separada para conferir os arquivos.",d=>Open(FileAt("backups")));
    Add("Perfil e dados","Abrir pasta",data,d=>Open(data));
    Add("Diagnóstico","Gerar relatório","Informações locais do sistema e validação dos caminhos.",d=>{
     string file=FileAt("diagnostico.txt");
     File.WriteAllLines(file,new[]{"UFC4MONS Launcher",DateTime.Now.ToString(),Environment.OSVersion.ToString(),"64 bits "+Environment.Is64BitOperatingSystem,"Monitor "+Screen.PrimaryScreen.Bounds.Size,"Executável "+ValidExe(),"Dados opcionais válidos "+ValidGame(),"Controle "+(pad>=0),"Mods selecionados "+p.mods.Count,"Cheats selecionados "+p.cheats.Count});Open(file);
    });break;
  }
  SelectRow(selected);
 }
 void SelectRow(int i){
  selected=Math.Max(0,Math.Min(i,rows.Count-1));
  first=Math.Max(0,Math.Min(Math.Max(first,selected-5),selected));Invalidate();
 }
 void Activate(int d){
  if(rows[selected].act==null)return;
  Run(()=>{rows[selected].act(d);Save();RefreshRows();});
 }

 void Tick(){
  if(note!=""&&DateTime.Now>until){note="";Invalidate();}
  if(running!=null&&running.HasExited){
   int code=running.ExitCode;running.Dispose();running=null;
   if(WindowState==FormWindowState.Minimized)WindowState=FormWindowState.Normal;
   RefreshRows();Tell(code==0?"Jogo encerrado.":"Jogo encerrado com código "+code);
  }
  if(!ContainsFocus)return;
  int old=pad;pad=-1;int b=0;
  for(int i=0;i<4;i++){
   Pad s;if(XInputGetState(i,out s)!=0)continue;
   pad=i;b=s.buttons;
   if(s.y>20000)b|=1;if(s.y< -20000)b|=2;if(s.x< -20000)b|=4;if(s.x>20000)b|=8;break;
  }
  if(old!=pad)Invalidate();
  int edge=b&~last;last=b;
  int[] mask={1,2,4,8,256,512,4096,8192,16};
  Keys[] keys={Keys.Up,Keys.Down,Keys.Left,Keys.Right,Keys.PageUp,Keys.PageDown,Keys.Enter,Keys.Escape,Keys.F5};
  for(int i=0;i<mask.Length;i++)if((edge&mask[i])!=0){Input(keys[i]);break;}
 }
 void Input(Keys k){
  if(binding!=""){
   if(k!=Keys.Escape){
    string other=p.keys.FirstOrDefault(x=>x.Value==k.ToString()).Key;
    if(other!=null)p.keys[other]=p.keys[binding];p.keys[binding]=k.ToString();Run(Save);
   }
   binding="";RefreshRows();return;
  }
  switch(k){
   case Keys.PageUp:Go(page-1);break;
   case Keys.Tab:case Keys.PageDown:Go(page+1);break;
   case Keys.Escape:Go(0);break;
   case Keys.F5:Run(Play);break;
   case Keys.Up:SelectRow(selected-1);break;
   case Keys.Down:SelectRow(selected+1);break;
   case Keys.Left:case Keys.Right:
    int d=k==Keys.Left?-1:1;
    if(page==0)SelectRow(selected+d);else if(rows[selected].value.StartsWith("‹")||new[]{"Ativado","Desativado"}.Contains(rows[selected].value))Activate(d);break;
   case Keys.Enter:case Keys.Space:Activate(1);break;
  }
 }
 protected override void OnKeyDown(KeyEventArgs e){if(!e.Alt)Input(e.KeyCode);base.OnKeyDown(e);}
 Point Local(Point pos){return new Point(pos.X*1280/ClientSize.Width,pos.Y*720/ClientSize.Height);}
 protected override void OnMouseMove(MouseEventArgs e){
  if(drag){Location=new Point(Cursor.Position.X-anchor.X,Cursor.Position.Y-anchor.Y);return;}
  mouse=Local(e.Location);
  Hit h=hits.LastOrDefault(x=>x.r.Contains(mouse));
  Cursor=h==null?Cursors.Default:Cursors.Hand;
  if(h!=null&&h.index>=0&&binding==""&&selected!=h.index)SelectRow(h.index);
  Invalidate();
 }
 protected override void OnMouseLeave(EventArgs e){mouse=new Point(-1,-1);Invalidate();}
 Hit down;
 protected override void OnMouseDown(MouseEventArgs e){
  if(e.Button!=MouseButtons.Left)return;
  mouse=Local(e.Location);down=hits.LastOrDefault(x=>x.r.Contains(mouse));pressed=true;
  if(down==null&&mouse.Y<65){drag=true;anchor=e.Location;}Invalidate();
 }
 protected override void OnMouseUp(MouseEventArgs e){
  drag=pressed=false;var hit=down;down=null;
  if(hit!=null&&hit.r.Contains(Local(e.Location))){binding="";Run(hit.click);}Invalidate();
 }
 protected override void OnMouseWheel(MouseEventArgs e){if(binding=="")SelectRow(selected-Math.Sign(e.Delta));}
 bool Hot(Rectangle r,Action a,int i=-1){hits.Add(new Hit{r=r,click=a,index=i});return r.Contains(mouse);}
 void Fill(Color c,int x,int y,int w,int h){using(var b=new SolidBrush(c))g.FillRectangle(b,x,y,w,h);}
 void Slash(Color c,int x,int y,int w,int h,int tilt){
  using(var b=new SolidBrush(c))g.FillPolygon(b,new[]{new Point(x+tilt,y),new Point(x+w,y),new Point(x+w-tilt,y+h),new Point(x,y+h)});
 }
 void Line(Color c,int x,int y,int u,int v,int size=1){using(var pen=new Pen(c,size))g.DrawLine(pen,x,y,u,v);}
 void Label(string t,int x,int y,int w,int h,int size,Color c,bool bold=false,int align=0){
  using(var f=new Font(bold?headline:body,size,bold?FontStyle.Italic:FontStyle.Regular,GraphicsUnit.Pixel))
  using(var b=new SolidBrush(c))
  using(var sf=new StringFormat{LineAlignment=StringAlignment.Center,Alignment=(StringAlignment)align,FormatFlags=StringFormatFlags.NoWrap,Trimming=StringTrimming.EllipsisCharacter})
   g.DrawString(t??"",f,b,new RectangleF(x,y,w,h),sf);
 }
 void MarkTitle(string text,int x,int y,int w,int h,Color color){
  using(var path=new GraphicsPath())using(var brush=new SolidBrush(color)){
   path.AddString(text,headline,(int)FontStyle.Italic,150,Point.Empty,StringFormat.GenericTypographic);
   var r=path.GetBounds();
   using(var m=new Matrix(w/r.Width,0,0,h/r.Height,x-r.X*w/r.Width,y-r.Y*h/r.Height)){path.Transform(m);g.FillPath(brush,path);}
  }
 }
 void Symbol(int i,int x,int y,Color c){
  using(var pen=new Pen(c,2)){
   var state=g.Save();g.TranslateTransform(x,y);
   switch(i){
    case 0:g.DrawLines(pen,new[]{new Point(0,10),new Point(11,1),new Point(22,10),new Point(20,10),new Point(20,21),new Point(3,21),new Point(3,10),new Point(0,10)});break;
    case 1:g.DrawRectangle(pen,0,2,22,15);g.DrawLine(pen,11,17,11,21);g.DrawLine(pen,5,21,17,21);break;
    case 2:g.DrawPolygon(pen,new[]{new Point(13,0),new Point(3,13),new Point(10,13),new Point(8,23),new Point(20,8),new Point(12,8)});break;
    case 3:g.DrawArc(pen,5,-7,12,21,0,180);g.DrawLine(pen,4,3,18,3);g.DrawArc(pen,0,0,22,11,0,180);g.DrawLine(pen,11,14,11,20);g.DrawLine(pen,5,21,17,21);break;
    case 4:g.DrawPolygon(pen,new[]{new Point(0,6),new Point(11,1),new Point(22,6),new Point(11,11)});for(int j=11;j<18;j+=5){g.DrawLine(pen,0,j,11,j+5);g.DrawLine(pen,11,j+5,22,j);}break;
    case 5:g.DrawPolygon(pen,new[]{new Point(0,17),new Point(3,5),new Point(19,5),new Point(23,17),new Point(19,19),new Point(15,15),new Point(8,15),new Point(4,19)});g.DrawLine(pen,5,10,10,10);g.DrawLine(pen,7,8,7,12);g.DrawLine(pen,15,11,17,9);break;
    case 6:for(int j=4;j<=20;j+=7){g.DrawLine(pen,0,j,22,j);g.DrawLine(pen,j==11?15:6,j-3,j==11?15:6,j+3);}break;
   }g.Restore(state);
  }
 }
 void Home(){
  MarkTitle("UFC",64,151,278,121,white);
  MarkTitle("4",346,151,100,121,lime);
  MarkTitle("MONS",62,285,354,75,white);
  var file=new Rectangle(60,399,415,71);
  bool hover=Hot(file,()=>Browse(true),0);
  Fill(Color.FromArgb(229,19,20,33),60,399,415,71);
  Fill(selected==0?lime:Color.DimGray,60,468,415,2);
  Label(ready?"APLICATIVO DE INICIALIZAÇÃO":"INICIALIZAÇÃO",76,402,355,26,15,gray);
  Label(ValidExe()?Short(p.exe):"Selecionar aplicativo .exe",75,423,337,40,23,white);
  using(var pen=new Pen(hover?lime:white,2))g.DrawPolygon(pen,new[]{new Point(423,423),new Point(435,423),new Point(440,428),new Point(454,428),new Point(454,447),new Point(423,447)});
  bool over=Hot(new Rectangle(58,490,417,90),Play,1);
  Slash(Color.FromArgb(115,35,230),51,497,421,90,22);
  Slash(over&&pressed?Color.YellowGreen:over?white:lime,60,490,420,90,22);
  using(var b=new SolidBrush(ink))g.FillPolygon(b,new[]{new Point(154,517),new Point(181,535),new Point(154,553)});
  Label(running!=null?"EM JOGO":"JOGAR",197,487,245,90,51,ink,true);
  if(selected==1)Line(white,59,587,449,587,3);
 }
 void Panel(){
  Fill(Color.FromArgb(222,7,8,16),0,68,1280,570);
  Label(tabs[page].ToUpperInvariant(),57,79,680,78,55,white,true);
  Label((selected+1)+"   /   "+rows.Count,920,91,rows.Count>6?140:294,55,20,gray,false,2);
  if(rows.Count>6){
   for(int j=0;j<2;j++){
    int d=j==0?-1:1,x=1080+j*68;
    bool over=Hot(new Rectangle(x,94,60,50),()=>SelectRow(selected+d*6));
    Fill(over?lime:ink,x,94,60,50);
    Line(over?ink:white,x+20,119-d*5,x+30,119+d*5,2);
    Line(over?ink:white,x+30,119+d*5,x+40,119-d*5,2);
   }
  }
  for(int i=first;i<Math.Min(rows.Count,first+6);i++){
   int n=i,y=170+(i-first)*61;var row=rows[i];bool focus=selected==i;
   Hot(new Rectangle(60,y,1150,57),()=>{SelectRow(n);Activate(row.value.StartsWith("‹")&&mouse.X>=755&&mouse.X<958?-1:1);},i);
   Fill(focus?lime:Color.FromArgb(222,28,29,40),60,y,1150,57);
   Label(row.title,79,y,640,56,23,focus?ink:white);
   if(row.value.StartsWith("‹")){
    Label("‹",760,y,46,56,31,focus?ink:white,false,1);
    Label(row.value.Trim('‹','›',' '),808,y,326,56,21,focus?ink:gray,false,1);
    Label("›",1138,y,46,56,31,focus?ink:white,false,1);
   }else Label(row.value,727,y,458,56,21,focus?ink:gray,false,2);
  }
  if(rows.Count>6){Fill(ink,1218,170,4,362);Fill(lime,1218,170+362*first/rows.Count,4,362*6/rows.Count);}
  Label(binding!=""?"Pressione uma tecla para "+binding+" ou Esc para cancelar.":rows[selected].help,60,539,1150,46,20,white);
  if(note=="")Label(rows.Count>6?"Use as setas ou a roda do mouse para ver mais opções.":page==6?"Alterações salvas automaticamente.":"O jogo precisa ler o perfil do launcher para aplicar as preferências.",60,584,1140,40,17,gray);
 }
 void Draw(Graphics canvas,int width,int height){
  hits.Clear();g=canvas;g.ScaleTransform(width/1280f,height/720f);g.SmoothingMode=SmoothingMode.AntiAlias;g.TextRenderingHint=TextRenderingHint.AntiAliasGridFit;
  g.Clear(ink);g.DrawImage(arena,new Rectangle(0,66,1280,720));
  Fill(Color.FromArgb(255,8,8,16),0,0,1280,68);
  for(int i=0;i<3;i++)Slash(lime,56+i*13,22,17,24,8);
  Label("MONSCRISER",108,11,220,45,22,white,true);
  Symbol(5,859,22,pad<0?gray:white);
  Label(pad<0?"Teclado e mouse":"Controle "+(pad+1),890,9,200,48,18,gray);
  if(Hot(new Rectangle(1136,0,66,68),()=>WindowState=FormWindowState.Minimized))Fill(ink,1136,0,66,68);
  if(Hot(new Rectangle(1202,0,78,68),Close))Fill(Color.Firebrick,1202,0,78,68);
  Line(white,1161,36,1178,36,2);Line(white,1231,26,1247,42,2);Line(white,1247,26,1231,42,2);
  if(page==0){
   Home();
   if(note=="")Label(pad<0?"Tab   Trocar aba        Enter   Selecionar        F5   Jogar":"LB / RB   Trocar aba        A   Selecionar        Menu   Jogar",56,595,445,40,16,white);
  }else Panel();
  if(note!=""){Fill(ink,58,598,1160,38);Label(note,69,598,1130,38,18,white);}
  Fill(Color.FromArgb(12,12,15),0,638,1280,82);
  Line(Color.FromArgb(65,65,69),0,638,1280,638);
  for(int i=0;i<tabs.Length;i++){
   int n=i,x=28+i*175;
   bool hot=Hot(new Rectangle(x,640,175,80),()=>Go(n));
   if(i==page)Slash(lime,x-3,639,180,81,18);else if(hot)Fill(ink,x,640,175,80);
   Color c=i==page?ink:hot?white:gray;Symbol(i,x+24,668,c);
   Label(tabs[i],x+55,647,117,62,21,c);
  }
 }
 protected override void OnPaint(PaintEventArgs e){Draw(e.Graphics,ClientSize.Width,ClientSize.Height);}
 #if TEST
 public static void Test(string dir,string exe){
  data=dir;Directory.CreateDirectory(dir);
  using(var a=new Launcher()){
   a.Go(1);a.Input(Keys.Right);a.Go(5);a.SelectRow(2);a.Input(Keys.Enter);a.Input(Keys.K);
   if(a.p.keys["B"]!="J"||a.p.keys["A"]!="K")throw new Exception("keys");
   Directory.CreateDirectory(FileAt("mods\\Treino"));a.Go(4);a.SelectRow(2);a.Activate(1);
   File.WriteAllText(FileAt("cheats.json"),"[{\"id\":\"test\",\"name\":\"Treino\"}]");
   a.Go(2);a.Activate(1);
   File.WriteAllText(FileAt("trophies.json"),"[{\"id\":\"t\",\"name\":\"Oculto\",\"secret\":true}]");
   a.Go(3);if(a.rows[1].title!="Troféu secreto")throw new Exception("secret");
   a.Activate(1);if(a.rows[1].title!="Nenhum resultado")throw new Exception("filter");
   a.p.saves=FileAt("saves teste");Directory.CreateDirectory(a.p.saves);
   File.WriteAllText(FileAt("saves teste\\teste.txt"),"ok");a.Backup();
   ZipFile.ExtractToDirectory(Directory.GetFiles(FileAt("backups"),"*.zip").Single(),FileAt("restored"));
   if(File.ReadAllText(FileAt("restored\\teste.txt"))!="ok")throw new Exception("zip");
   a.p.exe=exe;a.p.minimize=false;a.p.game=a.p.saves;a.p.args="--play {game} {profile}";a.Play();
   if(!a.running.WaitForExit(5000)||a.running.ExitCode!=0)throw new Exception("launch");a.Tick();
  }
  using(var a=new Launcher()){
   if(a.p.screen!="Janela"||!a.p.mods.Contains("Treino")||!a.p.cheats.Contains("test")||a.p.keys["A"]!="K")throw new Exception("profile");
   a.p.exe=Application.ExecutablePath;if(a.ValidExe())throw new Exception("self");
   a.p.game=FileAt("missing");if(a.ValidGame())throw new Exception("missing");
  }
 }
#endif
 void Preview(){
  for(int n=0;n<tabs.Length;n++){
   Go(n);
   using(var bmp=new Bitmap(1280,720))using(var ctx=Graphics.FromImage(bmp)){
    Draw(ctx,1280,720);bmp.Save("page"+n+".png",System.Drawing.Imaging.ImageFormat.Png);
   }
  }
 }
}
