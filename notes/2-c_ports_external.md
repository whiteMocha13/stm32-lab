# STM32: PC13 Pinini Çıkış (Output) Moduna Alma

Port C'nin saat sinyalini açtıktan sonra, `PC13` pininin dışarıya voltaj verebilmesi için pini **Çıkış (Output)** moduna ayarlayan kod bloğu:

```c
GPIOC->CRH &= ~(0xFU << 20);
GPIOC->CRH |=  (0x2U << 20);
```

---

## 1. C Dilinde `->` (Ok) Operatörü Nedir?

`->` operatörü, C dilinde bir `struct` (yapı) içindeki elemana **bellek adresi (pointer)** üzerinden erişmek için kullanılır.

* **Nokta (`.`) operatörü:** Elinde değişkenin kendisi varsa kullanılır (`ayar.mod`).
* **Ok (`->`) operatörü:** Elinde değişkenin bellek adresi (pointer) varsa kullanılır (`ptr->mod`). Arka planda `(*ptr).mod` işleminin kısaltmasıdır.

STM32 başlık dosyasında `GPIOC`, normal bir değişken değil; doğrudan Port C donanımının fiziksel bellek adresini (`0x40011000`) gösteren bir **pointer** olarak tanımlanmıştır:

```c
#define GPIOC ((GPIO_TypeDef *) 0x40011000)
```

`GPIOC` bir adres tuttuğu için içindeki `CRH` register'ına erişirken `GPIOC->CRH` yazımı kullanılır.

---

## 2. Neden `CRH` ve Neden `20` Bit Kaydırıyoruz?

STM32F103'te her bir pinin çalışma modunu ayarlamak için **4 bit** gerekir. Bir register 32-bit genişliğinde olduğu için tek bir kutuya en fazla $32 / 4 = 8$ pin sığar. Bu yüzden pin ayarları iki register'a bölünmüştür:

* **`CRL` (Configuration Register Low):** `PC0` – `PC7` arası pinler.
* **`CRH` (Configuration Register High):** `PC8` – `PC15` arası pinler.

**Bit konumunun hesabı:**
1. `CRH` kutusu `PC8` pini ile başlar. `PC13`, bu kutunun 5. sırasındadır ($13 - 8 = 5$).
2. Her pin 4 bit yer kapladığı için $5 \times 4 = 20$ bulunur.
3. Sonuç olarak `CRH` içindeki **20, 21, 22 ve 23. bitler** `PC13` pinini yönetir.

---


## Bitwise (Bit Düzeyinde) Operatörler

C dilinde normal mantıksal operatörler (`&&`, `||`) sayının tamamına "doğru/yanlış" olarak bakarken, **bitwise operatörler** sayıyı oluşturan her bir `0` ve `1` bitine tek tek işlem uygular. Donanım register'larında tek bir biti değiştirmek için kullanılırlar.

| Operatör | Adı | Ne İşe Yarar? | Kural |
| :--- | :--- | :--- | :--- |
| **`<<`** | **Left Shift** (Sola Kaydır) | Bitleri belirtilen adım kadar sola iter, sağda açılan boşluklara `0` doldurur. | `1 << 3` $\rightarrow$ `0001` sayısı `1000` olur. |
| **`>>`** | **Right Shift** (Sağa Kaydır) | Bitleri belirtilen adım kadar sağa iter. | `8 >> 2` $\rightarrow$ `1000` sayısı `0010` olur. |
| **`~`** | **Bitwise NOT** (Tersle) | Tüm bitleri tersine çevirir (`1`'leri `0`, `0`'ları `1` yapar). | `~1100` $\rightarrow$ `0011` |
| **`&`** | **Bitwise AND** (VE) | İki bit de `1` ise sonuç `1`, en az biri `0` ise sonuç `0` olur. **Bit sıfırlamak (silmek)** için kullanılır. | `1 & 1 = 1`<br>`1 & 0 = 0` |
| **`\|`** | **Bitwise OR** (VEYA) | İki bitten en az biri `1` ise sonuç `1` olur. **Bit yakmak (`1` yapmak)** için kullanılır. | `0 \| 1 = 1`<br>`0 \| 0 = 0` |
| **`^`** | **Bitwise XOR** (Özel VEYA) | Bitler farklıysa `1`, aynıysa `0` üretir. **Biti terslemek (toggle)** için kullanılır. | `0 ^ 1 = 1`<br>`1 ^ 1 = 0` |

> [!TIP] Atama Kısaltmaları (`&=`, `|=`, `^=`)
> Operatörün yanına `=` eklendiğinde işlem doğrudan o değişkenin/register'ın üzerine yazılır:
> * `REG |= (1U << 4);` $\rightarrow$ `REG = REG | (1U << 4);` (4. biti `1` yap, diğerlerini koru)
> * `REG &= ~(1U << 4);` $\rightarrow$ `REG = REG & ~(1U << 4);` (4. biti `0` yap, diğerlerini koru)

