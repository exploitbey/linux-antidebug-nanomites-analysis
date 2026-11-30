# Zararlı Yazılım Analizi ve Tersine Mühendislik: `ptrace` Anti-Debugging, `LD_PRELOAD` Kancalama, Direct Syscall ve Nanomites Çözümleme (Deobfuscation)

**Yazar:** expo  
**Repo:** https://github.com/exploitbey/linux-antidebug-nanomites-analysis

Bu laboratuvar; gelişmiş Linux zararlı yazılımlarının ve ticari ikili koruyucuların (packer/protector) dinamik ve statik analizi engellemek için kullandığı **Anti-Debugging** ve **Nanomites (`0xCC` / `INT3` dallanma sanallaştırması)** tekniklerini, ayrıca bir **Blue Team / Zararlı Yazılım Analistinin** bu korumaları **`LD_PRELOAD` dinamik bağlayıcı kancalaması** ve **Nanomite Tablo Çözücü (`nanomite_cozucu.py`)** ile nasıl etkisiz hale getirdiğini uçtan uca gösterir.

---

## Mimari ve Laboratuvar Modülleri

### 1. Klasik `PTRACE_TRACEME` Anti-Debugging
- **Dosya:** `antidebug_traceme.c`
- Linux çekirdeğinde bir sürecin aynı anda yalnızca tek bir izleyici (tracer) tarafından izlenebilmesi kuralını kullanarak GDB ve `strace` tespitini gösterir.

### 2. Blue Team Müdahalesi: `LD_PRELOAD` ile Anti-Debug Kırma
- **Dosya:** `libbypass_ptrace.c`
- `dlsym(RTLD_NEXT, "ptrace")` ile `glibc` içindeki variadic `ptrace()` fonksiyonunu kancalar ve `PTRACE_TRACEME` isteklerine sahte `0` döndürerek hedef programı GDB içinde sorunsuz analiz etmeyi sağlar.

### 3. `LD_PRELOAD` Atlatma: Inline Assembly ile Direct Syscall (`sys_ptrace = 101`)
- **Dosya:** `antidebug_direct_syscall.c`
- `libc` sarmalayıcısını tamamen devre dışı bırakıp `syscall` makine komutuyla doğrudan Ring 0 çekirdeğine çıkarak `LD_PRELOAD` kancalarını boşa çıkarır.

### 4. Nanomites Mimarisi: `0xCC` (`INT3`) Tuzakları ve Çift Süreçli `RFLAGS` Emülasyonu
- **Dosyalar:** `hedef_program.c`, `nanomite_uretici.c`, `nanomite_calistirici.c`
- Hedef uygulamanın `.nanomited` ELF bölümündeki tüm koşullu/koşulsuz dallanma talimatlarının (`je`, `jne`, `jle`, `jg`, `jmp`) ilk baytı `0xCC` (`INT3`) ile değiştirilir.
- Geri kalan baytlar Ghidra ve IDA Pro gibi disassembler'ların kontrol akışı grafiğini (CFG) bozan çöp talimatlara (junk instructions) dönüşür.
- Çalışma zamanında üst süreç (parent), çocuk süreç her `0xCC` tuzağına çarptığında `PTRACE_GETREGS` ile `EFLAGS` (`ZF`, `SF`, `OF`) bitlerini okur ve `RIP` yazmacını doğrudan doğru hedefe yönlendirir.

### 5. Blue Team Çözümü: Nanomites Deobfuscator (`nanomite_cozucu.py`)
- **Dosya:** `nanomite_cozucu.py`
- İzleyici süreçten çıkarılan `struct nanomite_t` tablosunu kullanarak ikili dosyadaki tüm `0xCC` (`INT3`) tuzaklarını orijinal `x86_64` dallanma opcode'larına (`0x74`, `0x75`, `0x7E`, `0x7F`, `0xEB`, `0x0F`) geri çevirir ve temiz bir ELF binary'si üretir.

---

## Derleme ve Test

```bash
make
```

---

## Dosyalar

| Dosya | Açıklama |
| :--- | :--- |
| `antidebug_traceme.c` | `ptrace(PTRACE_TRACEME)` ile GDB/Strace tespiti |
| `libbypass_ptrace.c` | Analistler için `LD_PRELOAD` `ptrace` bypass kütüphanesi |
| `antidebug_direct_syscall.c` | Inline ASM `syscall 101` ile `LD_PRELOAD` atlatma |
| `hedef_program.c` | Özel `.nanomited` ELF bölümüne sahip hedef uygulama |
| `nanomite_uretici.c` | Dallanmaları `0xCC` (`INT3`) ile yamayan ve tablo üreten araç |
| `nanomite_calistirici.c` | Çift süreçli `ptrace` + `EFLAGS` Nanomite çalışma zamanı motoru |
| `nanomite_cozucu.py` | Blue Team için `0xCC` Nanomite tuzaklarını temizleyen Python aracı |
| `Makefile` | Tüm modülleri derleyen yapılandırma dosyası |

---

*Bu çalışma tamamen zararlı yazılım analizi (Malware Analysis), tersine mühendislik (Reverse Engineering) ve savunma (Blue Team) araştırmaları amacıyla hazırlanmıştır.*
