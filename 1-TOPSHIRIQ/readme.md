# 1-TOPSHIRIQ

## A masala
Ikki matritsani ko'paytiring (A: n×m, B: m×k); o'lchamlar mos kelmasa, xabar chiqaring.

## B masala
Matritsalar bir o'lchamli massivda saqlansin (`int a[MAX * MAX]`). Ko'paytirish funksiyasi ularni `const int *a` ko'rinishida olsin va elementlarga `a[i * m + j]` orqali murojaat qilsin (`m` — A ning ustunlar soni).

# 2-TOPSHIRIQ

## A masala
Kiritilgan satrni so'zlarga ajratib, har bir so'zni alohida ajratilgan xotirada `char **` massivga saqlang.

---

# Kodlarni kompilyatsiya qilish va testlash

Barcha buyruqlarni loyihaning `1-TOPSHIRIQ` papkasi ichida turib bajarish mumkin.

## 1-topshiriq

### A masala
- **Kompilyatsiya qilish:**
  ```bash
  gcc 1-topshiriq/a.c -o 1-topshiriq/a
  ```
- **Test orqali ishga tushirish:**
  ```bash
  ./1-topshiriq/a < test/1-topshiriq.txt
  ```
- **Test kirish ma'lumotlari (`test/1-topshiriq.txt`):**
  ```text
  2 3 2
  1 2 3
  4 5 6
  7 8
  9 1
  2 3
  ```
- **Chiquvchi natija:**
  ```text
  31 19 
  85 55 
  ```

---

### B masala
- **Kompilyatsiya qilish:**
  ```bash
  gcc 1-topshiriq/b.c -o 1-topshiriq/b
  ```
- **Test orqali ishga tushirish:**
  ```bash
  ./1-topshiriq/b < test/1-topshiriq.txt
  ```
- **Test kirish ma'lumotlari (`test/1-topshiriq.txt`):**
  ```text
  2 3 2
  1 2 3
  4 5 6
  7 8
  9 1
  2 3
  ```
- **Chiquvchi natija:**
  ```text
  31 19 
  85 55 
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
  Operatsion tizimlar fanidan laboratoriya mashguloti
  ```
- **Chiquvchi natija:**
  ```text
  Operatsion
  tizimlar
  fanidan
  laboratoriya
  mashguloti
  ```

---

> **Eslatma:** Har bir topshiriq papkasining ichiga kirib (`cd 1-topshiriq` yoki `cd 2-topshiriq`), o'sha papka ichidagi test fayli bilan ham ishga tushirish mumkin:
> ```bash
> ./a < test/test.txt
> ```