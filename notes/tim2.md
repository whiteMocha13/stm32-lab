## STM32F103 TIM2 (500 ms Kesme) Yapılandırma Ayarları

### Sadece Timer Kurulum Kodu
```c
RCC->APB1ENR |= RCC_APB1ENR_TIM2EN; // (1U << 0)  -> TIM2 saat hattını aç
TIM2->PSC = 799;                    //             -> Ön bölücü: 8 MHz / 800 = 10 kHz (0.1 ms/tik)
TIM2->ARR = 4999;                   //             -> Tavan değer: 5000 tik * 0.1 ms = 500 ms
TIM2->DIER |= TIM_DIER_UIE;         // (1U << 0)  -> Taşma (Update) kesmesini aktifleştir
NVIC_EnableIRQ(TIM2_IRQn);          //             -> NVIC üzerinde TIM2 kesme hattını aç
TIM2->CR1 |= TIM_CR1_CEN;           // (1U << 0)  -> Sayacı başlat
```

---

### Kullanılan Tüm Register'ların Detaylı Açıklaması

#### 1. `RCC->APB1ENR` (APB1 Peripheral Clock Enable Register)
- **Boyut:** 32-bit (`0x4002101C` adresinde yer alır).
- **Görevi:** `APB1` veri yoluna bağlı çevre birimlerinin saat (clock) sinyalini açar/kapatır.
- **İlgili Bit — `Bit 0: TIM2EN` (`RCC_APB1ENR_TIM2EN` / `1U << 0`):**
  - `0`: TIM2 saati kapalı (reset durumu, register'lara yazılan değerler işlenmez).
  - `1`: TIM2 saati aktif. Saf CMSIS başlangıç kodunda PLL aktif edilmediği için sistem dahili **`8 MHz HSI`** osilatörüyle başlar; `AHB` ve `APB1` bölücüleri `/1` konumunda olduğundan TIM2 girişine doğrudan **`8 MHz`** saat girer. *(Not: İleride PLL ayarlanıp sistem `72 MHz` ve `APB1` bölücüsü `/2` yapıldığında, STM32 saat ağacı kuralı gereği Timer girişine `×2` uygulanır ve TIM2'ye `72 MHz` girer.)*

#### 2. `TIM2->PSC` (TIM2 Prescaler Register)
- **Boyut:** 16-bit (`[15:0]`, alabileceği değer aralığı: `0` – `65535`).
- **Görevi:** Giriş saat frekansını bölerek ana sayacın (`CNT`) sayma hızını düşürür.
- **Donanım Formülü:**
  $$f_{\text{CNT}} = \frac{f_{\text{TIM2\_CLK}}}{\text{PSC} + 1}$$
- **Ayarlanan Değer (`799`):** $\frac{8.000.000}{799 + 1} = 10.000\text{ Hz}$. Sayacın her bir adımı (tik) tam **`0.1 ms`** sürer. *(Sistem 8 MHz'deyken yanlışlıkla 72 MHz varsayılıp `7199` yazılırsa sayaç 36 milyon tik sayar ve kesme süresi `4.5 saniye` olur.)*

#### 3. `TIM2->ARR` (TIM2 Auto-Reload Register)
- **Boyut:** 16-bit (`[15:0]`, alabileceği değer aralığı: `0` – `65535`).
- **Görevi:** Sayacın ulaşacağı üst sınırı (tavan değerini) belirler. Sayaç `0`'dan bu değere kadar sayar; tavana ulaştıktan sonraki ilk saat darbesinde tekrar `0`'a sıfırlanır ve bir **Update Event (Taşma Olayı)** üretir.
- **Ayarlanan Değer (`4999`):** `0`'dan `4999`'a ulaşmak **4999 tik**, `4999`'dan tekrar `0`'a sıfırlanmak (taşma anı) ise **+1 tik** sürer. Donanım formülü $\text{ARR} + 1$ şeklinde işlediği için toplamda $4999 + 1 = \mathbf{5000\text{ tik}}$ ($5000 \times 0.1\text{ ms} = \mathbf{500\text{ ms}}$) dolduğunda kesme bayrağı kalkar.

#### 4. `TIM2->CNT` (TIM2 Counter Register — Arka Plan Sayacı)
- **Boyut:** 16-bit (`[15:0]`).
- **Görevi:** Kurulumda elle değer yazmadığımız, donanımın her `0.1 ms`'de bir `0`'dan `4999`'a kadar artırdığı gerçek sayaç register'ıdır.

#### 5. `TIM2->DIER` (TIM2 DMA/Interrupt Enable Register)
- **Boyut:** 16-bit.
- **Görevi:** TIM2 içinde oluşan olayların dışarıya kesme (interrupt) veya DMA isteği üretip üretmeyeceğini belirler.
- **İlgili Bit — `Bit 0: UIE` (Update Interrupt Enable / `TIM_DIER_UIE` / `1U << 0`):**
  - `0`: Taşma kesmesi kapalı (sayaç sessizce sıfırlanır).
  - `1`: Taşma kesmesi açık (`CNT == ARR` olup sıfırlandığı an NVIC'e kesme sinyali gönderilir).

```
[ NORMAL / INTERRUPT YOLU ] (Her byte için CPU işini bırakır)
  Çevre Birimi (ADC/UART) ──► CPU Çekirdeği (Cortex-M3) ──► RAM Bellek

[ DMA YOLU ] (CPU hiç uyanmaz, sıfır yük!)
  Çevre Birimi (ADC/UART) ══════════► DMA1 Kuryesi ══════════► RAM Bellek
                                           │
                      (Sadece 1000 veri tamamlanınca tek bir zil çalar)
                                           ▼
                                   CPU Çekirdeği
```

#### 6. `NVIC` (`NVIC_EnableIRQ(TIM2_IRQn)` / `NVIC->ISER[0]`): Çekirdeğin Santral Memuru

**NVIC** (*Nested Vectored Interrupt Controller*), ST firmasının tasarladığı `TIM2` veya `GPIO` gibi bir çevre birimi değildir; doğrudan **ARM Cortex-M3 işlemci çekirdeğinin kendi içinde** bulunan donanımsal kesme yöneticisidir.

##### Ne işe yarar?
İşlemci normalde `while(1)` döngüsündeki satırları sırayla çalıştırır. Dışarıdan bir çevre birimi (*"Benim 500 ms sürem doldu!"* diyen `TIM2`, *"Bana veri geldi!"* diyen `UART` veya *"Butona basıldı!"* diyen `EXTI`) işlemcinin dikkatini çekmek istediğinde doğrudan çekirdeğe dalamaz; önce **NVIC** kapısına gelir.

İsmindeki iki kelimenin donanımsal karşılığı şudur:
- **Vectored (Vektörlü — Adres Defterli):** Eski nesil mikrodenetleyicilerde bir kesme geldiğinde işlemci tek bir ortak adrese gider ve *"Acaba kim çağırdı? TIM2 mi, UART mı?"* diye tek tek sorardı. NVIC ise her kesme kaynağına sabit bir numara verir (**`TIM2_IRQn = 28`**). 28 numaralı hattan sinyal geldiği an NVIC, Flash belleğin en başındaki **Kesme Vektör Tablosu**'nun 28. satırına bakar, orada yazılı olan `TIM2_IRQHandler` fonksiyonunun bellek adresini okur ve işlemciyi **12 saat çevrimi** içinde doğrudan o fonksiyona ışınlar.
- **Nested (İç İçe Geçebilen):** Tüm kesmelere `0` ile `15` arasında öncelik numarası verebilirsin. İşlemci düşük öncelikli bir kesmenin içindeyken daha acil (yüksek öncelikli) bir kesme gelirse, NVIC mevcut kesmeyi de durdurup acil olanı araya sokar.

##### `NVIC_EnableIRQ(TIM2_IRQn)` arka planda ne yapar?
Cortex-M3 çekirdeğinde kesme hatlarını açmak için **`ISER`** (*Interrupt Set-Enable Register*) adı verilen 32-bitlik diziler vardır:
- `NVIC->ISER[0]` $\rightarrow$ `0` ile `31` numaralı kesmeleri açar.
- `NVIC->ISER[1]` $\rightarrow$ `32` ile `63` numaralı kesmeleri açar.

`TIM2_IRQn` numarası **`28`** olduğu için `NVIC_EnableIRQ(TIM2_IRQn)` fonksiyonu aslında tek satırlık şu işlemi çalıştırır:

```c
NVIC->ISER[0] = (1U << 28);
```

*(Not: Burada `|=` yerine doğrudan `=` yazılmasının özel bir sebebi vardır: NVIC donanımında `ISER` register'ına `0` yazmak hiçbir etki yaratmaz, yalnızca `1` yazılan bit aktifleşir. Böylece diğer bitleri yanlışlıkla bozma ihtimali ortadan kalkar.)*

---

#### 7. `TIM2->CR1` (Control Register 1): Kronometrenin Kumanda Paneli

`PSC` kronometrenin hızını, `ARR` ise hedef çizgisini belirler; ancak **kronometrenin nasıl davranacağını** (ne zaman başlayacağını, yukarı mı aşağı mı sayacağını, bir kez sayıp duracağını mı yoksa sonsuza dek döneceğini mi) **`CR1`** register'ı yönetir.

16-bitlik `TIM2->CR1` register'ının içindeki kritik kontrol anahtarları şunlardır:

| Bit | Adı | Açılımı | Görevi ve Seçenekleri |
| :--- | :--- | :--- | :--- |
| **Bit 0** | **`CEN`** | Counter Enable | **Ana çalıştırma anahtarı.**<br>• `0`: Sayaç durdurulmuştur, saat darbeleri içeri giremez.<br>• `1`: Diyagramdaki `CEN` anahtarı kapanır ve `CNT` saymaya başlar. |
| **Bit 1** | **`UDIS`** | Update Disable | **Taşma olayı kilidi.**<br>• `0`: Sayaç sıfırlandığında normal taşma olayı (
