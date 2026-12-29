using System;
using System.IO;
using System.Windows.Forms;
class Test {
 [STAThread] public static int Main(string[] args){
  if(args.Length>0){
   string dir=Environment.GetEnvironmentVariable("UFC4MONS_DATA");
   return args.Length==3 && args[1]==Path.Combine(dir,"saves teste") && args[2]==Path.Combine(dir,"profile.json") && args[0]=="--play" && File.Exists(Environment.GetEnvironmentVariable("UFC4MONS_PROFILE")) &&
    Environment.GetEnvironmentVariable("UFC4MONS_GAME")==Path.Combine(dir,"saves teste")?0:1;
  }
  Launcher.Test(Path.Combine(Path.GetTempPath(),"mons-"+Guid.NewGuid()),Application.ExecutablePath.Replace("Test.exe","Dummy.exe"));
  Console.WriteLine("OK: profile, keys, mods, cheats, trophies, ZIP, process, paths");
  return 0;
 }
}


