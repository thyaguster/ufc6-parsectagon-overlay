// SPDX-License-Identifier: GPL-2.0-only
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;

namespace UFC6OverlaySetup {
    public sealed class FpvPreset {
        public string Name;
        public float PitchDeg, HeightM, FwdM, GrappleDist;
        public int FovDeg, Wobble;
        public bool BuiltIn;
        public override string ToString() { return BuiltIn ? Name + " (Built-in)" : Name; }
    }

    public sealed class OverlayConfig {
        public const uint PadBack = 0x0004, PadMenu = 0x0008, PadLS = 0x0100, PadRS = 0x0200, PadLB = 0x0400, PadRB = 0x0800, PadY = 0x1000, PadB = 0x2000, PadA = 0x4000, PadX = 0x8000;
        public const uint ShortcutMask = 0x0000FCFE;
        public const uint OpenChordDefault = PadLB | PadRB | PadMenu;
        public const uint KeyCtrl = 0x100, KeyAlt = 0x200, KeyShift = 0x400;

        public static readonly string[] BindingNames = {
            "Open overlay", "Take screenshot", "Cheats", "Settings",
            "Savegame backup", "Restart game", "Quit game", "Restart PC",
            "Shut down PC", "Photo Mode", "Search features",
            "Fight speed", "Live camera", "Hide game HUD", "Photo: next page",
            "HUD panel style", "HUD glass level", "FPV head feel", "FPV hide head",
            "FPV switch fighter"
        };
        public static readonly string[] BindingIds = {
            "Open", "Screenshot", "Cheats", "Settings",
            "Backup", "RestartGame", "QuitGame", "RestartPC",
            "ShutdownPC", "PhotoMode", "Search",
            "FightSpeed", "LiveCamera", "HideGameHud", "PhotoPage",
            "HudStyle", "HudGlass", "FpvHeadFeel", "FpvHideHead",
            "FpvSwitchFighter"
        };
        // Same defaults and order as src/overlay_preferences.c.
        static readonly uint[] BindingDefaults = {
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0x78, 0x0146,
            0x71, 0x72, 0x77, 0x77, KeyShift | 0x73, 0x73,
            0x74, 0x75, 0x76
        };
        // KytyPS5-UFC6 shows its own performance overlay with F2.
        static uint BindingDefault(int i, bool kytyFork) { return i == 11 && kytyFork ? 0x7Bu : BindingDefaults[i]; }
        static bool IsKytyFork(string folder) { return File.Exists(Path.Combine(folder, "kyty_emulator.exe")) && File.Exists(Path.Combine(folder, "UFC6-Launcher.exe")); }
        public static OverlayConfig Defaults(string folder) {
            var cfg = new OverlayConfig();
            cfg.Keybinds[11] = BindingDefault(11, IsKytyFork(folder));
            return cfg;
        }
        // 1 = in a fight, 2 = in Photo Mode. Actions that never overlap may share a key.
        static int BindingScope(int i) { return i >= 11 && i <= 13 || i >= 17 ? 1 : i == 14 ? 2 : 3; }
        int KeyConflict(int action, uint key) {
            for (int i = 0; i < Keybinds.Length; i++)
                if (i != action && key != 0 && Keybinds[i] == key && (BindingScope(i) & BindingScope(action)) != 0) return i;
            return -1;
        }
        public static readonly string[] MasterPresetNames = {
            "Custom", "Parsectagon Apex", "Octagon Pill", "Championship Solid",
            "Stealth Island", "Classic Box", "Side Blade", "Bottom Dock",
            "Bento Deck", "Broadcast Card", "Octagon Hub",
            "Top Drop Ribbon", "Top Bar + Flyout", "Top Bento Deck", "Dynamic Octagon"
        };
        public static readonly string[] LayoutStyleNames = {
            "Classic Box", "Top Bar", "Floating Island", "Side Blade",
            "Bottom Dock", "Bento Deck", "Broadcast Card", "Octagon Hub",
            "Top Drop Ribbon", "Top Bar + Flyout", "Top Bento Deck", "Dynamic Octagon"
        };
        public static readonly string[] BackdropStyleNames = { "Glass", "Opaque" };
        public static readonly string[] ThemeChoiceNames = { "From config", "Green", "Blue", "Red", "Purple", "Amber", "Parsectagon" };
        public static readonly string[] BoxStyleNames = { "Rounded", "Square", "Outline", "Pill", "Octagon" };
        public static readonly string[] WindowSizeNames = { "Compact", "Expanded", "Tall" };
        public static readonly string[] ButtonIconNames = { "Xbox", "PlayStation", "Keyboard" };