> [!NOTE] `0x` ve `U` İfadeleri Ne Anlama Gelir? (`1U`, `0xFU`, `0x2U`)
> Gömülü C kodlarında sayıların başına `0x`, sonuna ise `U` harfi eklenir. Bu iki işaret sayının tabanını ve bellekte nasıl yorumlanacağını belirler:
> 
> * **`0x` Ön Eki (Hexadecimal / 16'lık Taban):** Sayının onluk değil, 16'lık tabanda yazıldığını belirtir. Her bir hex basamağı tam olarak **4 bite** karşılık geldiği için bit okumayı kolaylaştırır (`0xF` = `1111`, `0x2` = `0010`).
> * **`U` Soneki (Unsigned / İşaretsiz Tam Sayı):** C dilinde sonuna bir şey yazılmayan sayılar (`1`, `0xF`) varsayılan olarak **işaretli (`signed int`)** kabul edilir ve en soldaki 31. bit sayının `+` veya `-` işaretini tutar.
>   * Eğer `1` sayısını `U` koymadan 31 bit sola kaydırırsan (`1 << 31`), `1` biti işaret bitine taşar ve C standardında **tanımsız davranış (Undefined Behavior)** oluşur; derleyici uyarı verir veya kaydırma hatalı çalışır.
>   * Sonuna **`U`** eklemek (`1U`, `0xFU`), derleyiciye *"Bu sayıyı negatif/pozitif işaretli olarak değil, 32 bitinin tamamı ham veri olan işaretsiz (unsigned) bir kalıp olarak işle"* talimatını verir.

### Neden `<<` (Sola Kaydırma) Kullanıyoruz?
32-bitlik bir sayıda sadece 20. biti `1` yapmak için `0b00000000000100000000000000000000` yazmak hem okunaksızdır hem de sıfır sayarken hata yaptırır. Bunun yerine en sağda duran `1U` (`...0001`) değerini `<< 20` ile 20 basamak sola kaydırarak tam hedeflediğimiz bite taşırız.

---

## 3. "Önce Temizle, Sonra Yaz" Kuralı

Mikrodenetleyici ilk açıldığında tüm pinler fabrika ayarı olarak `0100` (**Giriş / Floating Input**) modundadır. Eski bitleri silmeden doğrudan üzerine `|=` ile yazmaya çalışırsan bitler birbirine karışır (örneğin `0100 | 0010 = 0110` olur ve pin bambaşka bir moda geçer). Bu yüzden önce hedef 4 bit sıfırlanır, sonra yeni değer yazılır.

### 1. Adım: Önce Temizle (`GPIOC->CRH &= ~(0xFU << 20);`)

Bu satır parantez içinden dışarıya doğru 4 aşamada çalışır:

1. **`0xFU` (Maske Kalıbı):** Hexadecimal `F` sayısı ikilik tabanda yan yana dört tane `1` (`1111`) demektir; sonundaki `U` ise işaretsiz (unsigned) olduğunu belirtir. Başlangıçta en sağdaki 0–3. bitlerde durur:
   `0000 0000 0000 0000 0000 0000 0000 1111`
2. **`<< 20` (Hedefe Taşı):** `<<` operatörü bu `1111` kalıbını **20 basamak sola** kaydırır ve tam `PC13`'ü yöneten **20, 21, 22 ve 23. bitlerin** üzerine oturtur:
   `0000 0000 1111 0000 0000 0000 0000 0000`
3. **`~` (Tersine Çevir):** Başındaki `~` (NOT) operatörü tüm bitleri tersler. Hedefimiz olan 20–23. bitler `0000` olurken, diğer 28 bit `1` olur:
   `1111 1111 0000 1111 1111 1111 1111 1111`
4. **`&=` (Sadece Hedefi Sıfırla):** AND (`&`) işleminde `1` ile çarpılan bitler değişmez, `0` ile çarpılan bitler sıfırlanır. Böylece diğer 28 bite hiç dokunmadan **yalnızca 20–23. bitler `0000` yapılır**.

### 2. Adım: Sonra Yaz (`GPIOC->CRH |= (0x2U << 20);`)

1. **`0x2U` (Ayar Kodu):** Hexadecimal `2` sayısı ikilik tabanda **`0010`** demektir (STM32 kılavuzunda *General Purpose Output Push-Pull, 2 MHz* karşılığıdır).
2. **`<< 20` (Hedefe Taşı):** `<<` operatörü `0010` değerini **20 basamak sola** kaydırarak az önce temizlediğimiz 20–23. bitlerin hizasına getirir.
3. **`|=` (Üzerine Yaz):** OR (`|`) işlemiyle `0000` olan boşluğa `0010` yazılır; maskenin geri kalanı `0` olduğu için diğer 28 bitin mevcut ayarı korunur.

```text
Bit Sırası        :  23  22  21  20
-----------------------------------
Fabrika Çıkışı    :   0   1   0   0   (Giriş modu)
1. Temizle (&=)   :   0   0   0   0   (~(0xFU << 20) ile sıfırlandı)
2. Yaz (|=)       :   0   0   1   0   ((0x2U << 20) ile 0x2 yazıldı -> Çıkış modu)
```
