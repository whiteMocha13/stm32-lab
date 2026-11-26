# TIM2_IRQHandler ve Kesme (Interrupt) Mekanizması

## İlgili Kod

```c
void TIM2_IRQHandler(void) {
    // Taşma bayrağı (UIF) kalkmış mı kontrol et
    if (TIM2->SR & TIM_SR_UIF) {
        TIM2->SR &= ~TIM_SR_UIF;      // Bayrağı sıfırla (unutulursa işlemci kilitlenir)
        GPIOC->ODR ^= GPIO_ODR_ODR13; // PC13 durumunu tersle
    }
}
```

---

## 1. `if (TIM2->SR & TIM_SR_UIF)` Koşulundaki `&` İşlemi Ne Anlama Gelir?

`TIM2->SR` (*Status Register*), zamanlayıcı içinde meydana gelen olayların durum bayraklarını tutan 16-bitlik bir kontrol panosudur:
- **Bit 0 (`UIF` - Update Interrupt Flag):** Sayaç taştığında donanım tarafından `1` yapılır.
- **Bit 1–4 (`CC1IF`–`CC4IF`):** Yakalama/karşılaştırma (*Capture/Compare*) olaylarında `1` olur.

`TIM_SR_UIF` makrosu `(1U << 0)` yani ikilik tabanda `0b0000_0000_0000_0001` değerine eşittir. Buradaki tek `&` (**Bitwise AND / Bit Düzeyinde VE**) operatörü bir **maskeleme** işlemi yapar:

- `TIM2->SR` içindeki diğer tüm bitleri `0` ile çarpıp görmezden gelir.
- Yalnızca **0. bitin (`UIF`) `1` olup olmadığını** izole eder.

**Neden bu kontrolü yapıyoruz?** `TIM2` donanımının tüm olayları tek bir ortak kesme fonksiyonuna (`TIM2_IRQHandler`) yönlendirilir. İleride `TIM2` üzerinde başka kesme kaynaklarını da açtığımızda, kesmenin gerçekten **sayaç taşmasından** kaynaklandığını doğrulamak için bu bayrağı kontrol ederiz. Sonuç `0` değilse (`true`), taşma gerçekleşmiş demektir ve `if` bloğuna girilir.

---

## 2. Bayrağı Sıfırlarken Neden `~` (Bitwise NOT) Kullanıyoruz?

```c
TIM2->SR &= ~TIM_SR_UIF;
```

Amacımız `TIM2->SR` register'ındaki **diğer bitlerin mevcut durumunu bozmadan**, yalnızca 0. biti (`UIF`) `0` yapmaktır.

1. **`TIM_SR_UIF`:** `0b0000_0000_0000_0001` (Sadece 0. bit `1`)
2. **`~TIM_SR_UIF` (`~` Bitwise NOT):** Tüm bitleri ters çevirir $\rightarrow$ `0b1111_1111_1111_1110` (Sadece 0. bit `0`, geri kalan tüm bitler `1`)
3. **`&=` (Bitwise AND ve Ata):**
  - `1` ile AND'lenen diğer tüm bitler eski değerini korur (`X & 1 = X`).
  - `0` ile AND'lenen 0. bit ise kesin olarak sıfırlanır (`X & 0 = 0`).

> **Kritik Donanım Notu:** `UIF` bayrağını donanım kendisi indirmez; yazılımla sıfırlanması gerekir. Bu satır yazılmazsa işlemci `TIM2_IRQHandler` fonksiyonundan çıktığı an NVIC kesmenin hâlâ aktif olduğunu sanır ve `main()` döngüsüne hiç dönmeden sonsuza kadar tekrar bu fonksiyona girer (program kilitlenir).

---

## 3. `PC13` Durumunu Neden Tersliyoruz (`^=`)?

```c
GPIOC->ODR ^= GPIO_ODR_ODR13;
```

