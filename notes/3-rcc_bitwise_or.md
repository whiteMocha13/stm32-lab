# STM32: Port C'ye Elektrik (Saat Sinyali) Verme Mantığı

Mikrodenetleyiciler güç tasarrufu için ilk açıldığında içlerindeki tüm pin gruplarının (Port A, B, C...) elektriğini kesik tutar. `PC13` pinini kullanabilmek için önce **Port C'nin sigortasını açmamız** gerekir:

```c
RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
```

---

## 1. Sigorta Kutusu Analojisi (Bu Satır Ne Yapıyor?)

Çipin içini 50 odalı bir bina gibi düşün; her odanın (Port A, Port B, Port C, UART vb.) elektriği başlangıçta kapalıdır.

* **`RCC` (Ana Sigorta Kutusu):** Çipteki tüm birimlere çalışma nabzı (saat sinyali) dağıtan merkezdir. Arka planda sabit bir donanım adresini (`0x40021000`) temsil eder; adres ezberlemeyelim diye ST mühendisleri bu ismi vermiştir.
* **`->APB2ENR` (32'li Şalter Sırası):** `RCC` sigorta kutusunun içindeki bir ayar kutusudur. İçinde yan yana **32 tane aç/kapa şalteri (bit)** bulunur ve her şalter farklı bir donanıma gider.
* **`RCC_APB2ENR_IOPCEN` (4 Numaralı Şalter):** Bu 32 şalterden **4. sıradakinin** adıdır (*I/O Port C Enable*). Yani doğrudan **"Port C'nin şalteri"** demektir.

---

## 2. Neden `=` Yerine `|=` Kullanıyoruz?

En kritik nokta burasıdır. İşlemci bu 32 şaltere tek tek dokunamaz; 32'sini birden tek bir sayı olarak okur ve yazar.

* Eğer normal eşittir (`=`) kullansaydın, 4. şalteri açarken daha önceden açık olan diğer 31 şalterin tamamını sıfırlayıp kapatırdın.
* **`|=` (Bitwise OR)** operatörü şu anlama gelir: **"Diğer 31 şalterin durumuna hiç dokunma, sadece 4 numaralı şalteri `1` (AÇIK) yap."**

```text
Şalter Sırası :  ...  6   5   4   3   2   1   0
------------------------------------------------
Mevcut Durum  :  ...  0   0   0   0   1   0   0   (Örn: Port A zaten açıktı)
Maske (4. bit):  ...  0   0   0   1   0   0   0   (Sadece Port C'yi hedefle)
------------------------------------------------  (|= işlemi)
Son Durum     :  ...  0   0   0   1   1   0   0   (Port A korundu, Port C açıldı)
```

---

## 3. Arka Planda (Silikonda) Ne Oluyor?

1. **Derleyici Çevirisi:** C derleyicisi `RCC->APB2ENR` yazısını gördüğünde, arka planda çipin `0x40021018` numaralı fiziksel donanım adresine gider.
2. **Oku - Değiştir - Yaz:** İşlemci o adresteki 32 bitlik veriyi okur, 4. biti `1` yapar ve aynı adrese geri yazar.
3. **Kapının Açılması:** Bu bit `1` olduğu anda çipin içindeki fiziksel bir elektrik kapısı açılır ve **Port C** çalışmaya başlar. Artık `PC13` pinine voltaj verip LED'i yakabiliriz.
