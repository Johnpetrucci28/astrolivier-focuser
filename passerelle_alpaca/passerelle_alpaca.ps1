# -------------------------------------------------------------------------------------------
# AstrOlivier Focuser - passerelle Alpaca USB
# Fait apparaitre le focuser (branche en USB) comme un focuser ASCOM Alpaca sur ce PC :
# N.I.N.A. le detecte tout seul (Equipement > Focuser > liste Alpaca), sans pilote a installer.
# Fonctionne avec toutes les versions du firmware, y compris Bluetooth (Wi-Fi coupe).
#
#   lancer : double-clic sur passerelle_alpaca.bat   (ou : powershell -ExecutionPolicy Bypass -File passerelle_alpaca.ps1)
#   options : -Port COM5   (sinon recherche automatique du focuser)   -HttpPort 32323
#
# Aucune dependance : Windows PowerShell 5.1 et .NET Framework, presents sur tout Windows 10/11.
# (c) 2026 Olivier (AstrOlivier) - licence MIT
# -------------------------------------------------------------------------------------------
#   -Service : mode invisible (voir installer.bat) : le port USB n'est pris que lorsque N.I.N.A. se connecte,
#              et il est rendu a la deconnexion ou quand N.I.N.A. est ferme.
param([string]$Port = '', [int]$HttpPort = 32323, [switch]$Service)
$ErrorActionPreference = 'Stop'

Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.IO.Ports;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading;

public class AstroFocuser {
    // ---------------- liaison serie ----------------
    readonly object io = new object();
    SerialPort sp;
    public string PortName = "";
    public volatile bool Connected = false;
    public long Pos, Target, Max = 80000;
    public bool Moving;
    public double Temp = double.NaN;
    public string LastError = "";
    DateTime lastPoll = DateTime.MinValue;

    // recherche du focuser ; plusieurs essais (la carte met ~2 s a demarrer quand on vient de la brancher)
    public static string Find() {
        for (int essai = 0; essai < 3; essai++) {
            string r = FindOnce();
            if (r != null) return r;
            Thread.Sleep(1500);
        }
        return null;
    }

    static string FindOnce() {
        foreach (string p in SerialPort.GetPortNames()) {
            AstroFocuser f = new AstroFocuser();
            try { f.Open(p); if (f.QueryOnce("?") != null) { f.Close(); return p; } } catch { }
            f.Close();
        }
        return null;
    }

    public void Open(string name) {
        lock (io) {
            if (sp != null && sp.IsOpen) return;
            sp = new SerialPort(name, 115200);
            sp.DtrEnable = false;          // pas de reset de l'ESP32 a l'ouverture
            sp.RtsEnable = false;
            sp.NewLine = "\n";
            sp.ReadTimeout = 600;
            sp.WriteTimeout = 600;
            sp.Encoding = Encoding.ASCII;
            sp.Open();
            Thread.Sleep(150);
            sp.DiscardInBuffer();
            PortName = name;
        }
    }

    public void Close() {
        lock (io) {
            Connected = false;
            try { if (sp != null) sp.Close(); } catch { }
            sp = null;
        }
    }

    // ---------------- mode service : port ouvert a la connexion, libere a la deconnexion ----------------
    public bool Service = false;
    public string PortFile = "";
    long lastReq = DateTime.UtcNow.Ticks;
    readonly object cx = new object();

    // ports des convertisseurs USB-serie des cartes ESP32 (CH340, CP210x) : on n'interroge jamais les autres appareils
    static List<string> Candidats() {
        List<string> l = new List<string>();
        List<string> presents = new List<string>(SerialPort.GetPortNames());
        foreach (string id in new string[] { "VID_1A86&PID_7523", "VID_10C4&PID_EA60" }) {
            using (Microsoft.Win32.RegistryKey k = Microsoft.Win32.Registry.LocalMachine.OpenSubKey("SYSTEM\\CurrentControlSet\\Enum\\USB\\" + id)) {
                if (k == null) continue;
                foreach (string inst in k.GetSubKeyNames()) {
                    try {
                        using (Microsoft.Win32.RegistryKey d = k.OpenSubKey(inst + "\\Device Parameters")) {
                            string n = d == null ? null : d.GetValue("PortName") as string;
                            if (n != null && presents.Contains(n) && !l.Contains(n)) l.Add(n);
                        }
                    } catch { }
                }
            }
        }
        return l;
    }