`GPIOC->ODR` (*Output Data Register*), C portundaki pinlerin mevcut çıkış seviyesini (`1` = HIGH / 3.3V, `0` = LOW / 0V) tutar. `^=` (**Bitwise XOR / Özel VEYA**) operatörü, bir bitin o anki değerine bakmaksızın durumunu tersine çevirir:

- `PC13` o an `0` ise: `0 ^ 1 = 1` olur (pini HIGH yapar).
- `PC13` o an `1` ise: `1 ^ 1 = 0` olur (pini LOW yapar).
- Maskede diğer bitler `0` olduğu için porttaki diğer pinler değişmez (`X ^ 0 = X`).

**Amacı:** Her `500 ms` taşma kesmesi geldiğinde pini bir önceki durumunun tam tersine geçirerek sürekli bir kare dalga (`500 ms HIGH`, `500 ms LOW`) üretmek ve zamanlayıcının `while(1)` döngüsünü bloklamadan çalıştığını PulseView üzerinde doğrulamaktır.

---

## 4. Fonksiyonun `void` Parametre Alması Ne Anlama Gelir?

```c
void TIM2_IRQHandler(void)
```

- **Baştaki `void` (Dönüş Tipi):** Fonksiyon işini bitirdiğinde kendisini çağıran yere herhangi bir sonuç/değer döndürmeyeceğini (`return` değeri olmadığını) belirtir.
- **Parantez İçindeki `(void)` (Parametre Listesi):** Fonksiyonun dışarıdan **hiçbir argüman (girdi verisi) almadığını** kesinleştirir. C dilinde parantez içini boş bırakmak `func()` derleyiciye *"parametre sayısı belirsiz"* mesajı verirken, `func(void)` yazmak *"kesinlikle sıfır parametre alır"* kuralını koyar.

**Neden parametre almaz?** Normal fonksiyonları kod içinde biz çağırır ve içine veri göndeririz. Ancak `TIM2_IRQHandler` doğrudan **donanım (Cortex-M3 NVIC kesme denetleyicisi)** tarafından *Vector Table* üzerinden otomatik olarak çağrılır. Donanım bu atlamayı yaparken fonksiyona herhangi bir argüman aktarmadığı için imzası `void TIM2_IRQHandler(void)` olarak tanımlanır.

---

## 5. `TIM2_IRQHandler` Kod İçinde Çağrılmadan Nasıl Çalışır?

Bu fonksiyonu `main()` içinde biz çağırmayız; süre dolduğunda **donanım (`NVIC`)** işlemciyi durdurup Flash bellekteki adresine doğrudan atlar:

- **`TIM2_IRQn` Hat Numarasıdır (`28`):** `NVIC_EnableIRQ(TIM2_IRQn)` komutu, NVIC kesme denetleyicisinde `28` numaralı kesme hattının kilidini açar.
- **Vector Table ve `__weak` Eşleşmesi:** Başlangıç dosyasında (`startup_stm32f103xb.s`) Flash belleğin en başında duran **Interrupt Vector Table** listesinin `28.` sırası standart olarak `TIM2_IRQHandler` ismine ayrılmıştır ve varsayılan olarak `__weak` (zayıf) tanımlıdır. Koda birebir aynı isimle `void TIM2_IRQHandler(void)` yazdığımızda linker bu zayıf tanımı ezer ve tablonun `28.` satırına bizim fonksiyonumuzun adresini yazar.
- **Çalışma Akışı:** `TIM2` sayacı taştığında `28` numaralı IRQ sinyali yükselir $\rightarrow$ NVIC ana döngüyü (`while(1)`) dondurup mevcut durumu Stack'e kaydeder $\rightarrow$ tablodaki adresten `TIM2_IRQHandler` fonksiyonuna atlar $\rightarrow$ fonksiyon bitince Stack'teki kaydı geri yükleyip `while(1)` döngüsüne kaldığı yerden devam eder.
