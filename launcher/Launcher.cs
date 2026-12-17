// SPDX-License-Identifier: GPL-3.0-only
using System;
using System.IO;
using System.Diagnostics;
using System.Text;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using System.Security.Cryptography;
using System.Threading;
using System.Collections.Generic;

class Launcher {
    [System.Runtime.InteropServices.DllImport("user32.dll")]
    static extern bool SetProcessDPIAware();
    [System.Runtime.InteropServices.DllImport("user32.dll")]
    static extern short GetAsyncKeyState(int key);
    [System.Runtime.InteropServices.DllImport("user32.dll")]
    static extern bool ShowWindowAsync(IntPtr hwnd,int cmd);
    static bool MinimizePressed(){
        return (GetAsyncKeyState(0x11)&GetAsyncKeyState(0x10)&GetAsyncKeyState(0x7B)&0x8000)!=0;
    }
#if HOST
    const string Slot="A";
#elif CLIENT_B
    const string Slot="B";
#else
    const string Slot="C";
#endif
    static int Number=Slot[0]-'A'+1;
    const string Expected="ABA6A8825A744A78487837D78AD5992962257CE68404F639D600F11DEEA2580B";
    static string Home=AppDomain.CurrentDomain.BaseDirectory;
    static string Assets=Path.Combine(Home,"Assets");
    static string Work=Path.Combine(Home,"Pair"+Slot);
    static string Logs=Path.Combine(Home,"Logs");
    static string Log;
    static string Hash(string path){
        using(var sha=SHA256.Create())
        using(var f=File.OpenRead(path))return BitConverter.ToString(sha.ComputeHash(f)).Replace("-","");
    }
    static void Record(string msg){
        Console.WriteLine(msg);
        if(Log!=null)File.AppendAllText(Log,DateTime.Now.ToString("HH:mm:ss.fff")+" "+msg+Environment.NewLine,Encoding.ASCII);
    }
    static void Need(bool condition,string msg){if(!condition)throw new InvalidOperationException(msg);}
    static void CopyVerified(string src,string dest){
        if(!File.Exists(dest))File.Copy(src,dest,false);
        Need(Hash(src)==Hash(dest),"File differs. Close the games and move the old Instance folder aside: "+dest);
    }
    static void StageGame(string source,string destination){
        var bytes=File.ReadAllBytes(source);
        const int position=8220318;
        Need(bytes[position]==(byte)'9',"Unexpected instance identifier");
        bytes[position]=(byte)Slot[0];
        string expected=Slot=="A"?"132518F8DFAECE9F6021E66E294019A6D78F334E77C91666A4B2F6FBE24271D1" : Slot=="C"?"8B069C0D8A50784FA978CF4ADE6F25C0ED5FEFDD64FC0D17FE9374BFE6AB7BF3":"9667ABDBF34CE0089E53523A58953D82C9EE311664E49AD603A6D8941486A8AF";
        using(var sha=SHA256.Create())Need(BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-","")==expected,"Instance hash mismatch");
        if(!File.Exists(destination)){
            using(var fs=new FileStream(destination,FileMode.CreateNew,FileAccess.Write,FileShare.None))fs.Write(bytes,0,bytes.Length);
        }
        Need(Hash(destination)==expected,"Existing test executable differs. Move old Pair folder aside.");
        Record("Verified isolated instance "+Slot);
    }
    static string FindGame(bool check){
        string path=Environment.GetEnvironmentVariable("CY_EP1_DIR");
        if(String.IsNullOrWhiteSpace(path)){
            string config=Path.Combine(Home,"ep1.path");
            if(File.Exists(config))path=File.ReadAllText(config).Trim();
        }
        Need(!String.IsNullOrWhiteSpace(path),"Run prepare.cmd first or set CY_EP1_DIR.");
        if(!File.Exists(Path.Combine(path,@"Data\ra3ep1_1.0.game"))&&!check){
            Console.WriteLine("Enter your EP1 installation folder:");
            path=(Console.ReadLine()??"").Trim().Trim('"');
        }
        path=Path.GetFullPath(path);
        Need(File.Exists(Path.Combine(path,"RA3EP1_english_1.0.SkuDef")),"English EP1 1.0 configuration missing");
        return path;
    }
    static void Probe(){
        var ip=IPAddress.Parse("127.0.0."+Number);
        using(var s=new UdpClient(new IPEndPoint(ip,41872))){
            s.Client.ReceiveTimeout=80;
            byte[] hello=Encoding.ASCII.GetBytes("EP1THREE"+Slot);
            var watch=Stopwatch.StartNew();
            var seen=new HashSet<int>();
            while(watch.ElapsedMilliseconds<25000){
                for(int i=1;i<=3;++i)if(i!=Number){
                    var dst=new IPEndPoint(IPAddress.Parse("127.0.0."+i),41872);
                    try{s.Send(hello,hello.Length,dst);}catch(SocketException){}
                }
                try{
                    IPEndPoint from=null;var msg=s.Receive(ref from);
                    for(int i=1;i<=3;i++)if(i!=Number&&from.Port==41872&&from.Address.Equals(IPAddress.Parse("127.0.0."+i))&&
                        Encoding.ASCII.GetString(msg)=="EP1THREE"+(char)('A'+i-1))seen.Add(i);
                }catch(SocketException){}
                if(seen.Count==2){
                    foreach(int i in seen)for(int k=0;k<4;k++)try{
                        s.Send(hello,hello.Length,new IPEndPoint(IPAddress.Parse("127.0.0."+i),41872));
                    }catch(SocketException){}
                    Record("PASS three endpoints "+ip);return;
                }
                Thread.Sleep(40);
            }
            throw new IOException("Missing test endpoint");
        }
    }
    static void Display(string line){Console.WriteLine(line);}
    static int Run(string[] args){
        bool classic=args.Contains("--classic");
        bool solo=args.Contains("--solo")||(args.Length==0&&Number==1);
        bool versus=args.Contains("--versus");
        Need(!versus||(!classic&&!solo),"Versus needs a separate menu profile.");
        bool remote=args.Contains("--lan");
        Need(!solo||(!classic&&!remote&&!args.Contains("--duo")),"Solo uses the stock EP1 menu.");
        Need(!remote||!args.Contains("--duo"),"LAN.txt selects the LAN player count.");
        if(solo)Work=Path.Combine(Home,"Solo");
        int seats=args.Contains("--duo")?2:3;
        string[] hosts=null;
        if(remote){
            var ini=Path.Combine(Home,"LAN.txt");
            Need(File.Exists(ini),"Create out/LAN.txt using LAN.example.txt");
            hosts=File.ReadAllLines(ini).Select(x=>x.Trim()).Where(x=>x.Length>0&&!x.StartsWith("#")).ToArray();
            seats=hosts.Length;
            Need((seats==2||seats==3)&&hosts.Distinct().Count()==seats,"LAN.txt needs two or three distinct private IPv4 addresses, host first.");
            for(int i=0;i<seats;i++){
                IPAddress ip;
                Need(IPAddress.TryParse(hosts[i],out ip)&&ip.AddressFamily==AddressFamily.InterNetwork&&ip.ToString()==hosts[i],"Invalid IPv4 in LAN.txt");
                var x=ip.GetAddressBytes();
                Need(x[0]==10||(x[0]==192&&x[1]==168)||(x[0]==172&&x[1]>=16&&x[1]<=31),"Use private LAN IPv4 addresses.");
                if(i==Number-1)Need(System.Net.NetworkInformation.NetworkInterface.GetAllNetworkInterfaces()
                    .Any(n=>n.GetIPProperties().UnicastAddresses.Any(a=>a.Address.Equals(ip))),"This seat's IP does not belong to this PC. Check LAN.txt and A/B/C.");
                hosts[i]=(((uint)x[0]<<24)|((uint)x[1]<<16)|((uint)x[2]<<8)|x[3]).ToString();
            }
        }
        Need(Number<=seats,"Seat C is unavailable in a two-player room.");
        bool borderless=args.Contains("--borderless");
        bool desktop=args.Contains("--desktop");
        bool ui=args.Contains("--ui1080");
        bool fit=args.Contains("--fit-ui");
        Need(!fit||desktop,"--fit-ui requires --desktop");
        var rates=args.Where(a=>a.StartsWith("--fps")).ToArray();
        Need(rates.Length<=1&&rates.All(a=>a=="--fps=30"||a=="--fps=60"||a=="--fps=120"),"Choose one of --fps=30, --fps=60 or --fps=120");
        string fps=rates.Length>0?rates[0].Substring(6):"30";
        Need(!ui||desktop,"--ui1080 requires --desktop");
        Need(fps=="30"||desktop||borderless,"Use --desktop or --borderless with high FPS");
        bool check=args.Contains("--check")||args.Contains("--pair-check");
        string root=FindGame(check);
        string data=Path.Combine(root,"Data");
        string stage=Path.Combine(Work,"Data");
        string exe=Path.Combine(stage,"ra3ep1_1.0.game");
        string cfg=Path.Combine(Work,classic?"Classic.SkuDef":solo?"Solo.SkuDef":"CYPair.SkuDef");
        string campaign=Path.Combine(Home,"Classic_1.0.skudef");
        Need((root+Home).All(c=>c>=32&&c<=126)&&cfg.Length<210,"Use short ASCII paths");
        Need(Hash(Path.Combine(data,"ra3ep1_1.0.game"))==Expected,"This release requires EP1 1.0 (ABA6A882)");
        Directory.CreateDirectory(Work);
        Directory.CreateDirectory(Logs);
        using(var guard=new FileStream(Path.Combine(Work,"launcher.lock"),FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None)){
            Log=Path.Combine(Logs,Slot+"-"+DateTime.Now.ToString("yyyyMMdd-HHmmss-fff")+".txt");
            Record("Chiyou Alpha19.1 "+Slot);
            string[] tags={"CYSettings112","CYEnglish","CYRouter","CYSetup112","CYLobby112","CYLan"};
            if(classic)tags=new[]{"CYSettings112","CYEnglish","CYSetup112","CYLobby112"};
            if(versus)tags=new[]{"CYVersus","CYSettings112","CYEnglish","CYSetup112","CYLobby112"};
            if(solo)tags=new string[0];
            var sums=File.ReadAllLines(Path.Combine(Home,"bundle.sha256")).ToDictionary(x=>x.Substring(66),x=>x.Substring(0,64));
            foreach(var name in tags.Select(t=>t+".big").Concat(new[]{"CYPair.asi","winmm.dll"}))
                Need(sums[name]==Hash(Path.Combine(Assets,name)),"Asset mismatch "+name);
            var lines=File.ReadAllLines(Path.Combine(root,"RA3EP1_english_1.0.SkuDef"));
            Need(lines[0].ToLowerInvariant()==@"set-exe data\ra3ep1_1.0.game"&&lines[1].StartsWith("set-search-path "),"Unexpected base SKU");
            var output=new List<string>{lines[0],lines[1]};
            if(classic){
                var mounts=File.ReadAllLines(Path.Combine(Home,"classic.mounts"));
                Need(mounts.Length==7&&File.Exists(campaign),"Generate classic assets first");
                foreach(string file in mounts){
                    Need(File.Exists(file)&&file.EndsWith(".big",StringComparison.OrdinalIgnoreCase),"Missing classic package "+file);
                    output.Add("add-big "+file);
                }
                Need(Hash(mounts[0])==sums["ClassicUI.big"],"Classic UI changed");
            }
            foreach(string t in tags)output.Add("add-big "+Path.Combine(Assets,t+".big"));
            foreach(string line in lines.Skip(2)){
                if(String.IsNullOrWhiteSpace(line))continue;
                Need(line.StartsWith(@"add-big Data\"),"Unexpected base entry "+line);
                string path=Path.Combine(root,line.Substring(8));
                Need(File.Exists(path),"Missing "+path);
                output.Add("add-big "+path);
            }
            Need(output.Any(x=>x.EndsWith("MapsMultiplayer.big",StringComparison.OrdinalIgnoreCase)),"Missing multiplayer maps");
            string mapHash=Hash(Path.Combine(data,"MapsMultiplayer.big"));
            Record("MapsMultiplayer SHA256 "+mapHash);
            using(var mapLock=new Mutex(false,@"Local\ChiyouPairMapCheck16")){
                bool taken=false;
                try{
                    try{taken=mapLock.WaitOne(5000);}catch(AbandonedMutexException){taken=true;}
                    Need(taken,"Map check busy");
                    foreach(char peer in "ABC")if(peer!=Slot[0]){
                        string partner=Path.Combine(Home,"Pair"+peer,"maps.sha256");
                        if(File.Exists(partner))Need(File.ReadAllText(partner).Trim()==mapHash,"Map packs differ");
                    }
                    File.WriteAllText(Path.Combine(Work,"maps.sha256"),mapHash,Encoding.ASCII);
                }finally{if(taken)mapLock.ReleaseMutex();}
            }
            Directory.CreateDirectory(stage);
            File.WriteAllLines(cfg,output,Encoding.ASCII);
            foreach(string name in new[]{"ra3ep1_1.0.game","steam_api.dll","xinput1_3.dll"}){
                string src=Path.Combine(data,name);
                if(!solo&&name=="ra3ep1_1.0.game")StageGame(src,exe);
                else CopyVerified(src,Path.Combine(stage,name));
            }
            if(solo){
                Need(!File.Exists(Path.Combine(stage,"winmm.dll"))&&Directory.GetFiles(stage,"*.asi").Length==0,
                     "Unexpected plugin in the solo folder. Use a fresh preview directory.");
            }else{
                CopyVerified(Path.Combine(Assets,"winmm.dll"),Path.Combine(stage,"winmm.dll"));
                CopyVerified(Path.Combine(Assets,"CYPair.asi"),Path.Combine(stage,"CYPair.asi"));
                Need(Directory.GetFiles(stage,"*.asi").All(p=>new[]{"CYPair.asi"}.Contains(Path.GetFileName(p))),"Unexpected ASI in test folder");
            }
            var start=new ProcessStartInfo(exe);
            string cursorSource=Path.Combine(data,@"Data\Cursors");
            Need(Directory.Exists(cursorSource),"Missing EP1 Data/Data/Cursors");
            var cursorFiles=Directory.GetFiles(cursorSource,"*.ani");
            Need(cursorFiles.Length>0,"No animated cursors found");
            var cursorStage=Path.Combine(stage,@"Data\Cursors");
            Directory.CreateDirectory(cursorStage);
            foreach(string cursor in cursorFiles)
                CopyVerified(cursor,Path.Combine(cursorStage,Path.GetFileName(cursor)));
            string appId=Path.Combine(data,"steam_appid.txt");
            if(File.Exists(appId))CopyVerified(appId,Path.Combine(stage,"steam_appid.txt"));
            start.WorkingDirectory=stage;
            Record("Game cwd "+start.WorkingDirectory+"; verified cursors "+cursorFiles.Length);
            start.UseShellExecute=false;
            start.Arguments="-win -xres 800 -yres 600 -xpos "+(Number==1?10:Number==2?840:420)+" -ypos "+(Number==3?340:40)+" -log -config \""+cfg+"\"";
            if(remote||solo||(versus&&!args.Contains("--local")))start.Arguments="-win -xres 1024 -yres 768 -xpos 10 -ypos 40 -log -config \""+cfg+"\"";
            if(desktop){
                try{SetProcessDPIAware();}catch(EntryPointNotFoundException){}
                var area=System.Windows.Forms.Screen.PrimaryScreen.Bounds;
                int width=area.Width,height=area.Height;
                if(fit){
                    // Match the 854 x 480 Flash canvas to the nearest 16:9 mode.
                    // Retain full native resolution on standard widescreen panels.
                    if(Math.Abs(width*9-height*16)>16){
                        int units=Math.Min(width/16,height/9);
                        Need(units>=54,"The fitted UI needs at least 864x486 pixels.");
                        width=16*units;
                        height=9*units;
                    }
                    Record("Fit UI "+width+"x"+height+" origin "+((area.Width-width)/2)+","+((area.Height-height)/2));
                }
                if(ui&&height>1080){
                    width=(int)Math.Round(1080.0*width/height/2)*2;
                    height=1080;
                }
                Record("Monitor "+area.Width+"x"+area.Height+" render "+width+"x"+height);
                start.Arguments="-win -xres "+width+" -yres "+height+" -xpos "+((area.Width-width)/2)+" -ypos "+((area.Height-height)/2)+" -log -config \""+cfg+"\"";
            }
            if(classic)start.Arguments+=" -modconfig \""+campaign+"\"";
            start.EnvironmentVariables["CY_BORDERLESS"]=(borderless||desktop)?"1":"0";
            start.EnvironmentVariables["CY_DESKTOP"]=desktop?"1":"0";
            start.EnvironmentVariables["CY_FPS"]=fps;
            start.EnvironmentVariables["CY_PRESENT"]=args.Contains("--present")?"1":"0";
            Record("Display desktop="+desktop+" ui1080="+ui+" fps="+fps);
            Record("Mode "+(versus?"Versus":classic?"classic":"EP1")+" "+start.Arguments);
            start.EnvironmentVariables["CY_EP1_LAN_TEST"]=solo?"off":"alpha19";
            start.EnvironmentVariables["CY_SEATS"]=seats.ToString();
            for(int i=0;i<3;i++)start.EnvironmentVariables["CY_IPV4_"+(char)('A'+i)]=hosts!=null&&i<seats?hosts[i]:"";
            Record(solo?"SOLO stock EP1, LAN plugin disabled":"Seats "+seats+" transport "+(remote?"LAN":"loopback"));
            start.EnvironmentVariables["CY_EP1_PAIR"]=Slot;
            start.EnvironmentVariables["CY_EP1_PROFILE"]=Path.Combine(Work,"Network.ini");
            string nativeLog=Path.ChangeExtension(Log,"events.log");
            start.EnvironmentVariables["CY_EP1_LOG"]=nativeLog;
            Record("PASS checks: "+(output.Count-2)+" packages; slot "+Slot);
            if(args.Contains("--pair-check"))Probe();
            if(check)return 0;
            Record(solo?"Click Skirmish for stock single player.":versus?"Versus > Skirmish for solo, Network for LAN.":classic?"Versus > Network for LAN.":"Click Skirmish to enter LAN. A creates, guests join. Seats: "+seats);
            Record("Ctrl+Shift+F12 minimizes this instance.");
            if(!solo)Record("Event log: "+nativeLog);
            using(var game=Process.Start(start)){
                Record("PID "+game.Id);
                string fragment="";
                long position=0;
                bool ended=false,pressed=false;
                do{
                    if(File.Exists(nativeLog)){
                        using(var stream=new FileStream(nativeLog,FileMode.Open,FileAccess.Read,FileShare.ReadWrite)){
                            stream.Seek(position,SeekOrigin.Begin);
                            using(var reader=new StreamReader(stream)){
                                string text=reader.ReadToEnd();
                                position=stream.Position;
                                string[] split=(fragment+text).Split('\n');
                                fragment=split[split.Length-1];
                                for(int n=0;n<split.Length-1;n++)Display(split[n].TrimEnd('\r'));
                            }
                        }
                    }
                    if(ended)break;
                    bool down=MinimizePressed();
                    if(down&&!pressed&&!game.HasExited){
                        try{
                            game.Refresh();
                            IntPtr window=game.MainWindowHandle;
                            if(window!=IntPtr.Zero)ShowWindowAsync(window,6);
                        }catch(InvalidOperationException){}
                    }
                    pressed=down;
                    ended=game.WaitForExit(200);
                }while(true);
                if(fragment.Length>0)Display(fragment);
                Record("Exit "+game.ExitCode);
                if(!solo&&!File.Exists(nativeLog))Record("No ASI event log. Check loader or second-instance startup.");
                return game.ExitCode;
            }
        }
    }
    static int Main(string[] args){
        if(!Console.IsOutputRedirected)Console.Title="Chiyou LAN - "+Slot;
        int code;
        try{code=Run(args);}catch(Exception ex){Console.Error.WriteLine(ex.Message);if(Log!=null)File.AppendAllText(Log,ex.ToString());code=1;}
        if(args.Length==0){Console.WriteLine("Press Enter to close.");Console.ReadLine();}
        return code;
    }
}
