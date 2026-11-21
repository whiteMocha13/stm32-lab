# STM32: Başlık Dosyası ve Yazılımsal Gecikme (`delay_cycles`)

```c
#include "stm32f1xx.h"

static void delay_cycles(volatile uint32_t count) {
    while (count--) {
        __NOP();
    }
}
```

---

## 1. `#include "stm32f1xx.h"` (CMSIS Donanım Haritası)

ST firmasının STM32F1 ailesi için hazırladığı standart CMSIS başlık dosyasıdır. Çipin veri sayfasında (datasheet) yer alan ham hexadecimal bellek adreslerini okunabilir C `struct` ve makro tanımlarına bağlar.

---

## 2. `delay_cycles()` Fonksiyonunun Yapısı

Henüz donanım zamanlayıcıları (**Timer**) kurulmadığı için işlemciyi kaba kuvvetle boş bir döngüde oyalayarak bekleme (**blocking delay**) üretir.

* **`static`:** Fonksiyonun erişimini yalnızca tanımlandığı dosya (`main.c`) ile sınırlar; başka `.c` dosyalarından çağrılmasını engeller.
* **`uint32_t`:** İşaretsiz, kesin olarak **32-bit** genişliğinde tam sayı tipidir. Boyutu işlemci mimarisine göre değişebilen standart `int` yerine, gömülü sistemlerde bit genişliği garanti altında olan bu sabit tipler kullanılır.
* **`volatile`:** Derleyiciye *"bu değişkeni optimize etme, döngüyü boş sanıp silme ve her adımda değerini bellekten yeniden oku"* talimatı verir. `volatile` kullanılmazsa derleyici döngünün içinde anlamlı bir hesaplama görmediği için tüm fonksiyonu derleme anında çöpe atar.
* **`__NOP()` (*No Operation*):** Doğrudan ARM çekirdeğinin `NOP` assembly komutuna dönüşür. İşlemciye **1 saat darbesi (clock cycle)** boyunca hiçbir iş yapmadan beklemesini söyler.
