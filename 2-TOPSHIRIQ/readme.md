# 1-TOPSHIRIQ

## A masala
n = 18 ta butun sonli massivni malloc yordamida ajrating, [-50; 50] oraliqdagi tasodifiy sonlar bilan to'ldiring va chiqaring. Elementlarga faqat pointer arifmetikasi (*(p+i)) orqali murojaat qiling, p[i] yozuvi taqiqlanadi. Vazifa: massivni o'sish tartibida saralang (pufakchali usul, pointerlar bilan).

# 2-TOPSHIRIQ

## A masala
Foydalanuvchi kiritgan satrni dinamik xotirada saqlang (fgets + realloc yoki getline). Alohida funksiyada, faqat pointerlar yordamida (string.h dagi tayyor funksiyalarsiz) bajaring: har bir so'zni alohida teskari qiling.

# 3-TOPSHIRIQ

## A masala
3×6 o'lchamli int ** matritsani malloc bilan yarating, to'ldiring va chiqaring. Vazifa: har bir ustun o'rtachasini toping. Oxirida har bir satrni, so'ng satrlar massivini free qiling; valgrind --leak-check=full bilan xotira oqishi yo'qligini tekshiring.

---

# Kodlarni kompilyatsiya qilish va testlash

Barcha buyruqlarni loyihaning `2-TOPSHIRIQ` papkasi ichida turib bajarish mumkin.

## 1-topshiriq

### A masala
- **Kompilyatsiya qilish:**
  ```bash
  gcc 1-topshiriq/a.c -o 1-topshiriq/a
  ```
- **Ishga tushirish:**
  ```bash
  ./1-topshiriq/a
  ```
- **Xotira oqishini tekshirish (Valgrind):**
  ```bash
  valgrind --leak-check=full ./1-topshiriq/a
  ```

---

## 2-topshiriq

### A masala
- **Kompilyatsiya qilish:**
  ```bash
  gcc 2-topshiriq/a.c -o 2-topshiriq/a
  ```
- **Test orqali ishga tushirish:**
  ```bash
  ./2-topshiriq/a < test/2-topshiriq.txt
  ```
- **Test kirish ma'lumotlari (`test/2-topshiriq.txt`):**
  ```text
  Operatsion tizimlar fanidan amaliy topshiriq variant 09
  ```
- **Chiquvchi natija:**
  ```text
  Dastlabki satr: Operatsion tizimlar fanidan amaliy topshiriq variant 09
  Natijaviy satr: noistarepO ralmizit nadinaf yilama qirihspot tnirav 90
  ```
- **Xotira oqishini tekshirish (Valgrind):**
  ```bash
  valgrind --leak-check=full ./2-topshiriq/a < test/2-topshiriq.txt
  ```

---

## 3-topshiriq

### A masala
- **Kompilyatsiya qilish:**
  ```bash
  gcc 3-topshiriq/a.c -o 3-topshiriq/a
  ```
- **Ishga tushirish:**
  ```bash
  ./3-topshiriq/a
  ```
- **Xotira oqishini tekshirish (Valgrind):**
  ```bash
  valgrind --leak-check=full ./3-topshiriq/a
  ```

---

> **Eslatma:** Har bir topshiriq papkasining ichiga kirib (`cd 1-topshiriq`, `cd 2-topshiriq` yoki `cd 3-topshiriq`), o'sha papka ichidan ham ishga tushirish mumkin:
> ```bash
> ./a
> ```