    bool Essai(string p, int fois) {
        try {
            Open(p);
            for (int i = 0; i < fois; i++) if (QueryOnce("?") != null) return true;   // la carte peut etre en train de demarrer
        } catch { }
        Fermer();
        return false;
    }

    void Fermer() { lock (io) { try { if (sp != null) sp.Close(); } catch { } sp = null; } }

    public void Connecter() {
        lock (cx) {
            if (Connected) return;
            string habituel = PortName;
            bool ok = habituel.Length > 0 && Essai(habituel, 3);
            if (!ok) foreach (string p in Candidats()) { if (p != habituel && Essai(p, 1)) { ok = true; break; } }
            if (!ok) { PortName = habituel; Log("focuser introuvable (USB debranche, ou port pris par un autre logiciel)"); throw new Exception("focuser introuvable : verifier l'USB et l'alimentation"); }
            if (PortFile.Length > 0) try { File.WriteAllText(PortFile, PortName); } catch { }
            Connected = true;
            Log("N.I.N.A. connecte, " + PortName + ", position " + Pos);
        }
    }

    public void Deconnecter(string raison) {
        lock (cx) {
            if (!Connected) return;
            Connected = false;
            if (Service) Fermer();
            Log(raison);
        }
    }

    // appele chaque seconde : N.I.N.A. interroge toutes les 2 s ; sans nouvelles depuis 60 s, il est ferme
    public void Veille() {
        if (Service && Connected && (DateTime.UtcNow.Ticks - Interlocked.Read(ref lastReq)) > 60 * TimeSpan.TicksPerSecond)
            Deconnecter("N.I.N.A. ferme : port " + PortName + " libere");
    }

    // commande avec reprise : si la liaison USB a saute, on rouvre le port et on recommence
    // (sans risque : G<n> est une position absolue, ? et STOP peuvent etre repetes)
    public string Query(string cmd) {
        lock (io) {
            for (int essai = 0; essai < 3; essai++) {
                try {
                    if (sp == null || !sp.IsOpen) { Open(PortName); Log("port " + PortName + " rouvert"); }
                    return QueryOnce(cmd);
                } catch (Exception e) {
                    Log("liaison USB coupee (" + e.Message.Trim() + "), nouvel essai");
                    try { if (sp != null) sp.Close(); } catch { }
                    sp = null;
                    Thread.Sleep(700);
                }
            }
            return null;
        }
    }

    // envoie une commande texte et lit la ligne d'etat "Pos ... | Max ..."
    string QueryOnce(string cmd) {
        lock (io) {
            sp.DiscardInBuffer();
            sp.Write(cmd + "\n");
            DateTime end = DateTime.Now.AddMilliseconds(1500);
            string err = "";
            while (DateTime.Now < end) {
                string l;
                try { l = sp.ReadLine().Trim(); } catch (TimeoutException) { continue; }
                if (l.StartsWith("ERR")) err = l.Substring(3).Trim();
                if (l.StartsWith("Pos ")) { Parse(l); LastError = err; lastPoll = DateTime.Now; return l; }
            }
            return null;
        }
    }

    void Parse(string l) {
        foreach (string part in l.Split('|')) {
            string[] kv = part.Trim().Split(new char[] { ' ' }, 2);
            if (kv.Length < 2) continue;
            string v = kv[1].Trim();
            switch (kv[0]) {
                case "Pos": Pos = long.Parse(v, CultureInfo.InvariantCulture); break;
                case "Cible": Target = long.Parse(v, CultureInfo.InvariantCulture); break;
                case "Mvt": Moving = v == "1"; break;
                case "Max": Max = long.Parse(v, CultureInfo.InvariantCulture); break;
                case "T": double t; Temp = double.TryParse(v, NumberStyles.Float, CultureInfo.InvariantCulture, out t) ? t : double.NaN; break;
            }
        }
    }

    // etat frais (au plus 200 ms)
    public void Refresh() {
        if ((DateTime.Now - lastPoll).TotalMilliseconds < 200) return;
        if (Query("?") == null && Query("?") == null) { Log("pas de reponse du focuser"); throw new Exception("le focuser ne repond pas sur " + PortName); }
    }

