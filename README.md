# STM32F407 Multi-Peripheral Control, DAC-ADC Loopback & UART CLI

STM32F407VGTx (Discovery) üzerinde HAL katmanı ve STM32CubeIDE kullanılarak geliştirilmiş; kesme (interrupt) tabanlı, bloklamasız (non-blocking) zamanlamaya, özel dairesel tampona (Ring Buffer) ve yapılandırılmış UART komut satırına (CLI) sahip 4 aşamalı gömülü yazılım projesi.

## Proje Aşamaları
1. **İskelet (Clock, GPIO, Timer, EXTI):** 168 MHz sistem saati, TIM2 kesmesi ile 500 ms kalp atışı (`PD12`) ve yazılımsal debounce (200 ms) korumalı buton (`PA0`) ile mod değişimi.
2. **Analog & Güç (ADC → PWM):** `ADC1` üzerinden potansiyometre okuma, ölü bölge (deadzone) filtresi ve `TIM4 CH2` (`PD13`) üzerinden 1 kHz PWM kontrolü.
3. **Sinyal Döngüsü (DAC → ADC Doğrulama):** `DAC1` çıkışının jumper kablo ile `ADC2` girişine geri bağlanması ve hata eşiğine (`<= 150 LSB`) göre `PD15` doğrulama LED'inin sürülmesi.
4. **Konsol & Mimari (UART, Ring Buffer, CLI):** Kesme tabanlı `USART2` alımı, 128 baytlık `RingBuffer_t` kuyruğu, `UART_Ex_t` struct kapsüllemesi, canlı komut işleme ve 1 saniyelik otomatik telemetri.

## Donanım ve Sistem Özeti
- **Mikrodenetleyici / Kart:** STM32F407VG (Discovery) — SYSCLK: 168 MHz (HSE → PLL)
- **Zamanlayıcılar:**
  - `TIM2`: 500 ms kesme periyodu (2 Hz, PSC=41999, ARR=999) — `PD12` toggle ve `sayac++`
  - `TIM4 CH2`: 1 kHz PWM çıkışı (PSC=83, ARR=999, duty: `0–999`) — `PD13`
- **Analog & Kapalı Çevrim (20 ms non-blocking):**
  - `ADC1_IN1` (`PA1`, 12-bit, 84 cycle): Potansiyometre okuması (`adcDeger`)
  - **Mod 0 (Dinamik):** `dacHedef = adcDeger`, `PwmDuty = (adcDeger * 999) / 4095` (`adcDeger <= 70` ise `PwmDuty = 0`), `PD14 = LOW`
  - **Mod 1 (Sabit Referans):** `PwmDuty = 500`, `dacHedef = 2048`, `PD14 = HIGH`
  - `DAC_OUT1` (`PA4`) → `ADC2_IN8` (`PB0`): Geri okuma (`dacOkunan`), mutlak sapma `dacHata <= 150` ise `dacDurum = 1` ve `PD15 = HIGH`
- **UART & Yazılım Mimarisi:**
  - `USART2`: 115200 bps, 8N1, no flow control (`HAL_UART_Receive_IT` ile bayt bayt kesmeli alım)
  - `RingBuffer_t`: 128 baytlık dairesel tampon (`Core/Inc/ring_buffer.h`, `Core/Src/ring_buffer.c`)
  - `UART_Ex_t`: `huart`, `rx_byte`, `cmd_index`, `rx_buffer`, `cmd_buffer[32]` ve `tx_buffer[100]` alanlarını tek yapıda toplar
  - Bloklamasız `HAL_GetTick()` zamanlayıcısı ile her 1000 ms'de bir otomatik telemetri raporu ve karakter yankısı (echo)

## Pin Bağlantıları
| Çevre Birimi | STM32 Pini | Bağlantı / Görev |
| :--- | :--- | :--- |
| USART2 TX / RX | `PA2` / `PA3` | CP2102 USB-UART modülü `RXD` / `TXD` + ortak `GND` |
| ADC1 (Potansiyometre) | `PA1` | Orta bacak (dış bacaklar `3V` ve `GND`) |
| DAC1 → ADC2 Döngüsü | `PA4` → `PB0` | Doğrudan jumper kablo |
| Kullanıcı Butonu | `PA0` | Dahili USER butonu (`EXTI0`, Mod 0 / Mod 1) |
| Durum LED'leri | `PD12`, `PD13`, `PD14`, `PD15` | Heartbeat, PWM, Mod 1 göstergesi, DAC doğrulama |

> **Güvenlik Notu:** Potansiyometreyi yalnızca `3V` pinine bağlayın; `5V` beslemesi ADC pinlerine zarar verebilir. ST-LINK USB bağlıyken CP2102'nin güç pinlerini karta bağlamayın.

## Seri Port (Termite) Komutları
Terminal ayarları: **`115200 bps`, `8N1`, `no handshake`**. Komutlar küçük harfle ve satır sonu (`\r` veya `\n`) ile gönderilir:

| Komut | Açıklama | Yanıt |
| :--- | :--- | :--- |
| `mod0` | Dinamik potansiyometre kontrol moduna geçer | `MOD 0 Aktif` |
| `mod1` | Sabit referans moduna (`PWM: 500`, `DAC: 2048`) geçer | `MOD 1 Aktif` |
| `durum` | Anlık sistem telemetrisini döndürür | `MOD:... ADC:... PWM:... DAC_H:... DAC_O:...` |
| *(Diğer)* | Tanımsız giriş uyarısı | `Bilinmeyen Komut` |

## Örnek Termite Çıktısı
```text
MOD:1 ADC:4095 PWM:500 DAC_H:2048 DAC_O:2056
MOD:1 ADC:4095 PWM:500 DAC_H:2048 DAC_O:2060
mod0
MOD 0 Aktif
MOD:0 ADC:4095 PWM:999 DAC_H:4095 DAC_O:4047
MOD:0 ADC:4095 PWM:999 DAC_H:4095 DAC_O:4045
```

## Proje Dosya Yapısı
- `Gemini_Work.ioc` — STM32CubeMX donanım ve pin yapılandırması
- `Core/Src/main.c` — Uygulama döngüsü, `UART_Ex_t`, kesme callback'leri ve CLI mantığı
- `Core/Inc/ring_buffer.h` — `RingBuffer_t` veri yapısı ve fonksiyon prototipleri
- `Core/Src/ring_buffer.c` — Dairesel tampon (`Init_RB`, `Push_RB`, `Pop_RB`) gerçeklemesi

## Derleme ve Çalıştırma
1. Depoyu klonlayın ve projeyi **STM32CubeIDE** ile içe aktarın.
2. Pin bağlantılarını yukarıdaki tabloya göre tamamlayın.
3. Projeyi derleyip (**Build**) ST-LINK üzerinden STM32F407 Discovery kartına yükleyin.
4. Termite (veya benzeri seri terminal) üzerinden CP2102 COM portunu `115200 8N1` ayarlarıyla açıp resetleyin; açılışta `abcd` mesajı ve ardından saniyelik telemetri akışı başlar.
