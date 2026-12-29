# ⚡ جنرالز: زیرو آور — پورت ۶۴ بیتی بهینه (ویندوز و لینوکس)

> 🇬🇧 [English README](README.md)

نسخه‌ی **۶۴ بیتی واقعی (x64)** بازی *Command & Conquer: Generals — Zero Hour*، ساخته‌شده بر پایه‌ی سورس‌کد متن‌باز EA (GPL-3.0) و شاخه‌ی اصلی [TheSuperHackers/GeneralsGameCode](https://github.com/TheSuperHackers/GeneralsGameCode)، با موتور صدای **OpenAL Soft + FFmpeg**، رفع محدودیت رم/رزولوشن/FPS، سازگاری کامل با کارت‌های گرافیک **NVIDIA، AMD و Intel iGPU** و اسکریپت‌های اجرای روان روی **لینوکس (Wine + DXVK)**.

> ⚠️ **تذکر قانونی مهم:** این مخزن **فقط شامل سورس‌کد GPL-3.0 و اسکریپت‌ها** است و **هیچ فایل محتوایی دارای کپی‌رایت EA** (فایل‌های `.big`، نقشه‌ها، موسیقی، ویدیو یا تکسچرها) را توزیع نمی‌کند. برای اجرا باید فایل‌های داده را از نسخه‌ی اورجینال بازی خودتان کپی کنید. این پروژه وابسته به Electronic Arts نیست.

---

## ✨ ویژگی‌ها و اصلاحات کلیدی

- 🧠 **۶۴ بیتی واقعی (x64):** بدون محدودیت ۲/۴ گیگابایت رم؛ بیلد با Visual Studio 2022 و CMake همراه با `D3DX8Shim` و گزارش‌گیر کرش ۶۴ بیتی (`StackWalk64`).
- 🩹 **فیکس‌های ریشه‌ای x64 (ارسال‌شده به پروژه‌ی مرجع TheSuperHackers):**
  - رفع باگ تخریب حافظه‌ی `ObjectPoolClass` در `mempool.h` ([PR #3838](https://github.com/TheSuperHackers/GeneralsGameCode/pull/3838))
  - رفع باگ سایز ساختار `LegacyDDSURFACEDESC2` (۱۲۴ بایت) برای لود تکسچرهای DDS در `ddsfile.h` ([PR #3839](https://github.com/TheSuperHackers/GeneralsGameCode/pull/3839))
- 🔊 **موتور صدای کامل OpenAL Soft + FFmpeg:** جایگزینی کامل `mss32.dll` (فقط ۳۲ بیتی) با OpenAL و رفع باگ‌های استخر کانال صدا (کاهش ۷۶ هزار کول به صفر)، کرش ۱۲ ثانیه‌ای `union` و لوپ استریم‌ها.
- 🎨 **سازگاری با همه‌ی GPUها:** اجرا با `d3d8to9` روی NVIDIA، AMD و فعال‌سازی خودکار `D3D9On12` روی گرافیک‌های داخلی Intel (قابل غیرفعال‌سازی با فایل `DisableD3D9on12.txt`).
- 🚀 **بهبود عملکرد و پایداری:**
  - رفع کرش خروج در `dx8wrapper.cpp` و گاردهای null-pointer در `W3dWaypointBuffer.cpp` و `W3DWater.cpp`
  - لود سریع‌تر نقشه‌ها (حذف purge غیرضروری در نبود `AssetUsage.txt`)
  - حذف وابستگی به رجیستری بازی پایه برای جلوگیری از Mismatch در LAN (مانت مستقل `Base/*.big`)
  - پشتیبانی کامل از `FPSLimit = no` در `Options.ini`
- 🐧 **اجرای روان روی لینوکس (`linux-port/`):** نصب‌کننده و لانچر Wine + DXVK (Vulkan) همراه با دسکتاپ مجازی برای رفع مشکل اسکرول لبه‌ی نقشه در سیستم‌های دومانیتوره.

گزارش فنی کامل و گام‌به‌گام همه‌ی دیباگ‌ها و تست‌ها در [docs/BUILD-LOG.md](docs/BUILD-LOG.md) موجود است.

---

## 🛠 بیلد از سورس (ویندوز ۶۴ بیتی)

پیش‌نیازها: Visual Studio 2022 (+ C++ workload)، CMake 3.25+، Windows SDK x64، کتابخانه‌های x64 OpenAL Soft و FFmpeg.

```bash
cmake -B build/x64 -S . -A x64 -DRTS_BUILD_OPTION_OPENAL=ON
cmake --build build/x64 --config Release --target z_generals
```

خروجی: `build/x64/GeneralsMD/Release/generalszh.exe`

---

## 🐧 اجرا روی لینوکس

راهنمای کامل نصب و اجرا با Wine + DXVK در [linux-port/README-LINUX.md](linux-port/README-LINUX.md) قرار دارد.

---

## 🌐 بازی شبکه‌ای (LAN)

- همه‌ی بازیکنان (چه ویندوز و چه لینوکس) باید **دقیقاً همین بیلد ۶۴ بیتی** و آرشیوهای یکسان را داشته باشند (نسخه‌ی ۶۴ بیتی با نسخه‌ی ۳۲ بیتی قدیمی Retail سازگار نیست).

---

## 📄 لایسنس و اعتبارها

- **Electronic Arts** — انتشار رسمی سورس‌کد تحت GPL-3.0 (فوریه ۲۰۲۵)
- **[TheSuperHackers / GeneralsGameCode](https://github.com/TheSuperHackers/GeneralsGameCode)** — کدبیس اصلی و مدرن‌سازی جامعه
- **Stephan Vedder (`feliwir`)** — پیاده‌سازی اولیه‌ی OpenAL (PR #784)
- پروژه‌های متن‌باز **d3d8to9**، **OpenAL Soft**، **FFmpeg** و **DXVK**

منتشرشده تحت لایسنس **GPL-3.0** — فایل [LICENSE.md](LICENSE.md) را ببینید.
