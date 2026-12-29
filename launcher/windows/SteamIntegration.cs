// SPDX-License-Identifier: GPL-2.0-or-later
// UFC4MONS Steam Non-Steam Shortcut + SteamGridDB Artwork Integration (Windows .NET 4.8).
using System;
using System.IO;
using System.Net;
using System.Text;
using System.Linq;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Collections.Generic;
using System.Web.Script.Serialization;
using Microsoft.Win32;

static class SteamIntegration {
    static readonly JavaScriptSerializer Json = new JavaScriptSerializer();

    static uint Crc32(byte[] data) {
        uint crc = 0xFFFFFFFFu;
        foreach (byte b in data) {
            crc ^= b;
            for (int i = 0; i < 8; i++)
                crc = (crc & 1) != 0 ? (crc >> 1) ^ 0xEDB88320u : (crc >> 1);
        }
        return ~crc;
    }

    public static uint ComputeShortcutAppId(string exeQuoted, string appName) {
        byte[] bytes = Encoding.UTF8.GetBytes(exeQuoted + appName);
        return (Crc32(bytes) | 0x80000000u);
    }

    static string FindSteamPath() {
        try {
            using (var k = Registry.CurrentUser.OpenSubKey(@"Software\Valve\Steam")) {
                var v = k != null ? k.GetValue("SteamPath") as string : null;
                if (!string.IsNullOrEmpty(v) && Directory.Exists(v)) return v.Replace('/', '\\');
            }
        } catch {}
        foreach (string c in new[] { @"C:\Program Files (x86)\Steam", @"C:\Program Files\Steam" }) {
            if (Directory.Exists(c)) return c;
        }
        return null;
    }

    // Minimal binary VDF reader/writer for shortcuts.vdf preserving existing shortcuts intact.
    static Dictionary<string, Dictionary<string, object>> ReadShortcuts(string path) {
        var result = new Dictionary<string, Dictionary<string, object>>();
        if (!File.Exists(path)) return result;
        byte[] b = File.ReadAllBytes(path);
        int i = 0;
        Func<string> readZ = () => {
            int s = i;
            while (i < b.Length && b[i] != 0) i++;
            string str = Encoding.UTF8.GetString(b, s, i - s);
            if (i < b.Length) i++;
            return str;
        };
        if (i >= b.Length || b[i++] != 0x00) return result;
        string root = readZ(); // "shortcuts"
        if (!root.Equals("shortcuts", StringComparison.OrdinalIgnoreCase)) return result;
        while (i < b.Length && b[i] != 0x08) {
            if (b[i++] != 0x00) break;
            string idx = readZ();
            var entry = new Dictionary<string, object>(StringComparer.OrdinalIgnoreCase);
            while (i < b.Length && b[i] != 0x08) {
                byte t = b[i++];
                string key = readZ();
                if (t == 0x01) {
                    entry[key] = readZ();
                } else if (t == 0x02) {
                    if (i + 4 > b.Length) break;
                    entry[key] = BitConverter.ToUInt32(b, i);
                    i += 4;
                } else if (t == 0x00) {
                    var sub = new Dictionary<string, string>();
                    while (i < b.Length && b[i] != 0x08) {
                        byte st = b[i++];
                        string sk = readZ();
                        if (st == 0x01) sub[sk] = readZ();
                        else if (st == 0x02) { i += 4; }
                    }
                    if (i < b.Length && b[i] == 0x08) i++;
                    entry[key] = sub;
                } else break;
            }
            if (i < b.Length && b[i] == 0x08) i++;
            result[idx] = entry;
        }
        return result;
    }

