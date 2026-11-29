# Operatsion tizimlar — 3-topshiriq (Erkin mavzu, C tili)

- **Talaba:** Mirzapo'latov Ma'murjon Fazliddin o'g'li  
- **Guruh:** 313-24 (Dasturiy injiniring), Variant: 09  
- **O'qituvchi:** Bekimmetova Durdona  
- **Mavzu:** UzShell — POSIX Mini Shell (`fork()`, `execvp()`, `waitpid()`, `pipe()`, `dup2()`, `sigaction()`, `/proc`)

---

## Loyiha haqida qisqa tavsif

**UzShell** — Linux muhiti uchun C (C11 / POSIX) tilida yozilgan modulli buyruqlar interpretatori (Mini Shell). Loyiha Operatsion tizimlar fanining jarayonlarni boshqarish, jarayonlararo aloqa (IPC), fayl deskriptorlarini yo'naltirish, signallarni qayta ishlash va `/proc` virtual fayl tizimi mavzularini amaliy ko'rsatadi.

### Asosiy imkoniyatlar va tizim chaqiruvlari
- **Jarayonlar hayot sikli:** `fork()`, `execvp()`, `waitpid()` yordamida tashqi dasturlarni ishga tushirish va chiqish kodini (`WEXITSTATUS`) tahlil qilish.
- **Ko'p bosqichli quvurlar (Pipelines):** `pipe()` va `dup2()` orqali istalgan uzunlikdagi buyruqlar zanjiri (masalan, `ls -1 | grep "\.c$" | sort`).
- **Kiritish/chiqarishni yo'naltirish:** `open()`, `dup2()`, `close()` orqali `<`, `>`, `>>` operatorlari.
- **Fon jarayonlari (`&`) va signallar:** `sigaction()` bilan `SIGINT` (`Ctrl+C`) ni himoyalash hamda `SIGCHLD` + `WNOHANG` orqali zombi jarayonlarning oldini olish.
- **Ichki (built-in) buyruqlar:** `cd`, `pwd`, `jobs`, `history`, `sysinfo` (`uname()` + `/proc/uptime`, `/proc/loadavg`, `/proc/meminfo`), `help`, `exit`.
- **Dinamik xotira boshqaruvi:** Barcha tokenlar, buyruqlar zanjiri, tarix va fon jarayonlari `malloc`/`calloc`/`realloc` orqali ajratiladi, `NULL` ga tekshiriladi va yakunda `free()` qilinadi.

---

## Loyiha tuzilmasi

```text
3-TOPSHIRIQ/
├── Makefile                 # Loyihani yig'ish, testlash va tozalash
├── README.md                # Loyiha hujjati va qo'llanma
├── shell.h                  # Umumiy tuzilmalar va funksiya prototiplari
├── main.c                   # Asosiy REPL sikli (interaktiv va fayl rejimi)
├── parser.c                 # Leksik tahlilchi (tokenizer) va sintaksis parser
├── executor.c               # fork, execvp, pipe, dup2, redirection va signallar
├── builtins.c               # Ichki buyruqlar (cd, pwd, jobs, history, sysinfo)
├── test/
│   └── test_commands.txt    # Avtomatlashtirilgan tekshiruv buyruqlari
└── screenshots/             # Haqiqiy Konsole terminalida olingan rasmlar
```

---

## Kompilyatsiya va ishga tushirish

`3-TOPSHIRIQ` katalogi ichida quyidagi buyruqlarni bajaring:

```bash
# Kompilyatsiya qilish (-Wall -Wextra -Werror bilan)
make

# Interaktiv rejimda ishga tushirish
./uzshell

# Avtomatik test ssenariysini ishga tushirish
make test

# Yig'ilgan fayllarni tozalash
make clean
```

---

## Ishlashidan namuna

```text
uzshell:~/.../3-TOPSHIRIQ $ sysinfo
Tizim va yadro : Linux 6.x (x86_64)
Shell PID      : 12345 (PPID: 12300)
...
uzshell:~/.../3-TOPSHIRIQ $ ls -1 | grep "\.c$" | sort
builtins.c
executor.c
main.c
parser.c
uzshell:~/.../3-TOPSHIRIQ $ exit 0
```
