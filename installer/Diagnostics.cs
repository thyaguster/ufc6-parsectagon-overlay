// SPDX-License-Identifier: GPL-2.0-only
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Security.Cryptography;
using System.Reflection;
using System.Text;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;
namespace UFC6OverlaySetup {
 /* What setup did, kept for support reports: "I can't install" reports are otherwise missing the folder
    the person chose and what setup told them. One line per event, at most 256 KiB plus one older copy.
    Folders are written as their last two parts only, and every other path is redacted. */
 public static class SetupLog {
  internal static string PathOverride; // tests
  public static string FilePath{get{return PathOverride??Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"UFC 6 Parsectagon Overlay","setup.log");}}
  const long MaxBytes=256*1024;
  static readonly object Gate=new object();
  public static string Folder(string path){
   if(string.IsNullOrWhiteSpace(path))return "(none)";
   string[] parts=path.Trim().TrimEnd('\\','/').Split(new[]{'\\','/'},StringSplitOptions.RemoveEmptyEntries);
   return parts.Length<=2?"...\\"+parts.Last():"...\\"+parts[parts.Length-2]+"\\"+parts[parts.Length-1];
  }
  public static void Write(string message){
   try{
    lock(Gate){
     string file=FilePath;Directory.CreateDirectory(Path.GetDirectoryName(file));
     if(File.Exists(file)&&new FileInfo(file).Length>MaxBytes){string old=file+".old";if(File.Exists(old))File.Delete(old);File.Move(file,old);}
     string text=Diagnostics.Redact(message??"").Replace("\r\n","\n").Replace("\n","\r\n    ");
     File.AppendAllText(file,DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss")+"  "+text+"\r\n",new UTF8Encoding(false));
    }
   }catch{ /* A log must never stop setup. */ }
  }
 }
 public static class Diagnostics {
  public static readonly string[] Files={"UFC 6.exe","UFC 6 Parsec.exe","UFC 6 novo.exe","version.dll","libwinpthread-1.dll","winmm.dll","ufc6_pthread_original.dll","ufc6_menu_layer.dll","ufc6_menu_layer.json","ufc6_menu_restart.exe","ufc6_menu_icons.exe","ufc6_menu_config.exe"};
  static readonly string[] Logs={"ufc6-quit-menu.log","ufc6-quit-menu-vulkan.log"};
  const string DebugLogFile="ufc6-overlay-debug.log"; // Only present when someone turned it on.
  const int MaxLog=512*1024;
  static Dictionary<string,string> Expected(){using(var stream=Assembly.GetExecutingAssembly().GetManifestResourceStream("diagnostics-components.json")){if(stream==null)return new Dictionary<string,string>();using(var reader=new StreamReader(stream))return new JavaScriptSerializer().Deserialize<Dictionary<string,string>>(reader.ReadToEnd().TrimStart('\ufeff'));}}

