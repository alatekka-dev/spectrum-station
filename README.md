<div dir="rtl">

# 📡 محطة رصد الطيف

لوحة ESP32-S3 واحدة تكشف شبكات Wi‑Fi وأجهزة Bluetooth وخلايا LTE وريموتات 433 MHz، **بدون أي قطعة إضافية**. تستقبل فقط ولا ترسل.

### [⚡ ثبّت من المتصفح](https://alatekka.com/project/spectrum-station) · [📡 افتح الواجهة](https://alatekka.com/spectrum-station)

![مسح حقيقي للطيف من لوحة ESP32-S3](docs/images/survey.jpg)

## صفحة المشروع في الموقع

![صفحة محطة رصد الطيف في موقع على تكّة](docs/images/project-page.jpg)

## ماذا تفعل

| | |
|---|---|
| 📊 مسح الطيف | من 1842 إلى 2850 MHz بالمتوسط وأعلى قيمة، ومراقبة أي تردد بضغطة |
| 📶 Wi‑Fi وBluetooth | شبكات 2.4 GHz والأجهزة القريبة مع القوة والبحث |
| 🗼 خلايا LTE | رقم الخلية وترددها وعرضها من إشاراتها العامة |
| 🔑 ريموتات وحساسات 433 | رصد النبضات وقراءة الأكواد الثابتة وبعض حساسات الإطارات |
| 🛸 هوية الدرونات | بث Remote ID المعياري (لم يُجرَّب بعد مع درون حقيقي) |
| 🔬 تحليل الإشارة | تسجيل، ونوع التضمين وسرعته، ومعمل بتات، وتصدير CSV وJSON والعينات الخام |

## ما تحتاجه

- لوحة ESP32-S3 بذاكرة **16MB** (مثل N16R8) ولها منفذ USB أصلي.
- كيبل USB ينقل البيانات.
- Chrome أو Edge على كمبيوتر.

## التثبيت

1. وصّل منفذ USB الأصلي في اللوحة (المكتوب عليه USB وليس COM أو UART).
2. افتح [صفحة المشروع](https://alatekka.com/project/spectrum-station) واضغط «ثبّت على لوحتي».
3. اختر المنفذ «USB JTAG/serial debug unit» أو «USB Serial Device» واتبع الخطوات.

![بطاقة التثبيت في صفحة المشروع](docs/images/install.jpg)

> ⚠️ التثبيت يمسح ما على اللوحة. خذ نسخة من مشروعك أولاً إن كنت تحتاجه.

إذا لم تظهر اللوحة: اضغط مطولاً على BOOT، واضغط RST مرة، ثم اترك BOOT.

**بدون المتصفح:** نزّل `spectrum-station-esp32s3.bin` من [الإصدارات](../../releases/latest) ثم:

</div>

```
esptool --chip esp32s3 write_flash 0x0 spectrum-station-esp32s3.bin
```

<div dir="rtl">

## الاستخدام

1. أغلق نافذة التثبيت، فالمنفذ يستخدمه برنامج واحد في الوقت نفسه.
2. افتح [الواجهة](https://alatekka.com/spectrum-station) واضغط «بدء الفحص الشامل»، واختر المنفذ نفسه عند أول مرة.
3. الدورة الكاملة حوالي 4 دقائق: Wi‑Fi وBluetooth، ثم الطيف، ثم 5GHz، ثم 433، ثم LTE.
4. لمراقبة تردد واحد اكتبه واضغط «راقب». ولنظام واحد اختره من القائمة الجانبية.
5. «خبير» يظهر الأدوات المتقدمة، و«حفظ النتائج» ينزّل ملفًا على جهازك.

التحليل كله داخل متصفحك، ولا تُرسل بياناتك إلى أي خادم. وتعمل الواجهة أيضًا كملف محلي: [`web/station.html`](web/station.html).

## الحدود

- المؤكد على لوحة حقيقية: 1842–2850 MHz، ونبضات قرب 433 MHz، ونشاط Wi‑Fi حول 5170–5330 MHz.
- لا تستقبل راديو FM ولا الطيران ولا GPS ولا 1090 MHz.
- لا تفك تشفيرًا ولا تقرأ اتصالات خاصة. الكود المتغير يظهر نوعه فقط.
- استخدمها وفق أنظمة بلدك.

</div>

---

# Spectrum Station (English)

One ESP32-S3 board that spots Wi‑Fi networks, Bluetooth devices, LTE cells and 433 MHz remotes **with no extra parts**. Receive only.

**[⚡ Install from the browser](https://alatekka.com/en/project/spectrum-station)** · **[📡 Open the interface](https://alatekka.com/spectrum-station)** (the interface is in Arabic)

![A real spectrum survey from an ESP32-S3 board](docs/images/survey.jpg)

## Install

You need an ESP32-S3 with **16 MB flash** (such as an N16R8), its native USB port, a data cable, and Chrome or Edge on a computer.

1. Plug in the native USB port (labelled USB, not COM or UART).
2. Open the [project page](https://alatekka.com/en/project/spectrum-station), press “Install on my board” and pick the port.
3. Close the installer, open the [interface](https://alatekka.com/spectrum-station), press the yellow start button and pick the same port.

Installing **erases the board**. If it does not show up, hold BOOT, tap RST, then release BOOT. To install by hand, run the `esptool` command above with the image from the [latest release](../../releases/latest).

## What is on the board

| Offset | Program | Source |
|---|---|---|
| `0x10000` | Detector: Wi‑Fi, Bluetooth LE and drone Remote ID (passive scan) | [`station/station.ino`](station/station.ino) |
| `0x310000` | [ESP-SDR](https://github.com/ESPARGOS/esp-sdr), revision `1e8715f`, unmodified | `esp-sdr-1e8715f-source.zip` in each release; its `components/esp-dsp` submodule is [esp-dsp](https://github.com/espressif/esp-dsp) at `a53a0756833c045311ea1d79a2badf495cdfde4c` (Apache-2.0) |

The detector starts after every reset. Sending `M` over USB boots ESP-SDR once.

## Build

Arduino-ESP32 3.0.7, board `esp32s3`, options
`USBMode=hwcdc,CDCOnBoot=cdc,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=disabled`.
Copy `boot_app0.bin` from the Arduino core's `tools/partitions` into the build folder, then run `node merge.mjs <build folder>` to make the single image.

## Limits

Proven on a real board: 1842 to 2850 MHz, bursts near 433 MHz, and Wi‑Fi activity around 5170 to 5330 MHz.
It cannot receive FM radio, airband, GPS or 1090 MHz. It breaks no encryption and reads no private communication; rolling codes are shown by type only. Drone Remote ID has not been tried with a real drone. Use it in line with your local rules.

## Licence

GPL-3.0-or-later, see [LICENSE](LICENSE). ESP-SDR is © its authors under the same licence; third-party parts keep their own licences.