    static void WriteShortcuts(string path, Dictionary<string, Dictionary<string, object>> map) {
        using (var ms = new MemoryStream()) {
            Action<string> wz = s => {
                byte[] u = Encoding.UTF8.GetBytes(s ?? "");
                ms.Write(u, 0, u.Length);
                ms.WriteByte(0);
            };
            ms.WriteByte(0x00); wz("shortcuts");
            int n = 0;
            foreach (var kv in map) {
                ms.WriteByte(0x00); wz((n++).ToString());
                foreach (var f in kv.Value) {
                    if (f.Value is uint) {
                        uint uval = (uint)f.Value;
                        ms.WriteByte(0x02); wz(f.Key);
                        byte[] ub = BitConverter.GetBytes(uval);
                        ms.Write(ub, 0, 4);
                    } else if (f.Value is Dictionary<string, string>) {
                        var sub = (Dictionary<string, string>)f.Value;
                        ms.WriteByte(0x00); wz(f.Key);
                        foreach (var sk in sub) { ms.WriteByte(0x01); wz(sk.Key); wz(sk.Value); }
                        ms.WriteByte(0x08);
                    } else {
                        ms.WriteByte(0x01); wz(f.Key); wz(f.Value != null ? f.Value.ToString() : "");
                    }
                }
                ms.WriteByte(0x08);
            }
            ms.WriteByte(0x08);
            ms.WriteByte(0x08);

            Directory.CreateDirectory(Path.GetDirectoryName(path));
            if (File.Exists(path)) {
                string bak = path + ".bak";
                if (!File.Exists(bak)) File.Copy(path, bak);
            }
            string tmp = path + ".tmp";
            File.WriteAllBytes(tmp, ms.ToArray());
            if (File.Exists(path)) File.Replace(tmp, path, null);
            else File.Move(tmp, path);
        }
    }

    static bool TryDownloadSteamGridDb(string apiKey, string gridDir, uint appId, out int downloaded) {
        downloaded = 0;
        if (string.IsNullOrWhiteSpace(apiKey)) return false;
        try {
            ServicePointManager.SecurityProtocol = (SecurityProtocolType)3072; // TLS 1.2
            using (var wc = new WebClient()) {
                wc.Headers["Authorization"] = "Bearer " + apiKey.Trim();
                wc.Headers["User-Agent"] = "UFC4MONS-Launcher/1.0";
                string sjson = wc.DownloadString("https://www.steamgriddb.com/api/v2/search/autocomplete/UFC%204");
                var root = Json.Deserialize<Dictionary<string, object>>(sjson);
                var data = root != null && root.ContainsKey("data") ? root["data"] as object[] : null;
                if (data == null || data.Length == 0) return false;
                var first = data[0] as Dictionary<string, object>;
                int gid = Convert.ToInt32(first["id"]);

                var targets = new[] {
                    new[] { "grids?dimensions=600x900", appId + "p.png" },
                    new[] { "grids?dimensions=920x430", appId + ".png" },
                    new[] { "heroes", appId + "_hero.png" },
                    new[] { "logos", appId + "_logo.png" },
                };
                foreach (var t in targets) {
                    try {
                        string ajson = wc.DownloadString("https://www.steamgriddb.com/api/v2/" + t[0].Replace("?", "/game/" + gid + "?")
                            .Replace("heroes", "heroes/game/" + gid).Replace("logos", "logos/game/" + gid));
                        var aroot = Json.Deserialize<Dictionary<string, object>>(ajson);
                        var adata = aroot != null && aroot.ContainsKey("data") ? aroot["data"] as object[] : null;
                        if (adata != null && adata.Length > 0) {
                            var img = adata[0] as Dictionary<string, object>;
                            string url = img["url"].ToString();
                            wc.DownloadFile(url, Path.Combine(gridDir, t[1]));
                            downloaded++;
                        }
                    } catch {}
                }
            }
        } catch {}
        return downloaded > 0;
    }

    static void SaveScaledCover(Image src, string dest, int w, int h, string titleText, FontFamily titleFont) {
        using (var bmp = new Bitmap(w, h))
        using (var g = Graphics.FromImage(bmp)) {
            g.InterpolationMode = InterpolationMode.HighQualityBicubic;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.Clear(Color.FromArgb(14, 15, 20));
            float scale = Math.Max((float)w / src.Width, (float)h / src.Height);
            float dw = src.Width * scale, dh = src.Height * scale;
            g.DrawImage(src, (w - dw) * 0.5f, (h - dh) * 0.5f, dw, dh);
            using (var grad = new LinearGradientBrush(new Rectangle(0, h / 2, w, h - h / 2),
                Color.FromArgb(0, 0, 0, 0), Color.FromArgb(220, 12, 12, 16), 90f))
                g.FillRectangle(grad, 0, h / 2, w, h - h / 2);
            if (!string.IsNullOrEmpty(titleText) && titleFont != null) {
                using (var f = new Font(titleFont, Math.Max(26f, w * 0.085f), FontStyle.Bold | FontStyle.Italic, GraphicsUnit.Pixel))
                using (var br = new SolidBrush(Color.FromArgb(206, 250, 10)))
                    g.DrawString(titleText, f, br, w * 0.06f, h * 0.74f);
            }
            bmp.Save(dest, System.Drawing.Imaging.ImageFormat.Png);
        }
    }

