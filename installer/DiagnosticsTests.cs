// SPDX-License-Identifier: GPL-2.0-only
using System;using System.IO;using System.IO.Compression;using System.Linq;using System.Text;
namespace UFC6OverlaySetup {
 public static class DiagnosticsTests {
  static void Require(bool condition,string message){if(!condition)throw new Exception(message);}
  public static string Run(){
   string root=Path.Combine(Path.GetTempPath(),"UFC6 support tests "+Guid.NewGuid().ToString("N"));Directory.CreateDirectory(root);
   string savedLog=SetupLog.PathOverride;SetupLog.PathOverride=Path.Combine(root,"setup-log","setup.log");
   try{
    string game=Path.Combine(root,"game"),bin=Path.Combine(game,"bin"),destination=Path.Combine(root,"reports");Directory.CreateDirectory(bin);
    File.WriteAllText(Path.Combine(bin,"UFC 6.exe"),"fixture engine");File.WriteAllText(Path.Combine(bin,"version.dll"),"fixture core");
    File.WriteAllText(Path.Combine(bin,"ufc6-quit-menu.log"),"UFC6 quit menu loaded inside engine process.\nController hooks installed.\nPrivate path C:\\Users\\PrivateName\\Game\\bin\n");
    Directory.CreateDirectory(Path.Combine(bin,"_SaveData"));File.WriteAllText(Path.Combine(bin,"_SaveData","secret-save"),"must never be included");
    File.WriteAllText(Path.Combine(bin,"ufc6-quit-menu.ini"),"LaunchArgs=private-launch-argument");
    Directory.CreateDirectory(Path.Combine(bin,"_Logs"));File.WriteAllText(Path.Combine(bin,"_Logs","test.log"),"[Vulkan Loader] ERROR: could not load layer C:\\Users\\PrivateName\\layer.dll\nUnrelated private-game-content\n");
    string one=Diagnostics.Export(game,destination,"test","inactive",123),two=Diagnostics.Export(bin,destination,"test");
    Require(one!=two&&File.Exists(one)&&File.Exists(two),"Repeated reports must keep older archives.");
    using(var zip=ZipFile.OpenRead(one)){
     Require(zip.Entries.Count==4&&zip.GetEntry("logs/bin/ufc6-quit-menu.log")!=null,"Report must contain only its manifest, README and the bin logs when novo is absent.");
     string all="";foreach(var e in zip.Entries)using(var reader=new StreamReader(e.Open()))all+=reader.ReadToEnd();
     Require(!all.Contains("PrivateName")&&!all.Contains("secret-save")&&!all.Contains("private-launch-argument")&&!all.Contains("private-game-content"),"Report must exclude private paths, save contents and launch arguments.");
     Require(all.Contains("inactive")&&all.Contains("controllerHooks")&&all.Contains("Log is missing.")&&all.Contains("sha256"),"Report must explain runtime, hashes and missing log state.");
     Require(all.Contains("vulkanLoaderEvidence")&&all.Contains("could not load layer"),"Normal reports must include filtered loader failures.");
     Require(!all.Contains(root),"Report must omit absolute game paths.");
    }
    File.WriteAllText(Path.Combine(bin,"ufc6-quit-menu-vulkan.log"),new string('x',600*1024)+"\nMenu drawn directly into a presented game frame.\n");
    string bounded=Diagnostics.Export(bin,destination,"test","active");
    using(var zip=ZipFile.OpenRead(bounded))Require(zip.GetEntry("logs/bin/ufc6-quit-menu-vulkan.log").Length<513*1024,"Diagnostic logs must be bounded.");
    string novo=Path.Combine(game,"novo");Directory.CreateDirectory(novo);
    File.WriteAllText(Path.Combine(novo,"UFC 6 novo.exe"),"fixture pro engine");
    File.WriteAllText(Path.Combine(novo,"ufc6-quit-menu.log"),"PS5 Pro overlay log marker");
    File.WriteAllText(Path.Combine(novo,"ufc6-quit-menu-vulkan.log"),"PS5 Pro Vulkan log marker");
    string both=Diagnostics.Export(novo,destination,"test");
    using(var zip=ZipFile.OpenRead(both)){
     Require(zip.Entries.Count==6,"A report with both engines must include both pairs of bounded logs.");
     Require(zip.GetEntry("logs/bin/ufc6-quit-menu.log")!=null&&zip.GetEntry("logs/novo/ufc6-quit-menu.log")!=null,"Both engines need distinct log paths.");
     using(var reader=new StreamReader(zip.GetEntry("report.json").Open())){string json=reader.ReadToEnd();Require(json.Contains("\"engine\":\"bin\"")&&json.Contains("\"engine\":\"novo\"")&&json.Contains("\"missingEngines\":[]"),"Both engine snapshots must be present regardless of selected folder.");}
    }
    string other=Path.Combine(root,"other fork");Directory.CreateDirectory(other);
    bool unrelated=false;try{Diagnostics.Export(other,destination,"test");}catch(IOException){unrelated=true;}
    Require(unrelated,"A folder without a game or the overlay must be refused.");
    foreach(string name in new[]{"newfork.exe","version.dll","ufc6_menu_layer.dll","ufc6_menu_config.exe"})File.WriteAllText(Path.Combine(other,name),"fixture "+name);
    File.WriteAllText(Path.Combine(other,"ufc6-quit-menu.log"),"Unrecognized engine: program=newfork.exe\n");
    File.WriteAllText(Path.Combine(other,"ufc6-overlay-debug.log"),"debug marker D:\\PrivateName\\newfork.exe\n");
    using(var zip=ZipFile.OpenRead(Diagnostics.Export(other,destination,"test"))){
     Require(zip.Entries.Count==5&&zip.GetEntry("logs/other/ufc6-overlay-debug.log")!=null,"Another emulator's report must include its debug log.");
     string all="";foreach(var e in zip.Entries)using(var reader=new StreamReader(e.Open()))all+=reader.ReadToEnd();
     Require(all.Contains("\"name\":\"newfork.exe\"")&&all.Contains("\"unrecognizedEngine\":true")&&all.Contains("debug marker")&&!all.Contains("PrivateName"),"The report must name the unknown engine without private paths.");
    }
    bool rootRejected=false;try{Diagnostics.Export(bin,game,"test");}catch(IOException){rootRejected=true;}
    Require(rootRejected,"Reports must not be written at the game root.");
    bool rejected=false;try{Diagnostics.Export(bin,Path.Combine(bin,"_SaveData","reports"),"test");}catch(IOException){rejected=true;}
    Require(rejected&&!Directory.Exists(Path.Combine(bin,"_SaveData","reports")),"Reports must not be written inside game or save folders.");
    Require(!Directory.GetFiles(destination,"*.partial").Any(),"Completed reports must leave no partial file.");
    Require(Diagnostics.Redact(@"failure at \\PrivateServer\PrivateShare\file").Contains("[network path]"),"Network paths must be redacted.");
    Require(SetupLog.Folder(@"C:\Users\PrivateName\Games\UFC6\bin")==@"...\UFC6\bin"&&SetupLog.Folder("")=="(none)","Setup log folders must keep only their last two parts.");
    int before;using(var zip=ZipFile.OpenRead(Diagnostics.Export(bin,destination,"test")))before=zip.Entries.Count;
    SetupLog.Write("Install finished.\nError at C:\\Users\\PrivateName\\setup.tmp");
    using(var zip=ZipFile.OpenRead(Diagnostics.Export(bin,destination,"test"))){
     var entry=zip.GetEntry("logs/setup/setup.log");Require(zip.Entries.Count==before+1&&entry!=null,"Reports must include setup's log when it exists.");
     using(var reader=new StreamReader(entry.Open())){string text=reader.ReadToEnd();Require(text.Contains("Install finished.")&&!text.Contains("PrivateName"),"Setup's log must be included with paths redacted.");}
     using(var reader=new StreamReader(zip.GetEntry("report.json").Open()))Require(reader.ReadToEnd().Contains("\"setupLog\":true"),"The report must say that setup's log is included.");
    }
    File.WriteAllText(SetupLog.PathOverride,new string('x',300*1024));SetupLog.Write("after rotation");
    Require(File.Exists(SetupLog.PathOverride+".old")&&new FileInfo(SetupLog.PathOverride).Length<1024,"Setup's log must rotate past its size cap.");
    return "PASS: both-engine and unknown-fork diagnostics, debug log, distinct bounded logs, allowlist, path redaction, missing logs/components, distinct verified archives, setup log inclusion, redaction and rotation, save/argument exclusion and game-folder write rejection.";
   }finally{SetupLog.PathOverride=savedLog;if(!Path.GetFullPath(root).StartsWith(Path.GetFullPath(Path.GetTempPath()),StringComparison.OrdinalIgnoreCase))throw new IOException("Unsafe fixture path.");Directory.Delete(root,true);}
  }
 }
}
