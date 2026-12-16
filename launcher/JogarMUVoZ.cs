using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using System.Net.NetworkInformation;
using System.Threading;
using System.Windows.Forms;

class JogarMU {
    static string local = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "Local");
    static Process Find(string exe) {
        foreach (var p in Process.GetProcessesByName(Path.GetFileNameWithoutExtension(exe))) {
            try { if (String.Equals(p.MainModule.FileName, exe, StringComparison.OrdinalIgnoreCase)) return p; }
            catch (System.ComponentModel.Win32Exception) {}
            catch (InvalidOperationException) {}
        }
        return null;
    }
    static bool Listening(int port, IPAddress address) {
        return IPGlobalProperties.GetIPGlobalProperties().GetActiveTcpListeners().Any(
            x => x.Port == port && x.Address.Equals(address));
    }
    static Process Start(string exe, string args, bool hidden) {
        var settings = new ProcessStartInfo(exe, args);
        settings.WorkingDirectory = Path.GetDirectoryName(exe);
        settings.UseShellExecute = !hidden;
        settings.CreateNoWindow = hidden;
        return Process.Start(settings);
    }
    static void Ensure(string exe, string args, int port, IPAddress address = null) {
        address = address ?? IPAddress.Loopback;
        var p = Find(exe);
        if (p == null) {
            if (Listening(port,address)) throw new Exception("A porta " + port + " já está ocupada.");
            p = Start(exe, args, true);
        }
        var watch = Stopwatch.StartNew();
        while (!p.HasExited && watch.Elapsed.TotalSeconds < 120) {
            if (Listening(port,address)) return;
            Thread.Sleep(400);
        }
        throw new Exception(Path.GetFileName(exe) + " não ficou disponível na porta " + port + ". Consulte os logs em " + Path.GetDirectoryName(exe));
    }
    static bool MuConnectReady(IPAddress address) {
        try {
            using(var client = new TcpClient()) {
                var connect = client.ConnectAsync(address, 44405);
                if(!connect.Wait(2000)) return false;
                var stream = client.GetStream();
                stream.ReadTimeout = 2000;
                foreach(byte expected in new byte[]{0xC1,0x04,0x00,0x01})
                    if(stream.ReadByte() != expected) return false;
                return true;
            }
        } catch(SocketException) { return false; }
          catch(IOException) { return false; }
          catch(AggregateException) { return false; }
    }

    static string Hash(string path) {
        using(var sha = System.Security.Cryptography.SHA256.Create())
        using(var file = File.OpenRead(path)) return BitConverter.ToString(sha.ComputeHash(file));
    }
    static void InstallGlow(string root, string server) {
        var folder = AppDomain.CurrentDomain.BaseDirectory;
        var src = Path.Combine(folder,@"Fontes VoZ\Teste RGB\ServidorGlow\AtualizacaoRGB");
        var gf = Path.Combine(root,@"MU VoZ SS16.1\Data\Interface\GFx");
        var game = Path.Combine(server,@"GameServer\GameServer.exe");
        var paths = new[]{game,Path.Combine(gf,"Chat.ozg"),Path.Combine(gf,"InventoryFrame.ozg"),Path.Combine(gf,"InventoryFrameTest.ozg")};
        var backup = Path.Combine(folder,@"Backups\Glow-servidor-principal-20261205-231200");
        if(paths.All(p=>Hash(p)==Hash(Path.Combine(src,Path.GetFileName(p))))) return;
        if(Process.GetProcessesByName("main").Length!=0 ||
           IPGlobalProperties.GetIPGlobalProperties().GetActiveTcpConnections().Any(c=>c.LocalEndPoint.Port==55501 && c.State==TcpState.Established))
            throw new Exception("Feche a janela do MU e abra este lançador novamente para ativar a gravação de cores.");
        foreach(var path in paths) {
            var name=Path.GetFileName(path);
            var live=Hash(path);
            if(live!=Hash(Path.Combine(backup,name)) && live!=Hash(Path.Combine(src,name))) throw new IOException("Arquivo alterado: "+name);
        }
        var proc=Find(game);
        if(proc!=null){proc.Kill();proc.WaitForExit();}
        try {
            foreach(var path in paths){
                var input=Path.Combine(src,Path.GetFileName(path));
                File.Copy(input,path,true);
                if(Hash(path)!=Hash(input)) throw new IOException("Falha ao conferir "+path);
            }
            Ensure(game,"",55501,IPAddress.Parse("192.168.56.1"));
        } catch {
            var failed=Find(game);
            if(failed!=null){failed.Kill();failed.WaitForExit();}
            foreach(var path in paths) File.Copy(Path.Combine(backup,Path.GetFileName(path)),path,true);
            Ensure(game,"",55501,IPAddress.Any);
            throw;
        }
    }
    [STAThread]
    static void Main() {
        bool owner;
        using (var mutex = new Mutex(true, "MuS16VoZLauncher", out owner)) {
            if (!owner) return;
            try {
                string db = Path.Combine(local, "mysql-5.7.44-winx64");
                Ensure(Path.Combine(db,"bin","mysqld.exe"), "--defaults-file=\"" + Path.Combine(db,"my.ini") + "\"",33317);
                string root = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "Season16-VoZ");
                var check = new ProcessStartInfo(Path.Combine(db,"bin","mysql.exe"), "--defaults-extra-file=\"" + Path.Combine(db,"local-admin.ini") + "\" --ssl-mode=DISABLED --connect-timeout=2 -e \"SELECT 1\"");
                check.UseShellExecute = false;
                check.CreateNoWindow = true;
                var timer = Stopwatch.StartNew();
                while (true) {
                    using (var query = Process.Start(check)) {
                        query.WaitForExit();
                        if (query.ExitCode == 0) break;
                    }
                    if (timer.Elapsed.TotalSeconds >= 120) throw new Exception("O banco local ainda nao responde.");
                    Thread.Sleep(800);
                }
                string server = Path.Combine(root,"Release");
                Ensure(Path.Combine(server,"ConnectServer","ConnectServer.exe"),"",44405);
                var localProxy = IPAddress.Parse("192.168.56.1");
                if(!MuConnectReady(localProxy))
                    Ensure(Path.Combine(root,"ConexaoLocal.exe"),"",44405,localProxy);
                Ensure(Path.Combine(server,"ServerLink","ServerLink.exe"),"",56555);
                Ensure(Path.Combine(server,"LoginServer","LoginServer.exe"),"",45417);
                InstallGlow(root,server);
                Ensure(Path.Combine(server,"GameServer","GameServer.exe"),"",55501,IPAddress.Parse("192.168.56.1"));
                string client = Path.Combine(root,"MU VoZ SS16.1","main.exe");
                if (Find(client) == null) {
                    string pending = Path.Combine(Path.GetDirectoryName(client), "main.luvas-preparado");
                    if (File.Exists(pending)) {
                        using (var hash = System.Security.Cryptography.SHA256.Create()) {
                            string original;
                            string updated;
                            using (var input = File.OpenRead(client))
                                original = BitConverter.ToString(hash.ComputeHash(input)).Replace("-", "");
                            using (var input = File.OpenRead(pending))
                                updated = BitConverter.ToString(hash.ComputeHash(input)).Replace("-", "");
                            if (original != "63CE7482CC96147FADD255A6BA253B7633BC1A69BBEEC73677927A534E780AE3" ||
                                updated != "5E51536D8398B9DAFD095DBC4B78327F461BE2BD65D3C9396A978DA404EB5634")
                                throw new IOException("Os arquivos do cliente mudaram. Confira a atualização da luva.");
                        }
                        File.Replace(pending, client, null);
                    }
                    Start(client,"",false);
                }
            } catch(Exception e) {
                MessageBox.Show(e.Message,"MU Local",MessageBoxButtons.OK,MessageBoxIcon.Error);
            }
        }
    }
}