        // Switches & Gameplay
        public bool SkipStartupSplashes = true;
        public bool SuppressOnlineNotices = true;
        public bool StartupSkipPopups = false;
        public bool MuteWhenUnfocused = false;
        public bool InstantReplayInFight = false;
        public bool OfferDecisionReplays = false;
        public bool IncludeOverlayInScreenshots = true;
        public bool AutoLaunchAfterRestart = true;
        public bool OpenFavoritesFirst = false;
        public bool ReplaceOnlineTabWithParsectagon = true;
        public bool UnlockDlcVanity = true;
        public bool LongevityProtection = false;
        public int TrainingRewardMultiplier = 1;

        // Controls & Shortcuts
        public string ButtonIcons = "Xbox";
        public uint OpeningShortcut = OpenChordDefault;
        public bool GuideButtonOpensMenu = true;
        public bool FirstPlayerOnly = false;
        public uint[] Keybinds = new uint[BindingIds.Length];

        // Appearance
        public int MasterPreset = 14;
        public int LayoutStyle = 11;
        public int BackdropStyle = 0;
        public int ThemeChoice = 6;
        public int UIScale = 100;
        public int FontSize = 18;
        public int BoxStyle = 4;
        public int WindowSize = 2;

        public static readonly string[] ScrimModeNames = { "Off", "Full Screen", "Top Half" };
        public static readonly string[] ScrimOpacityNames = { "20%", "35%", "50%", "65%", "80%" };
        public static readonly int[] ScrimOpacityValues = { 20, 35, 50, 65, 80 };
        public static readonly string[] ScrimPresetNames = { "Octagon Arena", "Fight Night", "Championship Gold", "Carbon Mesh", "Pure Black" };
        public int ScrimMode = 1;
        public int ScrimOpacity = 20;
        public int ScrimPreset = 0;

        public static readonly string[] FpvWobbleNames = { "Stabilized", "Subtle", "Dynamic", "Raw" };
        public static readonly string[] FpvAutoTriggerNames = { "Off (Manual)", "Replays Only", "Live Fight", "Fight + Replays" };

        // FPV Camera (ufc6_fpv.ini + ufc6_fpv_presets.ini)
        public float FpvPitchDeg = 0f;
        public float FpvHeightM = 0f;
        public float FpvFwdM = 0.24f;
        public int FpvFovDeg = 90;
        public float FpvGrappleDist = 0.65f;
        public int FpvWobble = 0;
        public bool FpvHideHead = true;
        public int FpvAutoTrigger = 0;
        public List<FpvPreset> FpvPresets = new List<FpvPreset>();

        public static FpvPreset[] BuiltInFpvPresets() {
            return new[] {
                new FpvPreset { Name = "Standard FPV", FovDeg = 90, PitchDeg = 0f, HeightM = 0f, FwdM = 0f, GrappleDist = 0.65f, Wobble = 0, BuiltIn = true },
                new FpvPreset { Name = "Wide Action", FovDeg = 105, PitchDeg = -2f, HeightM = 0.04f, FwdM = 0.08f, GrappleDist = 0.65f, Wobble = 2, BuiltIn = true },
                new FpvPreset { Name = "Over-the-Shoulder", FovDeg = 80, PitchDeg = -4f, HeightM = 0.10f, FwdM = -0.35f, GrappleDist = 0.50f, Wobble = 1, BuiltIn = true },
                new FpvPreset { Name = "Tight Broadcast", FovDeg = 75, PitchDeg = -6f, HeightM = 0.15f, FwdM = -0.45f, GrappleDist = 0f, Wobble = 0, BuiltIn = true }
            };
        }

        public OverlayConfig() {
            Array.Copy(BindingDefaults, Keybinds, Keybinds.Length);
        }