    public void Move(long p) {
        if (p < 0 || p > Max) throw new ArgumentOutOfRangeException("Position", "hors course 0.." + Max);
        Refresh();
        if (Moving) {                      // un mouvement en cours : on l'arrete d'abord
            Query("STOP");
            for (int i = 0; i < 40 && Moving; i++) { Thread.Sleep(100); Query("?"); }
        }
        if (Query("G" + p) == null) throw new Exception("le focuser ne repond pas");
        if (LastError.Length > 0 && !LastError.StartsWith("Hors course")) throw new InvalidOperationException(LastError);
    }

    public void Halt() { Query("STOP"); }

    // ---------------- serveur Alpaca ----------------
    public int HttpPort = 32323;
    int serverTx = 0;
    const string UID = "6f1d5a6e-4c1b-4f0e-9a3e-a57701e00001";
    TcpListener http;
    UdpClient udp;
    public volatile bool Running = true;
    // messages pour la fenetre : lus par la boucle PowerShell (les threads du serveur n'ont pas acces a PowerShell)
    public System.Collections.Concurrent.ConcurrentQueue<string> Logs = new System.Collections.Concurrent.ConcurrentQueue<string>();
    public string LogFile = "";
    readonly object lf = new object();
    public void Log(string m) {
        Logs.Enqueue(DateTime.Now.ToString("HH:mm:ss") + "  " + m);
        if (LogFile.Length > 0) lock (lf) { try { File.AppendAllText(LogFile, DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss") + "  " + m + "\r\n"); } catch { } }
    }

    public void Start() {
        http = new TcpListener(IPAddress.Any, HttpPort);
        http.Start();
        new Thread(HttpLoop) { IsBackground = true }.Start();
        try {
            udp = new UdpClient();
            udp.Client.SetSocketOption(SocketOptionLevel.Socket, SocketOptionName.ReuseAddress, true);
            udp.Client.Bind(new IPEndPoint(IPAddress.Any, 32227));
            new Thread(DiscoveryLoop) { IsBackground = true }.Start();
        } catch (Exception e) { Log("Decouverte Alpaca indisponible (port UDP 32227) : " + e.Message); }
    }

    void DiscoveryLoop() {
        byte[] reply = Encoding.ASCII.GetBytes("{\"AlpacaPort\":" + HttpPort + "}");
        while (Running) {
            try {
                IPEndPoint from = new IPEndPoint(IPAddress.Any, 0);
                byte[] b = udp.Receive(ref from);
                if (Encoding.ASCII.GetString(b).StartsWith("alpacadiscovery1")) udp.Send(reply, reply.Length, from);
            } catch { Thread.Sleep(200); }
        }
    }

    void HttpLoop() {
        while (Running) {
            TcpClient c;
            try { c = http.AcceptTcpClient(); } catch { continue; }
            ThreadPool.QueueUserWorkItem(delegate { try { Serve(c); } catch { } finally { c.Close(); } });
        }
    }

    static Dictionary<string, string> ParseQuery(string q) {
        Dictionary<string, string> d = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
        foreach (string kv in q.Split('&')) {
            if (kv.Length == 0) continue;
            int i = kv.IndexOf('=');
            string k = Uri.UnescapeDataString((i < 0 ? kv : kv.Substring(0, i)).Replace('+', ' '));
            string v = i < 0 ? "" : Uri.UnescapeDataString(kv.Substring(i + 1).Replace('+', ' '));
            d[k] = v;
        }
        return d;
    }

    static string J(string s) {
        StringBuilder b = new StringBuilder("\"");
        foreach (char ch in s) {
            if (ch == '"' || ch == '\\') b.Append('\\').Append(ch);
            else if (ch < ' ') b.Append("\\u").Append(((int)ch).ToString("x4"));
            else b.Append(ch);
        }
        return b.Append('"').ToString();
    }
    static string JB(bool v) { return v ? "true" : "false"; }

    void Serve(TcpClient c) {
        c.ReceiveTimeout = 5000;
        NetworkStream ns = c.GetStream();
        StreamReader rd = new StreamReader(ns, Encoding.ASCII);
        string req = rd.ReadLine();
        if (req == null) return;
        string[] rq = req.Split(' ');
        if (rq.Length < 2) return;
        string method = rq[0].ToUpperInvariant();
        int len = 0;
        string h;
        while ((h = rd.ReadLine()) != null && h.Length > 0) {
            if (h.StartsWith("Content-Length:", StringComparison.OrdinalIgnoreCase)) int.TryParse(h.Substring(15).Trim(), out len);
        }
        string body = "";
        if (len > 0) { char[] buf = new char[len]; int n = 0; while (n < len) { int r = rd.Read(buf, n, len - n); if (r <= 0) break; n += r; } body = new string(buf, 0, n); }
        string path = rq[1], query = "";
        int qi = path.IndexOf('?');
        if (qi >= 0) { query = path.Substring(qi + 1); path = path.Substring(0, qi); }
        Dictionary<string, string> args = ParseQuery(method == "PUT" ? body : query);
        int status; string ctype, resp;
        Handle(method, path.ToLowerInvariant().TrimEnd('/'), args, out status, out ctype, out resp);
        byte[] rb = Encoding.UTF8.GetBytes(resp);
        string head = "HTTP/1.1 " + status + (status == 200 ? " OK" : status == 404 ? " Not Found" : " Bad Request") +
                      "\r\nContent-Type: " + ctype + "\r\nContent-Length: " + rb.Length + "\r\nConnection: close\r\n\r\n";
        byte[] hb = Encoding.ASCII.GetBytes(head);
        ns.Write(hb, 0, hb.Length);
        ns.Write(rb, 0, rb.Length);
        ns.Flush();
    }

    string Reply(Dictionary<string, string> a, string valueJson, int err, string msg) {
        uint ctx = 0;
        string s;
        if (a.TryGetValue("ClientTransactionID", out s)) uint.TryParse(s, out ctx);
        int stx = Interlocked.Increment(ref serverTx);
        return "{" + (valueJson != null ? "\"Value\":" + valueJson + "," : "") +
               "\"ClientTransactionID\":" + ctx + ",\"ServerTransactionID\":" + stx +
               ",\"ErrorNumber\":" + err + ",\"ErrorMessage\":" + J(msg) + "}";
    }

    const int NOT_IMPL = 0x400, INVALID_VALUE = 0x401, NOT_CONNECTED = 0x407, INVALID_OP = 0x40B, UNSPEC = 0x500;

    void Handle(string m, string p, Dictionary<string, string> a, out int status, out string ctype, out string resp) {
        status = 200; ctype = "application/json";
        // ---- gestion Alpaca
        if (p == "/management/apiversions") { resp = Reply(a, "[1]", 0, ""); return; }
        if (p == "/management/v1/description") {
            resp = Reply(a, "{\"ServerName\":\"AstrOlivier Focuser - passerelle USB\",\"Manufacturer\":\"AstrOlivier\",\"ManufacturerVersion\":\"1.2\",\"Location\":\"USB " + PortName + "\"}", 0, "");
            return;
        }
        if (p == "/management/v1/configureddevices") {
            resp = Reply(a, "[{\"DeviceName\":\"AstrOlivier Focuser (USB)\",\"DeviceType\":\"Focuser\",\"DeviceNumber\":0,\"UniqueID\":\"" + UID + "\"}]", 0, "");
            return;
        }
        if (p == "" || p == "/setup" || p == "/setup/v1/focuser/0/setup") {
            ctype = "text/html; charset=utf-8";
            resp = "<!DOCTYPE html><html><head><meta charset=utf-8><title>AstrOlivier Focuser</title></head><body style='font-family:sans-serif;background:#0b1020;color:#e8ecf8;padding:20px'>" +
                   "<h2>AstrOlivier Focuser - passerelle Alpaca USB</h2><p>Port serie : <b>" + PortName + "</b> &nbsp; Connecte : <b>" + Connected + "</b></p>" +
                   "<p>Position <b>" + Pos + "</b> &nbsp; Max " + Max + " &nbsp; " + (Moving ? "en mouvement" : "a l'arret") + "</p>" +
                   "<p>Dans N.I.N.A. : Equipement &gt; Focuser &gt; <i>AstrOlivier Focuser (USB)</i> (Alpaca).</p></body></html>";
            return;
        }
        const string pre = "/api/v1/focuser/0/";
        if (!p.StartsWith(pre)) { status = 404; ctype = "text/plain"; resp = "inconnu : " + p; return; }
        string op = p.Substring(pre.Length);
        Interlocked.Exchange(ref lastReq, DateTime.UtcNow.Ticks);
        try {
            switch (op) {
                // ---- commun
                case "connected":
                    if (m == "PUT") {
                        string v;
                        if (!a.TryGetValue("Connected", out v)) { status = 400; ctype = "text/plain"; resp = "Connected manquant"; return; }
                        bool on = v.Equals("true", StringComparison.OrdinalIgnoreCase);
                        if (on) Connecter(); else Deconnecter("N.I.N.A. deconnecte");
                        resp = Reply(a, null, 0, ""); return;
                    }
                    resp = Reply(a, JB(Connected), 0, ""); return;
                case "connecting": resp = Reply(a, "false", 0, ""); return;
                case "connect": Connecter(); resp = Reply(a, null, 0, ""); return;
                case "disconnect": Deconnecter("N.I.N.A. deconnecte"); resp = Reply(a, null, 0, ""); return;
                case "description": resp = Reply(a, J("Focuser AstrOlivier (ESP32 + A4988) par USB"), 0, ""); return;
                case "driverinfo": resp = Reply(a, J("Passerelle Alpaca USB AstrOlivier, protocole texte du firmware"), 0, ""); return;
                case "driverversion": resp = Reply(a, J("1.2"), 0, ""); return;
                case "interfaceversion": resp = Reply(a, "3", 0, ""); return;
                case "name": resp = Reply(a, J("AstrOlivier Focuser (USB)"), 0, ""); return;
                case "supportedactions": resp = Reply(a, "[]", 0, ""); return;
                case "devicestate": resp = Reply(a, "[]", 0, ""); return;
                case "action": case "commandblind": case "commandbool": case "commandstring":
                    resp = Reply(a, null, NOT_IMPL, "non disponible"); return;
                case "absolute": resp = Reply(a, "true", 0, ""); return;
                case "tempcompavailable": resp = Reply(a, "false", 0, ""); return;
                case "tempcomp":
                    if (m == "PUT") { string v; a.TryGetValue("TempComp", out v); resp = (v != null && v.Equals("true", StringComparison.OrdinalIgnoreCase)) ? Reply(a, null, NOT_IMPL, "pas de compensation en temperature") : Reply(a, null, 0, ""); return; }
                    resp = Reply(a, "false", 0, ""); return;
                case "stepsize": resp = Reply(a, null, NOT_IMPL, "taille du pas inconnue"); return;
            }
            if (!Connected) { resp = Reply(a, null, NOT_CONNECTED, "non connecte"); return; }
            switch (op) {
                case "position": Refresh(); resp = Reply(a, Pos.ToString(CultureInfo.InvariantCulture), 0, ""); return;
                case "ismoving": Refresh(); resp = Reply(a, JB(Moving), 0, ""); return;
                case "maxstep": case "maxincrement": Refresh(); resp = Reply(a, Max.ToString(CultureInfo.InvariantCulture), 0, ""); return;
                case "temperature":
                    Refresh();
                    resp = double.IsNaN(Temp) ? Reply(a, null, NOT_IMPL, "pas de sonde de temperature") : Reply(a, Temp.ToString("0.0", CultureInfo.InvariantCulture), 0, "");
                    return;
                case "halt": Halt(); resp = Reply(a, null, 0, ""); return;
                case "move": {
                    string v; long pos;
                    if (!a.TryGetValue("Position", out v) || !long.TryParse(v, NumberStyles.Integer, CultureInfo.InvariantCulture, out pos)) { status = 400; ctype = "text/plain"; resp = "Position manquante ou invalide"; return; }
                    if (pos < 0 || pos > Max) { resp = Reply(a, null, INVALID_VALUE, "position hors course 0.." + Max); return; }
                    Move(pos); Log("aller a " + pos);
                    resp = Reply(a, null, 0, ""); return;
                }
            }
            status = 404; ctype = "text/plain"; resp = "methode inconnue : " + op;
        } catch (InvalidOperationException e) { resp = Reply(a, null, INVALID_OP, e.Message); }
        catch (ArgumentOutOfRangeException e) { resp = Reply(a, null, INVALID_VALUE, e.Message); }
        catch (Exception e) { resp = Reply(a, null, UNSPEC, e.Message); }
    }
}

// desactive la croix de la fenetre : une fermeture par erreur couperait N.I.N.A. du focuser
public static class AstroFenetre {
    [System.Runtime.InteropServices.DllImport("kernel32.dll")] static extern IntPtr GetConsoleWindow();
    [System.Runtime.InteropServices.DllImport("user32.dll")] static extern IntPtr GetSystemMenu(IntPtr h, bool revert);
    [System.Runtime.InteropServices.DllImport("user32.dll")] static extern bool DeleteMenu(IntPtr menu, uint pos, uint flags);
    public static void SansCroix() { DeleteMenu(GetSystemMenu(GetConsoleWindow(), false), 0xF060, 0); }
}
'@

$dossier = Join-Path $env:LOCALAPPDATA 'AstrOlivier'
New-Item -ItemType Directory -Force $dossier | Out-Null
$journal = Join-Path $dossier 'passerelle_alpaca.log'
if ((Test-Path $journal) -and (Get-Item $journal).Length -gt 1MB) { Move-Item $journal "$journal.ancien" -Force }

# une seule passerelle a la fois
$neuf = $false
$mutex = New-Object System.Threading.Mutex($true, "AstrOlivierPasserelle$HttpPort", [ref]$neuf)
if (-not $neuf) {
  if ($Service) { exit 0 }
  Write-Host 'La passerelle tourne deja en arriere-plan : il suffit de connecter le focuser dans N.I.N.A.' -ForegroundColor Green
  Read-Host 'Entree pour quitter'; exit 0
}

$f = New-Object AstroFocuser
$f.HttpPort = $HttpPort
$f.LogFile = $journal

if ($Service) {
  $f.Service = $true
  $f.PortFile = Join-Path $dossier 'port.txt'
  if (-not $Port -and (Test-Path $f.PortFile)) { $Port = ([IO.File]::ReadAllText($f.PortFile)).Trim() }
  $f.PortName = $Port
  try {
    $f.Start()
    $f.Log("demarrage v1.2 en arriere-plan, port habituel : $Port")
    while ($true) {
      $m = $null
      while ($f.Logs.TryDequeue([ref]$m)) { }
      $f.Veille()
      Start-Sleep -Seconds 1
    }
  } catch { $f.Log("erreur : $_") } finally { $f.Log('arret'); $f.Running = $false; $f.Close() }
  exit
}

$Host.UI.RawUI.WindowTitle = 'AstrOlivier Focuser - passerelle Alpaca USB'
Write-Host 'AstrOlivier Focuser - passerelle Alpaca USB' -ForegroundColor Cyan
if (-not $Port) {
  Write-Host 'Recherche du focuser sur les ports COM...'
  $Port = [AstroFocuser]::Find()
  if (-not $Port) { Write-Host 'Focuser introuvable : brancher l''USB (et fermer les autres logiciels qui utilisent le port), ou lancer avec -Port COMx.' -ForegroundColor Red; Read-Host 'Entree pour quitter'; exit 1 }
}
$f.PortName = $Port
$f.Open($Port)
if (-not $f.Query('?')) { Write-Host "Pas de reponse du focuser sur $Port" -ForegroundColor Red; Read-Host 'Entree pour quitter'; exit 1 }
$f.Start()
$f.Log("demarrage v1.2 sur $Port, position $($f.Pos)")
[AstroFenetre]::SansCroix()
Write-Host ("Focuser sur {0} : position {1}, course 0..{2}" -f $Port, $f.Pos, $f.Max) -ForegroundColor Green
Write-Host ("Serveur Alpaca : http://localhost:{0}   (focuser n. 0, decouverte UDP 32227)" -f $HttpPort)
Write-Host 'Dans N.I.N.A. : Equipement > Focuser > "AstrOlivier Focuser (USB)". Laisser cette fenetre ouverte (croix desactivee) ; Ctrl+C pour arreter.'
try {
  while ($true) {
    $m = $null
    while ($f.Logs.TryDequeue([ref]$m)) { Write-Host $m }
    Start-Sleep -Milliseconds 200
  }
} catch { $f.Log("erreur : $_"); throw
} finally { $f.Log('arret'); $f.Running = $false; $f.Close() }
