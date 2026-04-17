import os, sys, ctypes, base64, shutil, time, traceback, random, string
from datetime import datetime

class C:
    R = '\033[0m'; RD = '\033[91m'; GR = '\033[92m'; YL = '\033[93m'
    BL = '\033[94m'; PR = '\033[95m'; CY = '\033[96m'; BD = '\033[1m'

def clear(): os.system('cls' if os.name == 'nt' else 'clear')

def pr(msg, s="i"):
    icons = {"i": f"{C.BL}[*]", "o": f"{C.GR}[+]", "e": f"{C.RD}[-]", "w": f"{C.YL}[!]"}
    print(f"{icons.get(s, icons['i'])} {msg}{C.R}")

def is_admin():
    try: return ctypes.windll.shell32.IsUserAnAdmin()
    except: return False

def log_err(msg):
    try:
        with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "log.txt"), "a") as f:
            f.write(f"[{datetime.now()}] {msg}\n")
    except: pass

def rnd_name(n=8):
    """Rastgele isim olustur"""
    return ''.join(random.choices(string.ascii_lowercase + string.digits, k=n))

def get_dll_path():
    """DLL gizli konum - Windows sistem dosyasi gibi gorunur"""
    return os.path.join(os.environ.get('WINDIR', 'C:\\Windows'), 'System32', 'wbem', 'en-US', 'mofcomp.dll.mui')

def get_cfg_path():
    """Config - normal uygulama gibi gorunur"""
    appdata = os.environ.get('APPDATA', '')
    return os.path.join(appdata, 'Microsoft', 'Windows', 'GameConfig', 'settings.dat')

def load_b64(fn):
    try:
        fp = os.path.join(os.path.dirname(os.path.abspath(__file__)), fn)
        if os.path.exists(fp):
            with open(fp, 'r') as f: return f.read().strip()
    except Exception as e: log_err(f"B64 err ({fn}): {e}")
    return None

def install():
    clear()
    print(f"\n{C.PR}{C.BD}  CLINE Installer v2.0{C.R}\n")
    pr("Baslatiliyor...", "i")
    
    pr("Veriler yukleniyor...", "i")
    ldr = load_b64("loader_b64.txt")
    dll = load_b64("cheat_b64.txt")
    
    if not ldr:
        pr("loader_b64.txt bulunamadi!", "e")
        return False
    if not dll:
        pr("cheat_b64.txt bulunamadi!", "e")
        return False
    pr("Veriler yuklendi", "o")
    
    print(f"\n{C.CY}Hedef EXE dosyasini secin:{C.R}\n")
    
    try:
        import tkinter as tk
        from tkinter import filedialog
        root = tk.Tk()
        root.withdraw()
        root.attributes('-topmost', True)
        exe = filedialog.askopenfilename(title="EXE Sec", filetypes=[("Executable", "*.exe")])
        root.destroy()
    except:
        exe = input(f"{C.CY}EXE yolu: {C.R}").strip().strip('"')
    
    if not exe or not os.path.exists(exe):
        pr("Gecersiz dosya!", "e")
        return False
    pr(f"Secilen: {exe}", "o")
    
    pr("Yedekleniyor...", "i")
    bak_name = "." + rnd_name(12)
    bak = os.path.join(os.path.dirname(exe), bak_name)
    try:
        if os.path.exists(bak): os.remove(bak)
        shutil.copy2(exe, bak)
        ctypes.windll.kernel32.SetFileAttributesW(bak, 0x02)
        pr("Yedeklendi", "o")
    except Exception as e:
        pr(f"Yedekleme hatasi: {e}", "e")
        log_err(f"Backup err: {e}")
        return False
    
    pr("Kuruluyor...", "i")
    try:
        with open(exe, 'wb') as f:
            f.write(base64.b64decode(ldr))
        pr("Kuruldu", "o")
    except Exception as e:
        pr(f"Kurulum hatasi: {e}", "e")
        if os.path.exists(bak): shutil.copy2(bak, exe)
        return False
    
    pr("Modul kuruluyor...", "i")
    dll_path = get_dll_path()
    try:
        dll_dir = os.path.dirname(dll_path)
        if not os.path.exists(dll_dir): os.makedirs(dll_dir)
        with open(dll_path, 'wb') as f:
            f.write(base64.b64decode(dll))
        pr("Modul kuruldu", "o")
    except Exception as e:
        pr(f"Modul hatasi: {e}", "e")
        if os.path.exists(bak): shutil.copy2(bak, exe)
        return False
    
    pr("Ayarlar kaydediliyor...", "i")
    try:
        cfg = get_cfg_path()
        cfg_dir = os.path.dirname(cfg)
        if not os.path.exists(cfg_dir): os.makedirs(cfg_dir)
        with open(cfg, 'w') as f:
            f.write(f"e={exe}\nb={bak}\nd={dll_path}\n")
        pr("Ayarlar kaydedildi", "o")
    except Exception as e:
        pr(f"Ayar hatasi: {e}", "w")
    
    print(f"\n{C.GR}{C.BD}  KURULUM BASARILI!{C.R}\n")
    print(f"{C.CY}Hedef: {exe}{C.R}")
    print(f"{C.YL}Kaldirmak icin tekrar calistirin.{C.R}\n")
    return True

