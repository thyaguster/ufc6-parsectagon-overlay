// SPDX-License-Identifier: GPL-2.0-only
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;

namespace UFC6OverlaySetup {
    public static class SelfTests {
        static void Assert(bool condition,string message) { if (!condition) throw new Exception(message); }
        static byte[] Bytes(string text) { return Encoding.UTF8.GetBytes(text); }
        static void Word(byte[] data,int offset,ushort value){Array.Copy(BitConverter.GetBytes(value),0,data,offset,2);}
        static void Dword(byte[] data,int offset,uint value){Array.Copy(BitConverter.GetBytes(value),0,data,offset,4);}
        static void Pattern(byte[] data,int offset,byte[] value){Array.Copy(value,0,data,offset,value.Length);}
        static byte[] CompatibleEngine(string kind){
            var data=new byte[0x5000];data[0]=(byte)'M';data[1]=(byte)'Z';Dword(data,0x3c,0x80);Dword(data,0x80,0x4550);
            Word(data,0x84,0x8664);Word(data,0x86,1);Word(data,0x94,0xf0);Word(data,0x98,0x20b);
            bool fresh=kind=="new";Dword(data,0x88,fresh?0x6af93830u:0x6adf7fd0u);
            Dword(data,0x98+56,fresh?0x3c26000u:kind=="parsec"?0x3c05000u:0x3c03000u);
            Pattern(data,0x188,Bytes(".text"));Dword(data,0x188+8,0x4000);Dword(data,0x188+12,fresh?0x1000u:0x126e000u);
            Dword(data,0x188+16,0x4000);Dword(data,0x188+20,0x400);Dword(data,0x188+36,0x60000020);
            if(fresh){Pattern(data,0x1080,new byte[]{0x55,0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x20,0x48,0x8d,0x6c,0x24,0x20});
                Pattern(data,0x1400,new byte[]{0x55,0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xec,0xc8,0,0,0});
                Pattern(data,0x1590,new byte[]{0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xec,0xc8,0,0,0});}
            else if(kind=="parsec"){Pattern(data,0x1360,new byte[]{0xe9,0xb0,0x41,0x99,0x02});Pattern(data,0x1440,new byte[]{0xe9,0x56,0x40,0x99,0x02});Pattern(data,0x1670,new byte[]{0xe9,0x17,0x3e,0x99,0x02});}
            else {Pattern(data,0x1360,new byte[]{0x55,0x56,0x57,0x48,0x83,0xec,0x30,0x48,0x8d,0x6c,0x24,0x30,0x48,0xc7,0x45,0xf8,0xfe,0xff,0xff,0xff});
                Pattern(data,0x1440,new byte[]{0x55,0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xec,0xd0,0,0,0,0x48,0x8d,0xac,0x24,0x80,0,0,0});
                Pattern(data,0x1670,new byte[]{0x55,0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xec,0xd0,0,0,0,0x48,0x8d,0xac,0x24,0x80,0,0,0});}
            return data;
        }
        static void Reject(Action action,string message) { bool rejected = false; try { action(); } catch (IOException) { rejected = true; } catch (InvalidDataException) { rejected = true; } Assert(rejected,message); }
        public static void Run(string report) {
            string root = Path.Combine(Path.GetTempPath(),"UFC6 setup tests " + Guid.NewGuid().ToString("N"));
            Directory.CreateDirectory(root);
            var passed = new List<string>();
            Assert(CommunityLinks.ParseDiscord("{\"discord\": \"https://discord.gg/PMCsRUtJSA\"}") == "https://discord.gg/PMCsRUtJSA","links.json invite must be read.");
            Assert(CommunityLinks.ParseDiscord("{\"discord\": \"https://evil.example/x\"}") == null && CommunityLinks.ParseDiscord("not json") == null &&
                   CommunityLinks.ParseDiscord("{\"discord\": \"https://discord.gg/a?b\"}") == null,"Only Discord invite links may be opened.");
            Assert(CommunityLinks.ValidInvite(CommunityLinks.DiscordFallback),"The built-in Discord invite must be valid.");
            {
                string engineRoot = Path.Combine(Path.GetTempPath(),"UFC6 engine report test " + Guid.NewGuid().ToString("N")); Directory.CreateDirectory(engineRoot);
                try {
                    string exe = Path.Combine(engineRoot,"UFC 6 novo.exe"); File.WriteAllText(exe,"fixture engine");
                    var engine = EngineReports.Describe(exe);
                    Assert(engine != null && engine.Program == "UFC 6 novo.exe" && engine.Sha256.Length == 64 && engine.Bytes == 14,"An unknown engine must be described by name, size and SHA-256.");
                    string body = EngineReports.Body(engine,"0.9.104");
                    Assert(body.Contains("\"source\":\"setup\"") && body.Contains(engine.Sha256) && !body.Contains(engineRoot.Replace("\\","\\\\")) && !body.Contains("Temp"),"Engine reports must not contain folders.");
                    string url = EngineReports.IssueUrl(new[]{engine},"0.9.104");
                    Assert(url.StartsWith(EngineReports.IssuesUrl + "?title=Unrecognized%20engine%3A%20UFC%206%20novo.exe&body=") && url.Contains(engine.Sha256) && !url.Contains("Temp"),"The GitHub report must be filled in without folders.");
                    EngineReports.ListOverride = Path.Combine(engineRoot,"sent.txt");
                    Assert(!EngineReports.AlreadySent(engine.Sha256),"A new engine is not in the sent list.");
                    EngineReports.Remember(engine.Sha256);
                    Assert(EngineReports.AlreadySent(engine.Sha256.ToUpperInvariant()),"A sent engine is remembered.");
                    Assert(EngineReports.Send(new[]{engine},"0.9.104",false).Contains("turned off"),"EngineReports=0 must stop sending.");
                    Assert(EngineReports.Enabled(engineRoot),"Engine reports are on without a settings file.");
                    File.WriteAllText(Path.Combine(engineRoot,"ufc6-quit-menu.ini"),"[Other]\r\nEngineReports=0\r\n[Menu]\r\nEngineReports = 0\r\n");
                    Assert(!EngineReports.Enabled(engineRoot),"EngineReports=0 under [Menu] turns reports off.");
                } finally { EngineReports.ListOverride = null; Directory.Delete(engineRoot,true); }
            }
            passed.Add("Discord invite comes from links.json, only Discord invites are accepted, and the fallback is valid.");
            try {
                string folder = Path.Combine(root,"game with spaces","bin"); Directory.CreateDirectory(folder);
                string engine = Path.Combine(folder,"UFC 6.exe"); File.WriteAllBytes(engine,Bytes("fixture engine"));
                var payload = new Dictionary<string,byte[]> { {"ufc6_menu_layer.dll",Bytes("new layer")}, {"ufc6_menu_layer.json",Bytes("new manifest")}, {"ufc6_menu_restart.exe",Bytes("new helper")}, {"ufc6_menu_config.exe",Bytes("config helper fixture")}, {"version.dll",Bytes("new core")} };
                var release = new Release { version = "fixture", engine_sha256 = Manager.HashFile(engine), dll_sha256 = Manager.Hash(payload["version.dll"]), previous_dll_sha256 = new [] {Manager.Hash(Bytes("old core"))}, companion_files = payload.Where(p => p.Key != "version.dll").ToDictionary(p => p.Key,p => Manager.Hash(p.Value)), previous_companion_sha256 = new Dictionary<string,string[]> { {"ufc6_menu_layer.dll",new [] {Manager.Hash(Bytes("old layer"))}} } };
                var manager = new Manager(release,payload);
                Assert(Manager.Normalize(Directory.GetParent(folder).FullName) == folder,"Game root must resolve to bin.");
                Assert(manager.Inspect(folder).Supported,"Fixture engine must be supported.");
                string parsec=Path.Combine(folder,"UFC 6 Parsec.exe");File.WriteAllBytes(parsec,Bytes("verified parsec fixture"));
                release.parsec_engine_sha256=Manager.HashFile(parsec);manager=new Manager(release,payload);
                Assert(manager.Inspect(folder).ParsecStatus.StartsWith("Verified"),"Parsec engine must be recognized in the same folder.");
                passed.Add("PASS: one shared install recognizes both normal and verified Parsec engines; no separate payload or steps.");
                foreach(string kind in new[]{"original","parsec","new"}){
                    string file=Path.Combine(root,"compatible-"+kind+".exe");byte[] compatible=CompatibleEngine(kind);File.WriteAllBytes(file,compatible);
                    string label=kind=="original"?"UFC 6.exe":kind=="parsec"?"UFC 6 Parsec.exe":"UFC 6 novo.exe";
                    Assert(EngineCompatibility.Matches(file,label),"Unchanged controller routines must survive a changed file hash: "+kind);
                    compatible[kind=="new"?0x1590:kind=="parsec"?0x1670:0x1440]=0;
                    File.WriteAllBytes(file,compatible);
                    Assert(!EngineCompatibility.Matches(file,label),"Changed controller callback must be rejected: "+kind);
                }
                {
                    /* PORTHEON 7.5 moved "disconnect" from 0x380 to 0x3b0 bytes before "button". */
                    string file=Path.Combine(root,"compatible-new-7.5.exe");byte[] moved=CompatibleEngine("new");
                    Array.Copy(moved,0x1080,moved,0x1050,15);Array.Clear(moved,0x1080,15);
                    File.WriteAllBytes(file,moved);
                    Assert(EngineCompatibility.Matches(file,"UFC 6 novo.exe"),"A PS5 Pro engine whose disconnect function moved must still be recognized.");
                    Array.Copy(moved,0x1050,moved,0x1200,15);File.WriteAllBytes(file,moved);
                    Assert(!EngineCompatibility.Matches(file,"UFC 6 novo.exe"),"Two candidate disconnect functions must be rejected.");
                }
                passed.Add("PASS: compatible updated engine hashes are accepted by exact callback signatures; modified callbacks are rejected.");

                string novo=Path.Combine(Directory.GetParent(folder).FullName,"novo");Directory.CreateDirectory(novo);
                string newExe=Path.Combine(novo,"UFC 6 novo.exe");File.WriteAllBytes(newExe,Bytes("verified PS5 Pro engine"));
                var newPayload=new Dictionary<string,byte[]> {{"winmm.dll",Bytes("new timing bridge")},{"ufc6_menu_layer.dll",Bytes("new layer")},{"ufc6_menu_layer.json",Bytes("new manifest")},{"ufc6_menu_restart.exe",Bytes("new helper")},{"version.dll",Bytes("new core")}};
                var newRelease=new Release {version="fixture",engine_sha256=Manager.HashFile(newExe),dll_sha256=Manager.Hash(newPayload["version.dll"]),previous_dll_sha256=new[]{Manager.Hash(Bytes("probe core"))},companion_files=newPayload.Where(p=>p.Key!="version.dll").ToDictionary(p=>p.Key,p=>Manager.Hash(p.Value)),previous_companion_sha256=new Dictionary<string,string[]>{{"ufc6_menu_layer.dll",new[]{Manager.Hash(Bytes("probe layer"))}}}};
                manager.NewEngine=new Manager(newRelease,newPayload,"UFC 6 novo.exe","PORTHEON PS5 Pro / DLSS");
                Assert(Manager.Normalize(novo)==novo&&manager.Inspect(novo).Supported,"New engine folder must be selectable and recognized.");
                string newSettings=Path.Combine(novo,"ufc6-quit-menu.ini");File.WriteAllText(newSettings,"[Menu]\nUIScale=125\n");
                File.WriteAllBytes(Path.Combine(novo,"version.dll"),Bytes("probe core"));File.WriteAllBytes(Path.Combine(novo,"ufc6_menu_layer.dll"),Bytes("probe layer"));
                for(int fail=0;fail<manager.NewEngine.Order.Count;++fail){int point=fail;manager.NewEngine.BeforeCommit=count=>{if(count==point)throw new IOException("Injected new-engine commit failure");};Reject(()=>manager.Apply(novo,false),"New-engine rollback must reject every commit failure");Assert(File.ReadAllText(Path.Combine(novo,"version.dll"))=="probe core"&&File.ReadAllText(Path.Combine(novo,"ufc6_menu_layer.dll"))=="probe layer","New-engine rollback must restore the probe files");}
                manager.NewEngine.BeforeCommit=null;manager.Apply(novo,false);
                Assert(manager.Inspect(novo).Current==manager.NewEngine.Order.Count&&File.ReadAllText(newSettings).Contains("UIScale=125"),"New-engine upgrade must install all files and keep settings.");
                manager.Apply(novo,true);Assert(manager.Inspect(novo).Installed==0&&File.ReadAllText(newSettings).Contains("UIScale=125"),"New-engine removal must preserve settings.");
                File.WriteAllBytes(Path.Combine(novo,"winmm.dll"),Bytes("foreign bridge"));Reject(()=>manager.Apply(novo,false),"Foreign timing bridge must be preserved");File.Delete(Path.Combine(novo,"winmm.dll"));
                passed.Add("PASS: verified PS5 Pro / DLSS folder, reversible probe upgrade, every commit rollback, settings preservation, removal and foreign-bridge rejection.");

                string ini = Path.Combine(folder,"ufc6-quit-menu.ini"), screenshot = Path.Combine(folder,"existing-screenshot.png");
                File.WriteAllText(ini,"[Menu]\nUIScale=175\nAutoLaunchAfterRestart=0\nGuideButtonOpensMenu=0\n"); File.WriteAllBytes(screenshot,Bytes("existing image"));
                string settings = File.ReadAllText(ini);
                File.WriteAllBytes(Path.Combine(folder,"ufc6_menu_update.exe"),Bytes("legacy updater"));
                manager.Apply(folder,false);
                Assert(!File.Exists(Path.Combine(folder,"ufc6_menu_update.exe")),"Legacy ufc6_menu_update.exe must be removed when upgrading."); Assert(manager.Inspect(folder).Current == manager.Order.Count,"Installation must match every release hash.");
                File.WriteAllBytes(Path.Combine(folder,"ufc6_menu_update.exe"),Bytes("legacy updater"));
                manager.Apply(folder,false);
                Assert(!File.Exists(Path.Combine(folder,"ufc6_menu_update.exe")),"Legacy ufc6_menu_update.exe must be removed when upgrading."); Assert(!Directory.GetFiles(folder,"*.bak").Any(),"Idempotent install must not create backups.");
                manager.Apply(folder,true); Assert(manager.Inspect(folder).Installed == 0,"Remove must uninstall all managed files.");
                Assert(File.ReadAllText(ini) == settings && File.ReadAllText(screenshot) == "existing image","User data must survive install and removal.");
                passed.Add("PASS: root/bin selection, spaced paths, install/remove, idempotence, settings and screenshot preservation.");
                {
                    var made = new List<string>();
                    Func<string,int,string> backup = (name,days) => { string path = Path.Combine(folder,name); File.WriteAllBytes(path,Bytes(name)); File.SetLastWriteTimeUtc(path,DateTime.UtcNow.AddDays(-days)); made.Add(path); return path; };
                    string newest = backup("ufc6-quit-menu.previous-version.dll-0000000000000001-a.bak",1), second = backup("ufc6-quit-menu.repaired-version.dll-0000000000000002-b.bak",2);
                    string third = backup("ufc6-quit-menu.previous-version.dll-0000000000000003-c.bak",3), legacy = backup("ufc6-quit-menu.previous-version-0000000000000004.dll",4);
                    string keptBundled = backup("ufc6-quit-menu.bundled-version.dll-0000000000000005-d.bak",9), otherFile = backup("ufc6-quit-menu.previous-ufc6_menu_layer.dll-0000000000000006-e.bak",9);
                    string manual = backup("version.dll.before-manual-test",9);
                    string retired = backup("ufc6-quit-menu.previous-ufc6_menu_update.exe-0000000000000007-f.bak",1), retiredLegacy = backup("ufc6-quit-menu.previous-ufc6_menu_update-0000000000000008.exe",1);
                    manager.Apply(folder,false);
                    Assert(File.Exists(newest) && File.Exists(second) && !File.Exists(third) && !File.Exists(legacy),"Only the newest backups of a file must be kept, old-style names included.");
                    Assert(File.Exists(keptBundled) && File.Exists(otherFile) && File.Exists(manual),"Kyty release backups, other files' backups and unrelated files must stay.");
                    Assert(!File.Exists(retired) && !File.Exists(retiredLegacy),"Backups of retired files must all be removed.");
                    manager.Apply(folder,true);
                    foreach (string path in made) if (File.Exists(path)) File.Delete(path);
                    passed.Add("PASS: updates keep the newest " + Manager.KeptBackups + " backups of each file and none of retired files; Kyty release backups and unrelated files stay.");
                }
                File.WriteAllBytes(engine,Bytes("unsupported engine"));
                Reject(() => manager.Apply(folder,false),"Unsupported engine must be rejected.");
                Assert(!File.Exists(Path.Combine(folder,"version.dll")),"Unsupported engine must not install a core.");
                File.WriteAllBytes(engine,Bytes("fixture engine"));
                foreach (string name in manager.Order) {
                    string target = Path.Combine(folder,name); File.WriteAllBytes(target,Bytes("unrelated mod"));
                    Reject(() => manager.Apply(folder,false),"Unknown mod must block installation.");
                    Reject(() => manager.Apply(folder,true),"Unknown mod must block removal.");
                    Assert(File.ReadAllText(target) == "unrelated mod","Unknown mod must be preserved."); File.Delete(target);
                }
                passed.Add("PASS: unsupported engine and unknown files rejected before any change.");
                string core = Path.Combine(folder,"version.dll"), layer = Path.Combine(folder,"ufc6_menu_layer.dll");
                File.WriteAllBytes(core,Bytes("old core")); File.WriteAllBytes(layer,Bytes("old layer"));
                for (int fail = 0; fail < manager.Order.Count; ++fail) {
                    int point = fail;
                    manager.BeforeCommit = count => { if (count == point) throw new IOException("Injected commit failure"); };
                    Reject(() => manager.Apply(folder,false),"Injected failure must propagate.");
                    Assert(File.ReadAllText(core) == "old core" && File.ReadAllText(layer) == "old layer","Rollback must restore recognized old versions.");
                    Assert(!Directory.GetFiles(folder,"*.tmp").Any() && !Directory.GetFiles(folder,"*.bak").Any(),"Rollback must clean temporary files and restore backups.");
                }
                manager.BeforeCommit = null; manager.Apply(folder,false);
                Assert(Directory.GetFiles(folder,"*.bak").Length == 2,"Upgrade must keep original core and layer backups.");
                Assert(manager.Inspect(folder).Current == manager.Order.Count,"Upgrade must finish with all current binaries.");
                passed.Add("PASS: every install commit failure rolls back; recognized upgrades keep backups; core commits last.");
                for (int fail = 0; fail < manager.Order.Count; ++fail) {
                    int point = fail;
                    manager.BeforeCommit = count => { if (count == point) throw new IOException("Injected removal failure"); };
                    Reject(() => manager.Apply(folder,true),"Removal failure must propagate.");
                    Assert(manager.Inspect(folder).Current == manager.Order.Count,"Removal rollback must restore all installed files.");
                }
                manager.BeforeCommit = null; manager.Apply(folder,true);
                passed.Add("PASS: every removal commit failure restores all installed files.");
                manager.BeforeCommit = count => { if (count == 0) File.WriteAllBytes(layer,Bytes("concurrent mod")); };
                Reject(() => manager.Apply(folder,false),"Concurrent file change must block replacement.");
                Assert(File.ReadAllText(layer) == "concurrent mod" && !File.Exists(core),"Concurrent changes must not be overwritten.");
                manager.BeforeCommit = null; File.Delete(layer);
                Directory.CreateDirectory(layer); Reject(() => manager.Apply(folder,false),"Directory conflicts must be rejected."); Directory.Delete(layer);
                var bad = new Dictionary<string,byte[]>(payload); bad["version.dll"] = Bytes("corrupt payload");
                Reject(() => new Manager(release,bad),"Corrupt embedded payload must be rejected.");
                Assert(File.ReadAllText(ini) == settings && File.ReadAllText(screenshot) == "existing image","All safeguards must preserve user data.");
                passed.Add("PASS: concurrent writes, directory conflicts and corrupt bundled payloads are rejected.");
                string runtime = Path.Combine(folder,"libwinpthread-1.dll"), originalCopy = Path.Combine(folder,"ufc6_pthread_original.dll");
                byte[] original = Bytes("user supplied original threading runtime");
                File.WriteAllBytes(runtime,original);
                payload["libwinpthread-1.dll"] = Bytes("startup bridge fixture");
                release.companion_files.Add("libwinpthread-1.dll",Manager.Hash(payload["libwinpthread-1.dll"]));
                release.runtime_bridge = new RuntimeBridge { target = "libwinpthread-1.dll", original_name = "ufc6_pthread_original.dll", original_sha256 = Manager.Hash(original) };
                var runtimeManager = new Manager(release,payload);
                for (int fail = 0; fail < runtimeManager.Order.Count; ++fail) {
                    int point = fail;
                    runtimeManager.BeforeCommit = count => { if (count == point) throw new IOException("Injected bridge install failure"); };
                    Reject(() => runtimeManager.Apply(folder,false),"Every bridge install failure must propagate.");
                    Assert(File.ReadAllBytes(runtime).SequenceEqual(original) && !File.Exists(originalCopy),"Failed bridge installation must preserve the original runtime.");
                    Assert(runtimeManager.Inspect(folder).Installed == 0,"Failed bridge installation must not leave a partial overlay.");
                }
                runtimeManager.BeforeCommit = null; runtimeManager.Apply(folder,false);
                Assert(File.ReadAllBytes(originalCopy).SequenceEqual(original),"Original runtime must be preserved byte-for-byte.");
                Assert(File.ReadAllBytes(runtime).SequenceEqual(payload["libwinpthread-1.dll"]),"Bridge must replace only the verified runtime.");
                for (int fail = 0; fail < runtimeManager.Order.Count; ++fail) {
                    int point = fail;
                    runtimeManager.BeforeCommit = count => { if (count == point) throw new IOException("Injected bridge removal failure"); };
                    Reject(() => runtimeManager.Apply(folder,true),"Bridge removal failure must propagate.");
                    Assert(runtimeManager.Inspect(folder).Current == runtimeManager.Order.Count,"Bridge removal rollback must restore all files, including the user's runtime copy.");
                }
                runtimeManager.BeforeCommit = null;
                File.Delete(originalCopy);
                Reject(() => runtimeManager.Apply(folder,true),"Missing original must block removal safely.");
                Reject(() => runtimeManager.Apply(folder,false),"Missing original must block reinstallation safely.");
                File.WriteAllBytes(originalCopy,Bytes("another mod"));
                Reject(() => runtimeManager.Apply(folder,true),"Unknown runtime copy must be preserved.");
                File.WriteAllBytes(originalCopy,original);
                runtimeManager.Apply(folder,true);
                Assert(File.ReadAllBytes(runtime).SequenceEqual(original) && !File.Exists(originalCopy),"Uninstall must restore the original runtime and remove the extra copy.");
                runtimeManager.Apply(folder,false); runtimeManager.Apply(folder,true);
                Assert(File.ReadAllBytes(runtime).SequenceEqual(original),"Reinstall after uninstall must remain safe.");
                Assert(File.ReadAllText(ini) == settings,"Runtime bridge migration must preserve settings.");
                passed.Add("PASS: runtime bridge install/remove/reinstall, every commit rollback, missing/corrupt original rejection, and byte-for-byte runtime restoration.");
                // A launcher rebuild has different bytes even when it uses our older sources.
                var bundled = new Dictionary<string,byte[]> {
                    {"version.dll",Bytes("PORTHEON rebuilt old core")},
                    {"libwinpthread-1.dll",Bytes("PORTHEON rebuilt old bridge")},
                    {"ufc6_menu_layer.dll",Bytes("PORTHEON rebuilt old layer")},
                    {"ufc6_menu_restart.exe",Bytes("PORTHEON rebuilt old restart helper")}
                };
                release.previous_dll_sha256 = release.previous_dll_sha256.Concat(new [] {Manager.Hash(bundled["version.dll"])}).ToArray();
                foreach(var item in bundled.Where(p => p.Key != "version.dll")) {
                    string[] old;release.previous_companion_sha256.TryGetValue(item.Key,out old);
                    release.previous_companion_sha256[item.Key]=(old??new string[0]).Concat(new [] {Manager.Hash(item.Value)}).ToArray();
                }
                runtimeManager=new Manager(release,payload);
                File.WriteAllBytes(originalCopy,original);
                foreach(var item in bundled)File.WriteAllBytes(Path.Combine(folder,item.Key),item.Value);
                File.WriteAllBytes(Path.Combine(folder,"ufc6_menu_layer.json"),payload["ufc6_menu_layer.json"]);
                Assert(runtimeManager.Inspect(folder).Conflicts.Count==0 && runtimeManager.Inspect(folder).RuntimeAvailable,"Verified launcher rebuild must be upgradable using the preserved original runtime.");
                var beforeMigration=runtimeManager.Order.ToDictionary(n=>n,n=>File.Exists(Path.Combine(folder,n))?Manager.HashFile(Path.Combine(folder,n)):null);
                for(int fail=0;fail<runtimeManager.Order.Count;++fail) {
                    int point=fail;runtimeManager.BeforeCommit=count=>{if(count==point)throw new IOException("Injected bundled migration failure");};
                    // Some files are already current: only actual commits can fail.
                    int changes=runtimeManager.Order.Count(n=>beforeMigration[n] != (n==release.runtime_bridge.original_name?release.runtime_bridge.original_sha256:n=="version.dll"?release.dll_sha256:release.companion_files[n]));
                    if(point>=changes)continue;
                    Reject(()=>runtimeManager.Apply(folder,false),"Bundled migration failure must propagate.");
                    Assert(beforeMigration.All(p=>(File.Exists(Path.Combine(folder,p.Key))?Manager.HashFile(Path.Combine(folder,p.Key)):null)==p.Value),"Bundled migration rollback must preserve every original file.");
                }
                runtimeManager.BeforeCommit=null;runtimeManager.Apply(folder,false);
                Assert(runtimeManager.Inspect(folder).Current==runtimeManager.Order.Count,"Bundled migration must install the complete current payload.");
                Assert(File.ReadAllText(ini)==settings,"Bundled migration must keep user preferences.");
                runtimeManager.Apply(folder,true);
                File.Delete(runtime);
                Assert(!runtimeManager.Inspect(folder).RuntimeAvailable,"Check folder must detect a missing original runtime before installation.");
                Assert(runtimeManager.Inspect(folder).Summary(runtimeManager).Contains("Original threading runtime is missing"),"Missing original diagnostic must be actionable.");
                File.WriteAllBytes(runtime,original);
                passed.Add("PASS: verified launcher rebuild migration, every migration rollback, complete startup bridge update, settings preservation and missing-runtime diagnostics.");

                // PORTHEON update recovery: detect replaced overlay files across bin and novo, report which engine needs reinstalling, and repair safely.
                runtimeManager.NewEngine = manager.NewEngine;
                runtimeManager.Apply(folder,false);
                runtimeManager.Apply(novo,false);
                File.WriteAllBytes(Path.Combine(folder,"version.dll"),Bytes("portheon updated version.dll"));
                File.WriteAllBytes(Path.Combine(novo,"winmm.dll"),Bytes("portheon updated winmm.dll"));
                Inspection binRecovery = runtimeManager.Inspect(folder);
                string binSummary = binRecovery.Summary(runtimeManager);
                Assert(binRecovery.PortheonReplaced && binRecovery.ReplacedFiles.Contains("version.dll"),"Bin PORTHEON replacement must be detected.");
                Assert(binSummary.Contains("PORTHEON update detected") && binSummary.Contains("Original / Parsec (bin)") && binSummary.Contains("PS5 Pro / DLSS (novo)"),"Bin recovery summary must identify both affected engines.");
                Inspection novoRecovery = runtimeManager.Inspect(novo);
                string novoSummary = novoRecovery.Summary(runtimeManager.NewEngine);
                Assert(novoRecovery.PortheonReplaced && novoRecovery.ReplacedFiles.Contains("winmm.dll"),"Novo PORTHEON replacement must be detected.");
                Assert(novoSummary.Contains("PORTHEON update detected") && novoSummary.Contains("PS5 Pro / DLSS (novo)") && novoSummary.Contains("Original / Parsec (bin)"),"Novo recovery summary must identify both affected engines.");
                Reject(() => runtimeManager.Apply(folder,false),"Standard install must still reject replaced files without explicit repair.");
                Reject(() => runtimeManager.Apply(novo,false),"Standard new-engine install must still reject replaced files without explicit repair.");
                runtimeManager.Apply(folder,false,true);
                Assert(runtimeManager.Inspect(folder).Current == runtimeManager.Order.Count && !runtimeManager.Inspect(folder).PortheonReplaced,"Repair must restore all bin overlay files.");
                Assert(Directory.GetFiles(folder,"ufc6-quit-menu.repaired-*.bak").Any(),"Repair must back up replaced bin files.");
                Assert(File.ReadAllText(ini) == settings && File.ReadAllBytes(originalCopy).SequenceEqual(original),"Repair must preserve settings and original runtime copy.");
                runtimeManager.Apply(novo,false,true);
                Assert(runtimeManager.Inspect(novo).Current == runtimeManager.NewEngine.Order.Count && !runtimeManager.Inspect(novo).PortheonReplaced,"Repair must restore all novo overlay files.");
                Assert(File.ReadAllText(newSettings).Contains("UIScale=125"),"New-engine repair must preserve settings.");
                passed.Add("PASS: PORTHEON update recovery detects replaced files, identifies bin/novo engines needing reinstall, and repairs safely.");

                // ApplyAll installs, repairs, and removes both Original / Parsec (bin) and PS5 Pro / DLSS (novo) together when selecting the root UFC6 folder.
                string ufc6Root = Directory.GetParent(folder).FullName;
                runtimeManager.Apply(folder,true);
                runtimeManager.Apply(novo,true);
                File.WriteAllBytes(Path.Combine(novo,"winmm.dll"),Bytes("foreign bridge"));
                Reject(() => runtimeManager.ApplyAll(ufc6Root,false,false),"A sibling conflict must block both folders before installation.");
                Assert(runtimeManager.Inspect(folder).Installed==0,"Sibling preflight must leave bin untouched.");
                File.Delete(Path.Combine(novo,"winmm.dll"));
                string bothInstallMsg = runtimeManager.ApplyAll(ufc6Root,false,false);
                Assert(bothInstallMsg.Contains("Original / Parsec (bin)") && bothInstallMsg.Contains("PS5 Pro / DLSS (novo)"),"ApplyAll must report installing both engines.");
                Assert(runtimeManager.Inspect(folder).Current == runtimeManager.Order.Count && runtimeManager.Inspect(novo).Current == runtimeManager.NewEngine.Order.Count,"ApplyAll must install both bin and novo.");
                File.WriteAllBytes(Path.Combine(novo,"winmm.dll"),Bytes("portheon updated novo winmm"));
                Assert(runtimeManager.Inspect(folder).SiblingPortheonReplaced,"Inspecting bin must detect PORTHEON replacement in sibling novo.");
                runtimeManager.ApplyAll(ufc6Root,false,true);
                Assert(runtimeManager.Inspect(novo).Current == runtimeManager.NewEngine.Order.Count && !runtimeManager.Inspect(novo).PortheonReplaced,"ApplyAll repair from root must repair sibling novo too.");
                string bothRemoveMsg = runtimeManager.ApplyAll(ufc6Root,true,false);
                Assert(bothRemoveMsg.Contains("Original / Parsec (bin)") && bothRemoveMsg.Contains("PS5 Pro / DLSS (novo)"),"ApplyAll must report removing both engines.");
                Assert(runtimeManager.Inspect(folder).Installed == 0 && runtimeManager.Inspect(novo).Installed == 0,"ApplyAll remove must uninstall both bin and novo.");
                passed.Add("PASS: ApplyAll installs, repairs, and removes both bin and novo together from the root UFC6 folder.");

                // Verify the actual embedded release too, without touching a game directory.
                var embedded = new System.Web.Script.Serialization.JavaScriptSerializer().Deserialize<Release>(Encoding.UTF8.GetString(Program.Resource("release.json")).TrimStart('\ufeff'));
                new Manager(embedded,embedded.companion_files.Keys.Concat(new [] {"version.dll"}).ToDictionary(n => n,n => Program.Resource(n)));
                Assert(embedded.new_engine!=null,"Bundled release must describe the verified PS5 Pro engine.");
                new Manager(embedded.new_engine,embedded.new_engine.companion_files.Keys.Concat(new [] {"version.dll"}).ToDictionary(n=>n,n=>Program.Resource(n)),"UFC 6 novo.exe","PORTHEON PS5 Pro / DLSS");
                passed.Add("PASS: all actual bundled release files match the embedded manifest.");

                string cleanKyty = Path.Combine(root,"KytyPS5");
                Directory.CreateDirectory(cleanKyty);
                File.WriteAllBytes(Path.Combine(cleanKyty,"kyty_emulator.exe"),Encoding.UTF8.GetBytes("clean-kyty"));
                byte[] stockPthread = Encoding.UTF8.GetBytes("stock-libwinpthread");
                File.WriteAllBytes(Path.Combine(cleanKyty,"libwinpthread-1.dll"),stockPthread);
                var kytyRel = embedded.new_engine ?? embedded;
                var kytyManager = new Manager(embedded,embedded.companion_files.Keys.Concat(new [] {"version.dll"}).ToDictionary(n=>n,n=>Program.Resource(n)));
                kytyManager.KytyEngine = new Manager(kytyRel,kytyRel.companion_files.Keys.Concat(new [] {"version.dll"}).ToDictionary(n=>n,n=>Program.Resource(n)),"kyty_emulator.exe","Clean Kyty",true);
                Inspection kytyInsp = kytyManager.Inspect(cleanKyty);
                Assert(kytyInsp.CleanKyty && kytyInsp.Supported && kytyInsp.RuntimeAvailable,"Clean Kyty folder must be detected and supported without PORTHEON runtime bridge.");
                kytyManager.ApplyAll(cleanKyty,false,false);
                Assert(File.Exists(Path.Combine(cleanKyty,"version.dll")) && Manager.HashFile(Path.Combine(cleanKyty,"libwinpthread-1.dll")) == Manager.Hash(stockPthread),"Clean Kyty install must add overlay files and leave stock libwinpthread-1.dll untouched.");
                kytyManager.ApplyAll(cleanKyty,true,false);
                Assert(!File.Exists(Path.Combine(cleanKyty,"version.dll")) && Manager.HashFile(Path.Combine(cleanKyty,"libwinpthread-1.dll")) == Manager.Hash(stockPthread),"Clean Kyty remove must uninstall overlay files and keep stock libwinpthread-1.dll intact.");
                passed.Add("PASS: Clean Kyty folder install/remove preserves stock libwinpthread-1.dll.");

                string southpaw = Path.Combine(root,"Southpaw");
                Directory.CreateDirectory(southpaw);
                File.WriteAllBytes(Path.Combine(southpaw,"southpaw.exe"),Encoding.UTF8.GetBytes("southpaw"));
                kytyManager.SouthpawEngine = new Manager(kytyRel,kytyRel.companion_files.Keys.Concat(new [] {"version.dll"}).ToDictionary(n=>n,n=>Program.Resource(n)),"southpaw.exe","Southpaw",true);
                Inspection southpawInsp = kytyManager.Inspect(southpaw);
                Assert(southpawInsp.CleanKyty && southpawInsp.Supported && southpawInsp.EngineLabel == "Southpaw","Southpaw folder must be detected and supported.");
                kytyManager.ApplyAll(southpaw,false,false);
                Assert(File.Exists(Path.Combine(southpaw,"version.dll")) && File.Exists(Path.Combine(southpaw,"ufc6_menu_layer.dll")),"Southpaw install must add overlay files.");
                kytyManager.ApplyAll(southpaw,true,false);
                Assert(!File.Exists(Path.Combine(southpaw,"version.dll")) && File.Exists(Path.Combine(southpaw,"southpaw.exe")),"Southpaw remove must uninstall overlay files and keep southpaw.exe.");
                passed.Add("PASS: Southpaw folder install/remove.");

                // KytyPS5-UFC6 ships its own build of the overlay, so none of its hashes are known.
                string fork = Path.Combine(root,"UFC6-Kyty");
                Directory.CreateDirectory(fork);
                File.WriteAllBytes(Path.Combine(fork,"kyty_emulator.exe"),Bytes("fork engine"));
                Action<string> bundle = delegate(string version) {
                    foreach (string name in new [] {"version.dll","winmm.dll"}) File.WriteAllBytes(Path.Combine(fork,name),Encoding.Unicode.GetBytes(version + " ufc6_menu_layer.dll"));
                    foreach (string name in new [] {"ufc6_menu_restart.exe","ufc6_menu_config.exe"}) File.WriteAllBytes(Path.Combine(fork,name),Bytes("x").Concat(Encoding.Unicode.GetBytes(version + " ufc6-quit-menu.ini")).ToArray());
                    File.WriteAllBytes(Path.Combine(fork,"ufc6_menu_layer.dll"),Bytes(version + " Ufc6ScreenshotRequest"));
                    File.WriteAllBytes(Path.Combine(fork,"ufc6_menu_layer.json"),Bytes(version + " VK_LAYER_UFC6_quit_menu"));
                    File.WriteAllBytes(Path.Combine(fork,"ufc6_menu_icons.exe"),Bytes(version + " game_icons_helper"));
                    File.WriteAllText(Path.Combine(fork,"CHANGES-Parsectagon-Overlay.txt"),"Parsectagon overlay " + version + " by thyaguster\r\n");
                };
                bundle("0.0.1");
                File.WriteAllBytes(Path.Combine(fork,"libwinpthread-1.dll"),stockPthread);
                Assert(kytyManager.Inspect(fork).Conflicts.Count == 7,"Without the fork's launcher, unknown files must stay conflicts.");
                Reject(() => kytyManager.ApplyAll(fork,false,false),"Unknown files in other Kyty folders must not be replaced.");
                File.WriteAllBytes(Path.Combine(fork,"UFC6-Launcher.exe"),Bytes("fork launcher"));
                Inspection forkState = kytyManager.Inspect(fork);
                Assert(forkState.KytyFork && forkState.Supported && forkState.Conflicts.Count == 0 && forkState.Bundled.Count == 7 && forkState.BundledVersion == "0.0.1" && !forkState.BundledNewer,"The overlay included with the fork must be recognized.");
                Assert(forkState.Summary(kytyManager).Contains("Online mode"),"The fork summary must explain Online mode.");
                string forkCore = Manager.HashFile(Path.Combine(fork,"version.dll"));
                Assert(kytyManager.ApplyAll(fork,false,false).Contains("in place of the copy included"),"Installing must report that the included overlay was replaced.");
                forkState = kytyManager.Inspect(fork);
                Assert(forkState.Current == forkState.TotalFiles && forkState.Bundled.Count == 0,"The fork must end up with exactly the files from this setup.");
                string[] kept = Directory.GetFiles(fork,"ufc6-quit-menu.bundled-*.bak");
                Assert(kept.Length >= 6 && kept.Any(p => Manager.HashFile(p) == forkCore),"The included files must be backed up.");
                Assert(Manager.HashFile(Path.Combine(fork,"libwinpthread-1.dll")) == Manager.Hash(stockPthread),"The fork's threading runtime must stay untouched.");
                foreach (var hive in new [] {Microsoft.Win32.Registry.LocalMachine,Microsoft.Win32.Registry.CurrentUser}) using (var key = hive.OpenSubKey(@"SOFTWARE\Khronos\Vulkan\ImplicitLayers"))
                    Assert(key == null || key.GetValue(Path.Combine(fork,"ufc6_menu_layer.json")) == null,"The fork must not get a machine-wide Vulkan layer.");
                bundle("0.0.2"); // what a launcher update does
                Assert(kytyManager.Inspect(fork).Bundled.Count == 7,"An overlay restored by a launcher update must be recognized again.");
                kytyManager.ApplyAll(fork,false,false);
                bundle("99.0.0");
                Assert(kytyManager.Inspect(fork).BundledNewer,"A newer included overlay must be detected.");
                Reject(() => kytyManager.ApplyAll(fork,false,false),"A newer included overlay must not be downgraded.");
                bundle("0.0.2");
                File.WriteAllBytes(Path.Combine(fork,"winmm.dll"),Bytes("another mod"));
                Reject(() => kytyManager.ApplyAll(fork,false,false),"Another mod's winmm.dll must not be replaced in the fork either.");
                bundle("0.0.2");
                int before = Directory.GetFiles(fork,"*.bak").Length;
                kytyManager.ApplyAll(fork,true,false);
                Assert(!File.Exists(Path.Combine(fork,"version.dll")) && File.Exists(Path.Combine(fork,"kyty_emulator.exe")) && Directory.GetFiles(fork,"*.bak").Length == before + 7,"Removing must keep copies of the included files.");
                passed.Add("PASS: the overlay included with KytyPS5-UFC6 is updated with a backup, never downgraded, and other mods are left alone.");
                if (embedded.ufc4 != null) {
                    string ufc4Dir = Path.Combine(root, "UFC4", "bin");
                    Directory.CreateDirectory(ufc4Dir);
                    File.WriteAllBytes(Path.Combine(ufc4Dir, "sacredfire-game.exe"), Bytes("ufc4-sacredfire"));
                    File.WriteAllText(Path.Combine(ufc4Dir, "ufc4_actions.ini"), "[Menu]\r\nMuteWhenUnfocused=1\r\n");
                    var u4Files = embedded.ufc4.companion_files.Keys.ToDictionary(n => n, n => Program.Resource(n));
                    u4Files["winmm.dll"] = Program.Resource("ufc4_winmm.dll");
                    var u4Mgr = new Manager(embedded.ufc4, u4Files, "sacredfire-game.exe", "UFC 4 (SacredFire)", true);
                    Inspection u4Insp = u4Mgr.Inspect(Directory.GetParent(ufc4Dir).FullName);
                    Assert(u4Insp.Supported && u4Insp.Installed == 0, "UFC 4 root folder must resolve to bin\\sacredfire-game.exe.");
                    u4Mgr.Apply(ufc4Dir, false, false);
                    Assert(File.Exists(Path.Combine(ufc4Dir, "winmm.dll")) && File.Exists(Path.Combine(ufc4Dir, "ufc4-quit-menu.ini")), "UFC 4 install must deploy winmm.dll and migrate ufc4_actions.ini to ufc4-quit-menu.ini.");
                    Assert(u4Mgr.Inspect(ufc4Dir).Current == u4Mgr.Order.Count, "UFC 4 inspect must report all files current after install.");
                    u4Mgr.Apply(ufc4Dir, true, false);
                    Assert(!File.Exists(Path.Combine(ufc4Dir, "winmm.dll")) && File.Exists(Path.Combine(ufc4Dir, "ufc4-quit-menu.ini")), "UFC 4 remove must uninstall overlay files and keep ufc4-quit-menu.ini.");
                    passed.Add("PASS: UFC 4 install/remove, root normalization, and ufc4_actions.ini migration.");
                }
                var diagnosticHashes=new System.Web.Script.Serialization.JavaScriptSerializer().Deserialize<Dictionary<string,string>>(Encoding.UTF8.GetString(Program.Resource("diagnostics-components.json")).TrimStart('\ufeff'));
                Assert(diagnosticHashes["version.dll"]==embedded.dll_sha256,"Diagnostic core fingerprint must match the shipped core.");
                foreach(var item in embedded.companion_files.Where(p=>p.Key!="ufc6_menu_update.exe"&&p.Key!="ufc6_menu_config.exe"))Assert(diagnosticHashes[item.Key]==item.Value,"Diagnostic companion fingerprint must match the shipped payload: "+item.Key);
                passed.Add(DiagnosticsTests.Run());
                File.WriteAllLines(report,passed);
            } finally {
                // Only this randomly created test directory is removed.
                if (!Path.GetFullPath(root).StartsWith(Path.GetFullPath(Path.GetTempPath()),StringComparison.OrdinalIgnoreCase)) throw new IOException("Unsafe fixture path.");
                Directory.Delete(root,true);
            }
        }
    }
}
