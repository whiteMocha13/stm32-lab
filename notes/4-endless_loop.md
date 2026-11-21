# STM32: Sonsuz Döngü ve Pin Voltajını Tersleme (`ODR`)

`PC13` pinini çıkış olarak ayarladıktan sonra, pinin voltajını sürekli `0V` ile `3.3V` arasında değiştirerek kare dalga üreten ana çalışma bloğu:

```c
while (1) {
    GPIOC->ODR ^= (1U << 13);
    delay_cycles(200000);
}
```

---

## 1. Neden Sonsuz Döngü (`while (1)`) Kullanılır?

Masaüstü bilgisayarlarda bir C programı bittiğinde `main()` fonksiyonu `return 0;` ile kontrolü işletim sistemine (Windows/Linux) geri verir. Gömülü sistemlerde (bare-metal) ise arka planda çalışan bir işletim sistemi yoktur.

* Eğer `main()` fonksiyonunun sonuna ulaşılırsa, işlemci `startup_stm32f103xb.s` dosyasındaki sonsuz bir tuzak döngüsüne (`LoopForever`) düşer veya geçersiz bellek adresine giderek **HardFault** (donanım kilitlenmesi) üretir.
* Bu nedenle mikrodenetleyici yazılımlarında ana görev her zaman `while (1)` sonsuz döngüsü içinde koşturulur.

---

## 2. `GPIOC->ODR` (Output Data Register) Nedir?

`ODR`, Port C üzerindeki fiziksel bacaklara hangi voltajın verileceğini tutan 32-bitlik çıkış veri kutusudur (fiziksel adresi: `0x4001100C`).

* **Bit Eşleşmesi:** Bu 32-bitlik register'ın sağdaki ilk **16 biti (`0`–`15`)** doğrudan Port C'nin 16 pinine (`PC0`–`PC15`) karşılık gelir; üstteki `16`–`31.` bitler kullanılmaz (reserved).
* **Voltaj Karşılığı:**
  * İlgili bit **`1`** yapılırsa fiziksel pinden **`3.3V`** (Logic HIGH) çıkar.
  * İlgili bit **`0`** yapılırsa fiziksel pin **`0V`** (Logic LOW / GND) seviyesine çekilir.

> [!NOTE] BluePill Kartındaki Dahili LED Detayı
> BluePill kartı üzerindeki yeşil LED, donanımsal olarak `3.3V` hattı ile `PC13` pini arasına ters (**Active-Low**) bağlanmıştır. Bu yüzden `PC13` biti `0` (`0V`) olduğunda LED yanar, `1` (`3.3V`) olduğunda söner.

---

## 3. `^= (1U << 13)` ile Sadece 13. Biti Terslemek (Toggle)

Pin voltajını her adımda tersine çevirmek (`0` ise `1`, `1` ise `0` yapmak) için **Bitwise XOR atama operatörü (`^=`)** kullanılır.

1. **`(1U << 13)` (Maske Oluşturma):** İşaretsiz `1` değerini 13 basamak sola kaydırarak yalnızca **13. biti `1`**, diğer 31 biti `0` olan bir maske üretir.
2. **`^=` (Bitwise XOR İşlemi):** `GPIOC->ODR = GPIOC->ODR ^ (1U << 13);` işleminin kısaltmasıdır. XOR operatörünün iki temel kuralı vardır:
   * **`1` ile XOR'lanan bit terslenir:** `0 ^ 1 = 1` ve `1 ^ 1 = 0` (13. bit her seferinde durum değiştirir).
   * **`0` ile XOR'lanan bit değişmez:** `0 ^ 0 = 0` ve `1 ^ 0 = 1` (Port C'deki diğer 15 pinin durumu bozulmaz).

```text
Bit Sırası        :  15  14  13  12  ...  0
-------------------------------------------
1. Tur ODR        :   0   0   0   1  ...  0   (PC13 = 0V)
Maske (1U << 13)  :   0   0   1   0  ...  0   (Sadece 13. bit 1)
-------------------------------------------   (^= XOR işlemi)
2. Tur ODR        :   0   0   1   1  ...  0   (PC13 = 3.3V, diğerleri aynı)
Maske (1U << 13)  :   0   0   1   0  ...  0
-------------------------------------------   (^= XOR işlemi)
3. Tur ODR        :   0   0   0   1  ...  0   (PC13 = 0V)
```

---

## 4. `delay_cycles(200000)` ve `volatile` / `__NOP()` Mantığı

İşlemci saniyede milyonlarca komut çalıştırdığı için araya bekleme koymazsak `PC13` pininin değişim hızını ne gözle seçebiliriz ne de temiz bir kare dalga inceleyebiliriz.

```c
static void delay_cycles(volatile uint32_t count) {
    while (count--) {
        __NOP();
    }
}
```

* **Blocking (Meşgul Bekleme) Gecikme:** İşlemciyi 200.000 tur boyunca boş bir döngüde oyalayarak zaman kazandırır.
* **`volatile` Anahtar Kelimesi:** C derleyicisi normalde içi boş olan bir `while` döngüsünü *"hiçbir hesaplama yapmıyor, gereksiz"* diyerek derleme sırasında tamamen siler. `volatile`, derleyiciye `count` değişkenini her adımda bellekten okuyup azaltması gerektiğini dayatır.
* **`__NOP()` (*No Operation*):** Doğrudan ARM çekirdeğinin `NOP` makine komutuna dönüşür. İşlemciye **1 saat darbesi (clock cycle)** boyunca hiçbir iş yapmadan beklemesini söyler.