def uninstall():
    clear()
    print(f"\n{C.PR}{C.BD}  CLINE Uninstaller{C.R}\n")
    pr("Kaldiriliyor...", "i")
    
    cfg = get_cfg_path()
    if not os.path.exists(cfg):
        pr("Kurulum bulunamadi!", "w")
        return False
    
    data = {}
    try:
        with open(cfg, 'r') as f:
            for line in f:
                if '=' in line:
                    k, v = line.strip().split('=', 1)
                    data[k] = v
    except Exception as e:
        pr(f"Config okunamadi: {e}", "e")
        return False
    
    exe = data.get('e', '')
    bak = data.get('b', '')
    dll = data.get('d', '')
    
    if bak and os.path.exists(bak):
        pr("Geri yukleniyor...", "i")
        try:
            ctypes.windll.kernel32.SetFileAttributesW(bak, 0x80)
            if exe and os.path.exists(exe): os.remove(exe)
            shutil.copy2(bak, exe)
            os.remove(bak)
            pr("Geri yuklendi", "o")
        except Exception as e:
            pr(f"Geri yukleme hatasi: {e}", "e")
    
    if dll and os.path.exists(dll):
        pr("Modul siliniyor...", "i")
        try:
            os.remove(dll)
            pr("Modul silindi", "o")
        except Exception as e:
            pr(f"Modul silinemedi: {e}", "w")
    
    pr("Temizleniyor...", "i")
    try:
        os.remove(cfg)
        cfg_dir = os.path.dirname(cfg)
        if os.path.exists(cfg_dir) and not os.listdir(cfg_dir):
            os.rmdir(cfg_dir)
        pr("Temizlendi", "o")
    except: pass
    
    print(f"\n{C.GR}{C.BD}  KALDIRMA BASARILI!{C.R}\n")
    return True

def main():
    if not is_admin():
        pr("Yonetici olarak calistirin!", "e")
        ctypes.windll.shell32.ShellExecuteW(None, "runas", sys.executable, " ".join(sys.argv), None, 1)
        sys.exit(0)
    
    try:
        clear()
        print(f"\n{C.PR}{C.BD}  CLINE Installer v2.0{C.R}\n")
        
        cfg = get_cfg_path()
        installed = os.path.exists(cfg)
        
        if installed:
            print(f"{C.YL}Kurulu durumda.{C.R}\n")
            print(f"{C.CY}[1]{C.R} Kaldir")
            print(f"{C.CY}[2]{C.R} Yeniden Kur")
            print(f"{C.CY}[3]{C.R} Cikis\n")
            c = input(f"{C.PR}Secim: {C.R}").strip()
            
            if c == "1": uninstall()
            elif c == "2": uninstall(); time.sleep(0.5); install()
            elif c == "3": sys.exit(0)
        else:
            print(f"{C.CY}[1]{C.R} Kur")
            print(f"{C.CY}[2]{C.R} Cikis\n")
            c = input(f"{C.PR}Secim: {C.R}").strip()
            
            if c == "1": install()
            elif c == "2": sys.exit(0)
        
        input(f"\n{C.CY}Enter'a basin...{C.R}")
        
    except Exception as e:
        log_err(f"Hata: {e}\n{traceback.format_exc()}")
        input(f"{C.RD}Hata! Enter'a basin...{C.R}")

if __name__ == "__main__":
    main()