  static bool Linked(string path){return (File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0;}
  public static string Folder(string path){
   path=Path.GetFullPath(path);
   if(!File.Exists(Path.Combine(path,"UFC 6.exe"))&&File.Exists(Path.Combine(path,"bin","UFC 6.exe")))path=Path.Combine(path,"bin");
   else if(!File.Exists(Path.Combine(path,"UFC 6.exe"))&&!File.Exists(Path.Combine(path,"UFC 6 novo.exe"))&&File.Exists(Path.Combine(path,"novo","UFC 6 novo.exe")))path=Path.Combine(path,"novo");
   if(!Directory.Exists(path)||Linked(path)||(!Portheon(path)&&!OverlayConfig.HasOverlay(path)&&!File.Exists(Path.Combine(path,"kyty_emulator.exe"))&&!File.Exists(Path.Combine(path,"southpaw.exe"))))throw new IOException("Choose PORTHEON's UFC6, bin, or novo game folder, or another emulator folder with the overlay in it.");
   return path;
  }
  static bool Portheon(string path){return File.Exists(Path.Combine(path,"UFC 6.exe"))||File.Exists(Path.Combine(path,"UFC 6 novo.exe"));}
  // Programs in another emulator's folder. Their names and hashes tell which fork it is.
  static string[] Programs(string folder){return Directory.GetFiles(folder,"*.exe").Select(Path.GetFileName).Where(n=>!n.StartsWith("ufc6_menu_",StringComparison.OrdinalIgnoreCase)).OrderBy(n=>n,StringComparer.OrdinalIgnoreCase).Take(12).ToArray();}
  public static string Redact(string value){
   value=Regex.Replace(value,@"(?i)\b[A-Z]:[\\/][^\r\n""<>|]*","[path]");
   value=Regex.Replace(value,@"\\\\[^\r\n""<>|]+","[network path]");
   return value;
  }
  static Dictionary<string,object> FileInfo(string folder,string name){
   var row=new Dictionary<string,object>{{"name",name}};string expected;Expected().TryGetValue(name,out expected);if(expected!=null)row["expectedSha256"]=expected;string path=Path.Combine(folder,name);
   try{
    if(Directory.Exists(path)){row["status"]="directory-conflict";return row;}
    if(!File.Exists(path)){row["status"]="missing";return row;}
    if(Linked(path)){row["status"]="linked-file-skipped";return row;}
    using(var file=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete)){
     row["bytes"]=file.Length;
     if(file.Length>64*1024*1024){row["status"]="too-large-skipped";return row;}
     using(var sha=SHA256.Create())row["sha256"]=BitConverter.ToString(sha.ComputeHash(file)).Replace("-","").ToLowerInvariant();
    }
    row["status"]="present";if(expected!=null)row["matchesReporterBuild"]=string.Equals((string)row["sha256"],expected,StringComparison.OrdinalIgnoreCase);
   }catch(Exception e){row["status"]="unavailable: "+e.GetType().Name;}
   return row;
  }
  static string Tail(string folder,string name){return TailFile(Path.Combine(folder,name));}
  static string TailFile(string path){
   if(!File.Exists(path))return "Log is missing.\n";
   if(Linked(path))return "Linked log was skipped.\n";
   try{
    using(var file=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete)){
     long length=file.Length;bool truncated=length>MaxLog;file.Position=Math.Max(0,length-MaxLog);
     byte[] data=new byte[(int)Math.Min(length,MaxLog)];int total=0,n;
     while(total<data.Length&&(n=file.Read(data,total,data.Length-total))>0)total+=n;
     string text=Encoding.UTF8.GetString(data,0,total);
     if(truncated){int newline=text.IndexOf('\n');if(newline>=0)text=text.Substring(newline+1);text="[Earlier log lines omitted; last 512 KiB only.]\n"+text;}
     return Redact(text);
    }
   }catch(Exception e){return "Log unavailable: "+e.GetType().Name+"\n";}
  }
  static List<object> Processes(string folder,int requestedPid,string[] names){
   var found=new List<object>();
   foreach(string name in names)foreach(var process in Process.GetProcessesByName(name))using(process){
    try{
     if(!string.Equals(Path.GetDirectoryName(process.MainModule.FileName),folder,StringComparison.OrdinalIgnoreCase))continue;
     var modules=new List<string>();
     try{foreach(ProcessModule module in process.Modules){string leaf=Path.GetFileName(module.FileName);if(Files.Contains(leaf,StringComparer.OrdinalIgnoreCase)||string.Equals(leaf,"vulkan-1.dll",StringComparison.OrdinalIgnoreCase))modules.Add(leaf);}}catch{modules.Add("Module inspection unavailable.");}
     found.Add(new{engine=name+".exe",pid=process.Id,requested=process.Id==requestedPid,modules=modules});
    }catch{ /* Do not report other users' or unrelated process details. */ }
   }
   return found;
  }
  static object LoaderMessages(string folder){
   var messages=new List<object>();string logs=Path.Combine(folder,"_Logs");
   try{
    if(!Directory.Exists(logs)||Linked(logs))return new{available=false,messages=messages};
    foreach(string path in Directory.GetFiles(logs,"*.log").OrderByDescending(File.GetLastWriteTimeUtc).Take(2)){
     if(Linked(path))continue;
     using(var file=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete)){
      const int limit=128*1024;byte[] head=new byte[(int)Math.Min(file.Length,limit)];int count=file.Read(head,0,head.Length);string text=Encoding.UTF8.GetString(head,0,count);
      if(file.Length>limit){file.Position=Math.Max(limit,file.Length-limit);byte[] tail=new byte[(int)(file.Length-file.Position)];count=file.Read(tail,0,tail.Length);text+="\n"+Encoding.UTF8.GetString(tail,0,count);}
      int added=0;foreach(string line in text.Split('\n')){
       if(!Regex.IsMatch(line,@"(?i)(vulkan.?loader|\[loader\].*(error|warn)|failed to (find|load).*layer|vk_layer_ufc6)"))continue;
       messages.Add(new{log=Path.GetFileName(path),text=Redact(line.Length>1024?line.Substring(0,1024):line)});if(++added>=32)break;
      }
     }
    }
    return new{available=true,messages=messages};
   }catch{return new{available=false,messages=messages};}
  }
  public static string Export(string folder,string destination,string version,string renderer="unknown",int pid=0){
   folder=Folder(folder);destination=Path.GetFullPath(destination);
   string leaf=Path.GetFileName(folder),root=(leaf.Equals("bin",StringComparison.OrdinalIgnoreCase)||leaf.Equals("novo",StringComparison.OrdinalIgnoreCase))?Directory.GetParent(folder).FullName:folder;
   string gameRoot=root.TrimEnd(Path.DirectorySeparatorChar)+Path.DirectorySeparatorChar;
   if(destination.Equals(root,StringComparison.OrdinalIgnoreCase)||destination.StartsWith(gameRoot,StringComparison.OrdinalIgnoreCase))throw new IOException("Save support reports outside the game folder.");
   if(renderer!="active"&&renderer!="inactive"&&renderer!="unknown")throw new ArgumentException("Invalid renderer state.");
   Directory.CreateDirectory(destination);
   if(Linked(destination))throw new IOException("Choose a real support-report folder.");
   var engines=new List<object>();var allLogs=new Dictionary<string,string>();var foundNames=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
   bool portheon=Portheon(folder);
   foreach(string name in portheon?new[]{"bin","novo"}:new[]{"other"}){
    string current=portheon?Path.Combine(root,name):folder,exe=name=="bin"?"UFC 6.exe":"UFC 6 novo.exe";
    if(portheon&&!File.Exists(Path.Combine(current,exe)))continue;
    string[] programs=portheon?new string[0]:Programs(current);
    var files=portheon?Files:programs.Concat(Files.Skip(3)).ToArray();
    var processes=portheon?new[]{"UFC 6","UFC 6 Parsec","UFC 6 novo"}:programs.Select(Path.GetFileNameWithoutExtension).ToArray();
    if(Linked(current))throw new IOException("A game engine folder is linked. Report was not created.");
    foundNames.Add(name);
    var logs=Logs.ToDictionary(n=>n,n=>Tail(current,n));
    if(File.Exists(Path.Combine(current,DebugLogFile)))logs.Add(DebugLogFile,Tail(current,DebugLogFile));
    foreach(var log in logs)allLogs.Add(name+"/"+log.Key,log.Value);
    string coreLog=logs[Logs[0]],vulkanLog=logs[Logs[1]];
    engines.Add(new{
     engine=name,files=files.Select(n=>FileInfo(current,n)).ToList(),processes=Processes(current,pid,processes),debugLog=logs.ContainsKey(DebugLogFile),vulkanLoaderEvidence=LoaderMessages(current),
     logEvidence=new{note="Logs can contain previous sessions; runtime snapshot is from the export request.",coreLoaded=coreLog.Contains("loaded inside engine process"),controllerHooks=coreLog.Contains("Controller hooks installed"),unrecognizedEngine=coreLog.Contains("Unrecognized engine"),layerAttached=vulkanLog.Contains("Vulkan menu layer attached"),swapchainReady=vulkanLog.Contains("Swapchain menu resources ready"),frameDrawn=vulkanLog.Contains("Menu drawn directly into")}
    });
   }
   if(engines.Count==0)throw new IOException("No UFC 6 engine folders were found.");
   bool setupLog=File.Exists(SetupLog.FilePath);
   if(setupLog)allLogs.Add("setup/setup.log",TailFile(SetupLog.FilePath));
   var report=new {
    format=2,createdUtc=DateTime.UtcNow.ToString("o"),reporterVersion=version,windows=Environment.OSVersion.VersionString,is64BitOS=Environment.Is64BitOperatingSystem,
    runtimeSnapshot=new{rendererAtExport=renderer,requestedProcessId=pid},
    engines=engines,setupLog=setupLog,missingEngines=portheon?new[]{"bin","novo"}.Where(name=>!foundNames.Contains(name)).ToArray():new string[0],
    privacy="Only component fingerprints, selected runtime/module information, bounded overlay logs (including the debug log when it was turned on), setup's own log and filtered Vulkan-loader messages. Paths are redacted. No saves, screenshots, launcher arguments, account names or game content are collected."
   };
   string token=DateTime.UtcNow.ToString("yyyyMMdd-HHmmss")+"-"+Guid.NewGuid().ToString("N").Substring(0,8);
   string output=Path.Combine(destination,"UFC6-support-"+token+".zip"),temp=output+".partial";
   try{
    using(var file=new FileStream(temp,FileMode.CreateNew,FileAccess.ReadWrite,FileShare.None)){
     using(var archive=new ZipArchive(file,ZipArchiveMode.Create,true)){
      Write(archive,"report.json",new JavaScriptSerializer().Serialize(report));
      Write(archive,"README.txt","UFC 6 Parsectagon Overlay support report\r\nReview this ZIP before sharing it. No files were uploaded.\r\nLog evidence may include old sessions; compare timestamps/build lines with the runtime snapshot.\r\n");
      foreach(var log in allLogs)Write(archive,"logs/"+log.Key,log.Value);
     }
     file.Flush(true);
    }
    using(var archive=ZipFile.OpenRead(temp)){
     if(archive.Entries.Count!=2+allLogs.Count)throw new IOException("Support report verification failed.");
     foreach(var entry in archive.Entries)using(var stream=entry.Open()){byte[] buffer=new byte[8192];while(stream.Read(buffer,0,buffer.Length)>0){} }
    }
    File.Move(temp,output);return output;
   }finally{if(File.Exists(temp))File.Delete(temp);}
  }
  static void Write(ZipArchive archive,string name,string value){using(var stream=archive.CreateEntry(name,CompressionLevel.Optimal).Open())using(var writer=new StreamWriter(stream,new UTF8Encoding(false)))writer.Write(value);}
 }
}