    public static string AddToSteam(string launcherExe, string dataDir, Image arenaArt, FontFamily titleFont) {
        string steam = FindSteamPath();
        if (string.IsNullOrEmpty(steam))
            throw new Exception("Steam não encontrada neste computador.");
        string userdata = Path.Combine(steam, "userdata");
        if (!Directory.Exists(userdata))
            throw new Exception("Pasta userdata da Steam não encontrada.");

        var userDirs = Directory.GetDirectories(userdata)
            .Where(d => Path.GetFileName(d).All(char.IsDigit) && Path.GetFileName(d) != "0")
            .ToArray();
        if (userDirs.Length == 0)
            throw new Exception("Nenhum perfil Steam encontrado em userdata.");

        string appName = "EA SPORTS UFC 4";
        string exeQuoted = "\"" + Path.GetFullPath(launcherExe) + "\"";
        string startDir = "\"" + Path.GetDirectoryName(Path.GetFullPath(launcherExe)) + "\"";
        uint appId = ComputeShortcutAppId(exeQuoted, appName);

        string keyPath = Path.Combine(dataDir, "steamgriddb_key.txt");
        string apiKey = File.Exists(keyPath) ? File.ReadAllText(keyPath).Trim() : Environment.GetEnvironmentVariable("STEAMGRIDDB_API_KEY");

        int profilesUpdated = 0;
        int sgdbCount = 0;
        foreach (string udir in userDirs) {
            string cfgDir = Path.Combine(udir, "config");
            string vdfPath = Path.Combine(cfgDir, "shortcuts.vdf");
            string gridDir = Path.Combine(cfgDir, "grid");
            Directory.CreateDirectory(gridDir);

            var shortcuts = ReadShortcuts(vdfPath);
            string existingKey = shortcuts.FirstOrDefault(kv =>
                kv.Value.ContainsKey("AppName") &&
                string.Equals(kv.Value["AppName"].ToString(), appName, StringComparison.OrdinalIgnoreCase)).Key;
            var tags = new Dictionary<string, string>();
            tags["0"] = "UFC4MONS";
            var entry = new Dictionary<string, object>(StringComparer.OrdinalIgnoreCase);
            entry["appid"] = appId;
            entry["AppName"] = appName;
            entry["Exe"] = exeQuoted;
            entry["StartDir"] = startDir;
            entry["icon"] = Path.GetFullPath(launcherExe);
            entry["ShortcutPath"] = "";
            entry["LaunchOptions"] = "";
            entry["IsHidden"] = 0u;
            entry["AllowDesktopConfig"] = 1u;
            entry["AllowOverlay"] = 1u;
            entry["OpenVR"] = 0u;
            entry["Devkit"] = 0u;
            entry["DevkitGameID"] = "";
            entry["LastPlayTime"] = 0u;
            entry["tags"] = tags;
            if (existingKey != null) shortcuts[existingKey] = entry;
            else shortcuts[shortcuts.Count.ToString()] = entry;
            WriteShortcuts(vdfPath, shortcuts);

            int dl;
            if (TryDownloadSteamGridDb(apiKey, gridDir, appId, out dl)) {
                sgdbCount = Math.Max(sgdbCount, dl);
            }
            // Ensure every required Steam grid slot has crisp artwork (falls back to embedded UFC4MONS art).
            string pCap = Path.Combine(gridDir, appId + "p.png");
            string pWide = Path.Combine(gridDir, appId + ".png");
            string pHero = Path.Combine(gridDir, appId + "_hero.png");
            if (!File.Exists(pCap)) SaveScaledCover(arenaArt, pCap, 600, 900, "UFC 4", titleFont);
            if (!File.Exists(pWide)) SaveScaledCover(arenaArt, pWide, 920, 430, "UFC 4", titleFont);
            if (!File.Exists(pHero)) SaveScaledCover(arenaArt, pHero, 1920, 620, "", null);
            profilesUpdated++;
        }
        return sgdbCount > 0
            ? string.Format("Adicionado à Steam ({0} perfil, {1} artes SteamGridDB). Reinicie a Steam.", profilesUpdated, sgdbCount)
            : string.Format("Adicionado à Steam ({0} perfil) com artes UFC4MONS. Para baixar do SteamGridDB, salve sua chave em steamgriddb_key.txt.", profilesUpdated);
    }
}