        [DllImport("kernel32.dll", CharSet = CharSet.Unicode)]
        static extern uint GetPrivateProfileStringW(string section, string key, string def, StringBuilder retVal, int size, string filePath);
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode)]
        static extern int GetPrivateProfileIntW(string section, string key, int def, string filePath);
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        static extern bool WritePrivateProfileStringW(string section, string key, string val, string filePath);

        static string ReadStr(string ini, string section, string key, string def) {
            var sb = new StringBuilder(256);
            GetPrivateProfileStringW(section, key, def, sb, sb.Capacity, ini);
            return sb.ToString();
        }
        static uint ParseHexOrDec(string raw, uint fallback) {
            if (string.IsNullOrWhiteSpace(raw)) return fallback;
            raw = raw.Trim();
            uint v;
            if (raw.StartsWith("0x", StringComparison.OrdinalIgnoreCase)) {
                if (uint.TryParse(raw.Substring(2), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out v)) return v;
            } else if (uint.TryParse(raw, NumberStyles.Integer, CultureInfo.InvariantCulture, out v)) {
                return v;
            }
            return fallback;
        }
        public static int PopCount(uint x) {
            int n = 0;
            while (x != 0) { x &= x - 1; n++; }
            return n;
        }
        public static bool IsPadChordValid(uint pad) {
            if ((pad & ~ShortcutMask) != 0) return false;
            int n = PopCount(pad);
            return n >= 2 && n <= 4;
        }
        public static bool IsKeyValid(uint key) {
            if (key == 0) return true;
            uint vk = key & 0xFF;
            if ((key & ~0x7FFu) != 0 || vk < 8 || vk == 0x1B || vk == 0x79 || vk == 0x5B || vk == 0x5C || vk == 0x5D) return false;
            return vk != 0x10 && vk != 0x11 && vk != 0x12 && !(vk >= 0xA0 && vk <= 0xA5);
        }

        public static bool IsUfc4Folder(string folder) {
            return !string.IsNullOrEmpty(folder) && File.Exists(Path.Combine(folder, "sacredfire-game.exe"));
        }
        // Any other Kyty build or fork where the overlay was installed by hand.
        public static bool HasOverlay(string folder) {
            return File.Exists(Path.Combine(folder, "version.dll")) && File.Exists(Path.Combine(folder, "ufc6_menu_layer.dll"));
        }
        // Read by the overlay when the game starts. See src/debug_log.h.
        public static bool DebugLog(string folder) { return GetPrivateProfileIntW("Menu", "DebugLog", 0, ConfigIniPath(folder)) == 1; }
        public static void SetDebugLog(string folder, bool on) {
            foreach (string target in TargetFolders(folder)) Write(ConfigIniPath(target), "Menu", "DebugLog", on ? "1" : "0");
        }
        static string ConfigIniPath(string folder) {
            if (IsUfc4Folder(folder)) {
                string u4 = Path.Combine(folder, "ufc4-quit-menu.ini");
                if (File.Exists(u4)) return u4;
                string legacy = Path.Combine(folder, "ufc4_actions.ini");
                return File.Exists(legacy) ? legacy : u4;
            }
            return Path.Combine(folder, "ufc6-quit-menu.ini");
        }
        public static string NormalizeFolder(string folder) {
            folder = Path.GetFullPath(folder.Trim().Trim('"'));
            if (!Directory.Exists(folder)) throw new IOException("Choose PORTHEON\\games\\UFC6, PORTHEON\\games\\UFC4, or a Clean Kyty folder.");
            if (!File.Exists(Path.Combine(folder, "UFC 6.exe")) && !File.Exists(Path.Combine(folder, "sacredfire-game.exe"))) {
                if (File.Exists(Path.Combine(folder, "bin", "UFC 6.exe"))) folder = Path.Combine(folder, "bin");
                else if (File.Exists(Path.Combine(folder, "bin", "sacredfire-game.exe"))) folder = Path.Combine(folder, "bin");
                else if (!File.Exists(Path.Combine(folder, "UFC 6 novo.exe")) && File.Exists(Path.Combine(folder, "novo", "UFC 6 novo.exe"))) folder = Path.Combine(folder, "novo");
            }
            if (!File.Exists(Path.Combine(folder, "UFC 6.exe")) && !File.Exists(Path.Combine(folder, "UFC 6 novo.exe")) &&
                !File.Exists(Path.Combine(folder, "kyty_emulator.exe")) && !File.Exists(Path.Combine(folder, "southpaw.exe")) && !File.Exists(Path.Combine(folder, "sacredfire-game.exe")) && !HasOverlay(folder))
                throw new IOException("Game or Kyty engine was not found.");
            return folder;
        }
        public static List<string> TargetFolders(string folder) {
            string norm = NormalizeFolder(folder);
            var list = new List<string> { norm };
            if (IsUfc4Folder(norm)) return list;
            DirectoryInfo parent = Directory.GetParent(norm);
            if (parent != null) {
                string leaf = Path.GetFileName(norm);
                string sibling = string.Equals(leaf, "bin", StringComparison.OrdinalIgnoreCase)
                    ? Path.Combine(parent.FullName, "novo")
                    : string.Equals(leaf, "novo", StringComparison.OrdinalIgnoreCase)
                        ? Path.Combine(parent.FullName, "bin")
                        : null;
                if (sibling != null && (File.Exists(Path.Combine(sibling, "UFC 6.exe")) || File.Exists(Path.Combine(sibling, "UFC 6 novo.exe"))))
                    list.Add(sibling);
            }
            return list;
        }

        public static OverlayConfig Load(string folder) {
            var cfg = Defaults(folder);
            string ini = ConfigIniPath(folder);
            if (File.Exists(ini)) {
                cfg.SkipStartupSplashes = GetPrivateProfileIntW("Menu", "SkipStartupSplashes", 1, ini) != 0;
                cfg.SuppressOnlineNotices = GetPrivateProfileIntW("Menu", "SuppressOnlineNotices", 1, ini) != 0;
                cfg.StartupSkipPopups = GetPrivateProfileIntW("Menu", "StartupSkipPopups", 0, ini) != 0;
                cfg.MuteWhenUnfocused = GetPrivateProfileIntW("Menu", "MuteWhenUnfocused", 0, ini) != 0;
                cfg.InstantReplayInFight = GetPrivateProfileIntW("Menu", "InstantReplayInFight", 0, ini) != 0;
                cfg.OfferDecisionReplays = GetPrivateProfileIntW("Menu", "OfferDecisionReplays", 0, ini) != 0;
                cfg.IncludeOverlayInScreenshots = GetPrivateProfileIntW("Menu", "IncludeOverlayInScreenshots", 1, ini) != 0;
                cfg.AutoLaunchAfterRestart = GetPrivateProfileIntW("Menu", "AutoLaunchAfterRestart", 1, ini) != 0;
                cfg.OpenFavoritesFirst = GetPrivateProfileIntW("Menu", "OpenFavoritesFirst", 0, ini) != 0;
                cfg.ReplaceOnlineTabWithParsectagon = GetPrivateProfileIntW("Menu", "ReplaceOnlineTabWithParsectagon", 1, ini) != 0;
                cfg.UnlockDlcVanity = GetPrivateProfileIntW("Menu", "UnlockDlcVanity", 1, ini) != 0;
                cfg.LongevityProtection = GetPrivateProfileIntW("Menu", "LongevityProtection", 0, ini) != 0;
                int mult = GetPrivateProfileIntW("Menu", "TrainingRewardMultiplier", 1, ini);
                cfg.TrainingRewardMultiplier = (mult == 2 || mult == 5 || mult == 10) ? mult : 1;

                string icons = ReadStr(ini, "Menu", "ButtonIcons", "Xbox");
                cfg.ButtonIcons = Array.Find(ButtonIconNames, n => string.Equals(n, icons, StringComparison.OrdinalIgnoreCase)) ?? "Xbox";
                uint chord = ParseHexOrDec(ReadStr(ini, "Menu", "OpeningShortcut", "0x00000c08"), OpenChordDefault);
                cfg.OpeningShortcut = IsPadChordValid(chord) ? chord : OpenChordDefault;
                cfg.GuideButtonOpensMenu = GetPrivateProfileIntW("Menu", "GuideButtonOpensMenu", 1, ini) != 0;
                string access = ReadStr(ini, "Menu", "ControllerAccess", "Either");
                cfg.FirstPlayerOnly = string.Equals(access, "Player1", StringComparison.OrdinalIgnoreCase);

                // Saved keys first, so a default never displaces a user's choice.
                Array.Clear(cfg.Keybinds, 0, cfg.Keybinds.Length);
                var missing = new bool[BindingIds.Length];
                for (int i = 0; i < BindingIds.Length; i++) {
                    string saved = ReadStr(ini, "Keybinds", BindingIds[i] + "Key", "");
                    missing[i] = saved.Length == 0;
                    uint k = ParseHexOrDec(saved, 0);
                    if (IsKeyValid(k) && cfg.KeyConflict(i, k) < 0) cfg.Keybinds[i] = k;
                }
                for (int i = 0; i < BindingIds.Length; i++) {
                    if (!missing[i]) continue;
                    uint k = BindingDefault(i, IsKytyFork(folder));
                    if (cfg.KeyConflict(i, k) >= 0) k = i == 14 ? KeyShift | 0x77 : 0;
                    if (cfg.KeyConflict(i, k) < 0) cfg.Keybinds[i] = k;
                }

                cfg.MasterPreset = Clamp(GetPrivateProfileIntW("Menu", "MasterPreset", 14, ini), 0, MasterPresetNames.Length - 1);
                cfg.LayoutStyle = Clamp(GetPrivateProfileIntW("Menu", "LayoutStyle", 11, ini), 0, LayoutStyleNames.Length - 1);
                cfg.ScrimMode = Clamp(GetPrivateProfileIntW("Menu", "ScrimMode", 1, ini), 0, ScrimModeNames.Length - 1);
                cfg.ScrimOpacity = Clamp(GetPrivateProfileIntW("Menu", "ScrimOpacity", 20, ini), 0, 85);
                cfg.ScrimPreset = Clamp(GetPrivateProfileIntW("Menu", "ScrimPreset", 0, ini), 0, ScrimPresetNames.Length - 1);
                cfg.BackdropStyle = Clamp(GetPrivateProfileIntW("Menu", "BackdropStyle", 0, ini), 0, 1);
                cfg.ThemeChoice = Clamp(GetPrivateProfileIntW("Menu", "ThemeChoice", 6, ini), 0, ThemeChoiceNames.Length - 1);
                int scale = GetPrivateProfileIntW("Menu", "UIScale", 100, ini);
                cfg.UIScale = (scale >= 50 && scale <= 300 && scale % 25 == 0) ? scale : 100;
                int font = GetPrivateProfileIntW("Menu", "FontSize", 18, ini);
                cfg.FontSize = (font == 16 || font == 18 || font == 20) ? font : 18;
                cfg.BoxStyle = Clamp(GetPrivateProfileIntW("Menu", "BoxStyle", 4, ini), 0, 4);
                cfg.WindowSize = Clamp(GetPrivateProfileIntW("Menu", "WindowSize", 2, ini), 0, 2);
            }

            string fpv = Path.Combine(folder, "ufc6_fpv.ini");
            if (File.Exists(fpv)) {
                try {
                    string text = File.ReadAllText(fpv, Encoding.ASCII);
                    foreach (string part in text.Split(new[] { ' ', '\t', '\r', '\n' }, StringSplitOptions.RemoveEmptyEntries)) {
                        int eq = part.IndexOf('=');
                        if (eq <= 0) continue;
                        string k = part.Substring(0, eq), v = part.Substring(eq + 1);
                        float fv; int iv;
                        if (k == "pitch" && float.TryParse(v, NumberStyles.Float, CultureInfo.InvariantCulture, out fv)) cfg.FpvPitchDeg = Math.Max(-85f, Math.Min(85f, fv));
                        else if (k == "height" && float.TryParse(v, NumberStyles.Float, CultureInfo.InvariantCulture, out fv)) cfg.FpvHeightM = Math.Max(-1.5f, Math.Min(1.5f, fv));
                        else if (k == "fwd" && float.TryParse(v, NumberStyles.Float, CultureInfo.InvariantCulture, out fv)) cfg.FpvFwdM = Math.Max(-0.5f, Math.Min(0.8f, fv));
                        else if (k == "fov" && int.TryParse(v, NumberStyles.Integer, CultureInfo.InvariantCulture, out iv)) cfg.FpvFovDeg = Clamp(iv, 60, 110);
                        else if (k == "grapple" && float.TryParse(v, NumberStyles.Float, CultureInfo.InvariantCulture, out fv)) cfg.FpvGrappleDist = Math.Max(0f, Math.Min(1.2f, fv));
                        else if (k == "wobble" && int.TryParse(v, NumberStyles.Integer, CultureInfo.InvariantCulture, out iv)) cfg.FpvWobble = Clamp(iv, 0, FpvWobbleNames.Length - 1);
                        else if (k == "hide_head" && int.TryParse(v, NumberStyles.Integer, CultureInfo.InvariantCulture, out iv)) cfg.FpvHideHead = iv != 0;
                        else if (k == "auto" && int.TryParse(v, NumberStyles.Integer, CultureInfo.InvariantCulture, out iv)) cfg.FpvAutoTrigger = Clamp(iv, 0, FpvAutoTriggerNames.Length - 1);
                    }
                } catch { }
            }
            string presetsPath = Path.Combine(folder, "ufc6_fpv_presets.ini");
            if (File.Exists(presetsPath)) {
                try {
                    foreach (string line in File.ReadAllLines(presetsPath, Encoding.UTF8)) {
                        string trimmed = line.Trim();
                        if (trimmed.Length == 0 || trimmed.StartsWith("#")) continue;
                        string[] cols = trimmed.Split('|');
                        if (cols.Length < 6) continue;
                        float p, h, fw, g; int fov; int wob = 0;
                        if (float.TryParse(cols[1], NumberStyles.Float, CultureInfo.InvariantCulture, out p) &&
                            float.TryParse(cols[2], NumberStyles.Float, CultureInfo.InvariantCulture, out h) &&
                            float.TryParse(cols[3], NumberStyles.Float, CultureInfo.InvariantCulture, out fw) &&
                            int.TryParse(cols[4], NumberStyles.Integer, CultureInfo.InvariantCulture, out fov) &&
                            float.TryParse(cols[5], NumberStyles.Float, CultureInfo.InvariantCulture, out g)) {
                            if (cols.Length >= 7) int.TryParse(cols[6], NumberStyles.Integer, CultureInfo.InvariantCulture, out wob);
                            cfg.FpvPresets.Add(new FpvPreset {
                                Name = cols[0].Trim(),
                                PitchDeg = Math.Max(-85f, Math.Min(85f, p)),
                                HeightM = Math.Max(-1.5f, Math.Min(1.5f, h)),
                                FwdM = Math.Max(-0.5f, Math.Min(0.8f, fw)),
                                FovDeg = Clamp(fov, 60, 110),
                                GrappleDist = Math.Max(0f, Math.Min(1.2f, g)),
                                Wobble = Clamp(wob, 0, FpvWobbleNames.Length - 1)
                            });
                        }
                    }
                } catch { }
            }
            return cfg;
        }

        public void SaveToFolder(string folder) {
            if (!IsPadChordValid(OpeningShortcut)) throw new InvalidDataException("Controller opening shortcut must use 2 to 4 buttons.");
            for (int i = 0; i < Keybinds.Length; i++) {
                if (!IsKeyValid(Keybinds[i])) throw new InvalidDataException("Invalid keybind for " + BindingNames[i]);
                if (Keybinds[i] == 0) continue;
                int other = KeyConflict(i, Keybinds[i]);
                if (other >= 0) throw new InvalidDataException("Duplicate keybind between " + BindingNames[i] + " and " + BindingNames[other]);
            }

            string ini = Path.Combine(folder, IsUfc4Folder(folder) ? "ufc4-quit-menu.ini" : "ufc6-quit-menu.ini");
            Write(ini, "Menu", "SkipStartupSplashes", SkipStartupSplashes ? "1" : "0");
            Write(ini, "Menu", "SuppressOnlineNotices", SuppressOnlineNotices ? "1" : "0");
            Write(ini, "Menu", "StartupSkipPopups", StartupSkipPopups ? "1" : "0");
            Write(ini, "Menu", "MuteWhenUnfocused", MuteWhenUnfocused ? "1" : "0");
            Write(ini, "Menu", "InstantReplayInFight", InstantReplayInFight ? "1" : "0");
            Write(ini, "Menu", "OfferDecisionReplays", OfferDecisionReplays ? "1" : "0");
            Write(ini, "Menu", "IncludeOverlayInScreenshots", IncludeOverlayInScreenshots ? "1" : "0");
            Write(ini, "Menu", "AutoLaunchAfterRestart", AutoLaunchAfterRestart ? "1" : "0");
            Write(ini, "Menu", "OpenFavoritesFirst", OpenFavoritesFirst ? "1" : "0");
            Write(ini, "Menu", "ReplaceOnlineTabWithParsectagon", ReplaceOnlineTabWithParsectagon ? "1" : "0");
            Write(ini, "Menu", "UnlockDlcVanity", UnlockDlcVanity ? "1" : "0");
            Write(ini, "Menu", "LongevityProtection", LongevityProtection ? "1" : "0");
            Write(ini, "Menu", "TrainingRewardMultiplier", TrainingRewardMultiplier.ToString(CultureInfo.InvariantCulture));
            Write(ini, "Menu", "ButtonIcons", ButtonIcons);
            Write(ini, "Menu", "OpeningShortcut", string.Format(CultureInfo.InvariantCulture, "0x{0:x8}", OpeningShortcut));
            Write(ini, "Menu", "GuideButtonOpensMenu", GuideButtonOpensMenu ? "1" : "0");
            Write(ini, "Menu", "ControllerAccess", FirstPlayerOnly ? "Player1" : "Either");
            for (int i = 0; i < BindingIds.Length; i++)
                Write(ini, "Keybinds", BindingIds[i] + "Key", string.Format(CultureInfo.InvariantCulture, "0x{0:x8}", Keybinds[i]));
            Write(ini, "Menu", "MasterPreset", MasterPreset.ToString(CultureInfo.InvariantCulture));
            Write(ini, "Menu", "LayoutStyle", LayoutStyle.ToString(CultureInfo.InvariantCulture));
            Write(ini, "Menu", "ScrimMode", ScrimMode.ToString(CultureInfo.InvariantCulture));
            Write(ini, "Menu", "ScrimOpacity", ScrimOpacity.ToString(CultureInfo.InvariantCulture));
            Write(ini, "Menu", "ScrimPreset", ScrimPreset.ToString(CultureInfo.InvariantCulture));
            Write(ini, "Menu", "BackdropStyle", BackdropStyle.ToString(CultureInfo.InvariantCulture));
            Write(ini, "Menu", "ThemeChoice", ThemeChoice.ToString(CultureInfo.InvariantCulture));
            Write(ini, "Menu", "UIScale", UIScale.ToString(CultureInfo.InvariantCulture));
            Write(ini, "Menu", "FontSize", FontSize.ToString(CultureInfo.InvariantCulture));
            Write(ini, "Menu", "BoxStyle", BoxStyle.ToString(CultureInfo.InvariantCulture));
            Write(ini, "Menu", "WindowSize", WindowSize.ToString(CultureInfo.InvariantCulture));

            string fpv = Path.Combine(folder, "ufc6_fpv.ini");
            string fpvLine = string.Format(CultureInfo.InvariantCulture, "pitch={0:0.00} height={1:0.000} fwd={2:0.000} fov={3} grapple={4:0.00} wobble={5} hide_head={6} auto={7}\n",
                FpvPitchDeg, FpvHeightM, FpvFwdM, FpvFovDeg, FpvGrappleDist, FpvWobble, FpvHideHead ? 1 : 0, FpvAutoTrigger);
            File.WriteAllText(fpv, fpvLine, Encoding.ASCII);

            string presetsPath = Path.Combine(folder, "ufc6_fpv_presets.ini");
            if (FpvPresets.Count == 0) {
                if (File.Exists(presetsPath)) File.Delete(presetsPath);
            } else {
                var sb = new StringBuilder();
                foreach (var p in FpvPresets) {
                    string safeName = (p.Name ?? "Custom").Replace("|", "-").Replace("\r", "").Replace("\n", "").Trim();
                    if (safeName.Length == 0) safeName = "Custom";
                    sb.AppendFormat(CultureInfo.InvariantCulture, "{0}|{1:0.00}|{2:0.000}|{3:0.000}|{4}|{5:0.00}|{6}\n",
                        safeName, p.PitchDeg, p.HeightM, p.FwdM, p.FovDeg, p.GrappleDist, p.Wobble);
                }
                File.WriteAllText(presetsPath, sb.ToString(), Encoding.UTF8);
            }
        }

        static void Write(string ini, string section, string key, string val) {
            if (!WritePrivateProfileStringW(section, key, val, ini))
                throw new IOException("Failed writing " + key + " to " + ini);
        }
        static int Clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
    }

    public static class ConfiguratorTests {
        public static void Run(string reportPath) {
            string root = Path.Combine(Path.GetTempPath(), "ufc6-config-test-" + Guid.NewGuid().ToString("N"));
            Directory.CreateDirectory(root);
            try {
                string bin = Path.Combine(root, "bin"), novo = Path.Combine(root, "novo");
                Directory.CreateDirectory(bin); Directory.CreateDirectory(novo);
                File.WriteAllBytes(Path.Combine(bin, "UFC 6.exe"), new byte[] { 1 });
                File.WriteAllBytes(Path.Combine(novo, "UFC 6 novo.exe"), new byte[] { 1 });

                var cfg = new OverlayConfig {
                    SkipStartupSplashes = false,
                    MuteWhenUnfocused = true,
                    InstantReplayInFight = true,
                    TrainingRewardMultiplier = 5,
                    ButtonIcons = "PlayStation",
                    OpeningShortcut = OverlayConfig.PadLB | OverlayConfig.PadRB | OverlayConfig.PadBack,
                    FirstPlayerOnly = true,
                    ThemeChoice = 2,
                    UIScale = 125,
                    FpvFovDeg = 105,
                    FpvPitchDeg = -4.5f,
                    FpvGrappleDist = 0.80f
                };
                cfg.FpvPresets.Add(new FpvPreset { Name = "My Cam", FovDeg = 98, PitchDeg = -3f, HeightM = 0.05f, FwdM = 0.10f, GrappleDist = 0.55f });
                cfg.Keybinds[0] = 0x76; cfg.Keybinds[19] = 0; // F7 opens the overlay instead of switching fighter
                cfg.Keybinds[11] = 0x72; cfg.Keybinds[12] = 0x71; // swap fight speed and live camera
                foreach (string target in OverlayConfig.TargetFolders(root)) cfg.SaveToFolder(target);

                var loadedBin = OverlayConfig.Load(bin);
                var loadedNovo = OverlayConfig.Load(novo);
                if (loadedBin.MuteWhenUnfocused != true || loadedBin.InstantReplayInFight != true || loadedBin.TrainingRewardMultiplier != 5)
                    throw new InvalidOperationException("Switch round-trip failed.");
                if (loadedNovo.ButtonIcons != "PlayStation" || loadedNovo.OpeningShortcut != cfg.OpeningShortcut || loadedNovo.Keybinds[0] != 0x76)
                    throw new InvalidOperationException("Sibling novo sync failed.");
                if (loadedNovo.Keybinds[11] != 0x72 || loadedNovo.Keybinds[12] != 0x71 || loadedNovo.Keybinds[13] != 0x77 || loadedNovo.Keybinds[14] != 0x77)
                    throw new InvalidOperationException("Fight and photo keybind round-trip failed.");
                // An older file where the user already took F8 keeps that key and must still save.
                string oldIni = Path.Combine(novo, "ufc6-quit-menu.ini");
                File.WriteAllText(oldIni, "[Keybinds]\r\nScreenshotKey=0x77\r\n");
                var upgraded = OverlayConfig.Load(novo);
                if (upgraded.Keybinds[1] != 0x77 || upgraded.Keybinds[13] != 0 || upgraded.Keybinds[14] != (OverlayConfig.KeyShift | 0x77))
                    throw new InvalidOperationException("Existing keybind was displaced by a default.");
                string fork = Path.Combine(root, "kyty-fork");
                Directory.CreateDirectory(fork);
                File.WriteAllText(Path.Combine(fork, "kyty_emulator.exe"), "fixture");
                if (OverlayConfig.Load(fork).Keybinds[11] != 0x71) throw new InvalidOperationException("Plain Kyty must keep F2 for fight speed.");
                File.WriteAllText(Path.Combine(fork, "UFC6-Launcher.exe"), "fixture");
                if (OverlayConfig.Load(fork).Keybinds[11] != 0x7B) throw new InvalidOperationException("KytyPS5-UFC6 must use F12 for fight speed.");
                string other = Path.Combine(root, "other-fork"), otherIni = Path.Combine(other, "ufc6-quit-menu.ini");
                Directory.CreateDirectory(other);
                bool refused = false; try { OverlayConfig.NormalizeFolder(other); } catch (IOException) { refused = true; }
                if (!refused) throw new InvalidOperationException("A folder without a game or the overlay must be refused.");
                File.WriteAllText(Path.Combine(other, "version.dll"), "fixture"); File.WriteAllText(Path.Combine(other, "ufc6_menu_layer.dll"), "fixture");
                if (OverlayConfig.DebugLog(other)) throw new InvalidOperationException("The debug log must be off by default.");
                OverlayConfig.SetDebugLog(other, true); OverlayConfig.Load(other).SaveToFolder(other);
                if (!OverlayConfig.DebugLog(other) || !File.ReadAllText(otherIni).Contains("DebugLog=1")) throw new InvalidOperationException("Saving other settings must keep the debug log on.");
                OverlayConfig.SetDebugLog(other, false);
                if (OverlayConfig.DebugLog(other)) throw new InvalidOperationException("The debug log did not turn off.");
                OverlayConfig.SetDebugLog(root, true);
                if (!OverlayConfig.DebugLog(bin) || !OverlayConfig.DebugLog(novo)) throw new InvalidOperationException("The debug log must be set for both engines.");
                upgraded.SaveToFolder(novo);
                if (loadedBin.FpvFovDeg != 105 || Math.Abs(loadedBin.FpvPitchDeg - (-4.5f)) > 0.05f)
                    throw new InvalidOperationException("FPV INI round-trip failed.");
                if (loadedNovo.FpvPresets.Count != 1 || loadedNovo.FpvPresets[0].Name != "My Cam" || loadedNovo.FpvPresets[0].FovDeg != 98)
                    throw new InvalidOperationException("FPV preset round-trip failed.");
                string u4bin = Path.Combine(root, "ufc4", "bin");
                Directory.CreateDirectory(u4bin);
                File.WriteAllBytes(Path.Combine(u4bin, "sacredfire-game.exe"), new byte[] { 1 });
                var u4cfg = new OverlayConfig { UnlockDlcVanity = false, ReplaceOnlineTabWithParsectagon = false };
                foreach (string target in OverlayConfig.TargetFolders(Path.Combine(root, "ufc4"))) u4cfg.SaveToFolder(target);
                var loadedU4 = OverlayConfig.Load(u4bin);
                if (loadedU4.UnlockDlcVanity || loadedU4.ReplaceOnlineTabWithParsectagon || !File.Exists(Path.Combine(u4bin, "ufc4-quit-menu.ini")))
                    throw new InvalidOperationException("UFC 4 configurator INI round-trip failed.");
                File.WriteAllText(reportPath, "PASS: configurator INI/FPV round-trip and dual-engine sync.");
            } finally {
                try { Directory.Delete(root, true); } catch { }
            }
        }
    }
}
