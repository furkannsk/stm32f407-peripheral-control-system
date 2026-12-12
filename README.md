# STM32F407 Çok Aşamalı Çevre Birimi ve Kontrol Projesi

**STM32F407G-DISC1** geliştirme kartı üzerinde STM32CubeIDE ve HAL kütüphanesi kullanılarak aşama aşama geliştirilen gömülü yazılım projesidir. Proje; `HAL_Delay()` kullanmadan kesme (interrupt) ve non-blocking zamanlayıcı mimarisiyle temel çevre birimlerinin entegrasyonunu hedefler.

## Donanım ve Sistem Yapılandırması

- **Kart / MCU:** STM32F407G-DISC1 (STM32F407VGT6)
- **Sistem Saati (SYSCLK):** 168 MHz (HSE 8 MHz + PLL: M=4, N=168, P=2, Q=4)
- **Veriyolu Saatleri:** APB1 = 42 MHz (Timer = 84 MHz), APB2 = 84 MHz (Timer = 168 MHz)

### Pin Haritası

| Pin | Çevre Birimi / İşlev | Açıklama |
|---|---|---|
| `PA0` | `EXTI0` (Rising Edge) | Kullanıcı butonu (Mod 0 / Mod 1 geçişi) |
| `PA1` | `ADC1_IN1` | Potansiyometre analog girişi (0–3.3V) |
| `PD12` | `GPIO_Output` | Yeşil LED — 500 ms sistem kalp atışı (`TIM2`) |
| `PD13` | `TIM4_CH2` | Turuncu LED — 1 kHz PWM parlaklık çıkışı |
| `PD14` | `GPIO_Output` | Kırmızı LED — Çalışma modu göstergesi |

> **Donanım Notu:** Potansiyometrenin yan bacakları `3V` ve `GND` pinlerine, orta bacağı `PA1` pinine bağlanmalıdır. STM32F407 ADC girişleri maksimum 3.3V toleranslıdır.

---

## Geliştirme Aşamaları

### Aşama 1: Sistem İskeleti (Tamamlandı)
- 168 MHz HSE/PLL saat ağacı yapılandırması
- `TIM2` donanım zamanlayıcısı (`PSC = 41999`, `ARR = 999`, 2 Hz / 500 ms) ile kesme tabanlı `PD12` LED kalp atışı ve sayaç takibi
- `PA0` harici kesmesi (`EXTI0`) ile çalışma modu (`mod`) yönetimi

### Aşama 2: Analog Okuma, PWM Dimming ve Mod Kontrolü (Tamamlandı)
- **Non-blocking Zamanlama:** `HAL_GetTick()` tabanlı 20 ms (50 Hz) periyodik kontrol döngüsü
- **12-Bit ADC Okuma (`ADC1_IN1`):** 21 MHz ADC saati (`PCLK2 / 4`), 84 cycle örnekleme süresi ile tekil dönüşüm (single conversion)
- **Taşma Korumalı Ölçekleme ve Ölü Bölge (Deadzone):** `0–4095` ham ADC değeri 32-bit aritmetikle `0–999` PWM aralığına ölçeklenir; düşük seviye taban gürültüsünü bastırmak için `adcDeger <= 70` (~56 mV) eşiğinde çıkış doğrudan sıfıra çekilir
- **1 kHz Donanımsal PWM (`TIM4_CH2`):** `PSC = 83`, `ARR = 999` yapılandırması ve `__HAL_TIM_SET_COMPARE` ile `CCR2` register güncellemesi
- **Yazılımsal Debounce:** `HAL_GPIO_EXTI_Callback` içinde `HAL_GetTick()` tabanlı 200 ms mekanik ark önleme
- **Çalışma Modları:**
  - **Mod 0 (Manuel Dimming):** `PD14` sönük; `PD13` parlaklığı potansiyometre ile %0–%100 arası kontrol edilir.
  - **Mod 1 (Kilitli Test Modu):** `PD14` yanık; potansiyometre devre dışı bırakılır ve `PD13` sabit %50 (`CCR2 = 500`) parlaklıkta tutulur.

### Aşama 3: DAC – ADC Sinyal Döngüsü (Planlanıyor)
- `PA4` (`DAC_OUT1`) üzerinden analog sinyal üretimi ve ADC ile donanımsal geri okuma doğrulaması

### Aşama 4: UART Haberleşme ve Konsol Mimarisi (Planlanıyor)
- `USART2` (`PA2` / `PA3`), Ring Buffer (Circular Buffer) yapısı, struct tabanlı modüler sürücü tasarımı ve Termite üzerinden komut / 1 sn periyodik telemetri akışı

---

## Derleme ve Test

1. Projeyi **STM32CubeIDE** içine aktarın (`File -> Open Projects from File System`).
2. Projeyi derleyip (**Build**) **Debug** modunda STM32F407G-DISC1 kartına yükleyin.
3. **Live Expressions** penceresine `adcDeger`, `PwmDuty`, `mod`, `sayac` ve `ButonSonBasma` değişkenlerini ekleyerek çalışma zamanında izleyin.