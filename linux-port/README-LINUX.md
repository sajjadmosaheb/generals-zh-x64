# ⚔️ Command & Conquer: Generals — Zero Hour (نسخه ۶۴ بیتی) روی لینوکس

این پکیج، نسخه‌ی ۶۴ بیتیِ **بیلد دسامبر ۲۰۲۶** بازی است که روی ویندوز کار می‌کند و این‌جا برای اجرا روی **اوبونتو ۲۴.۰۴** آماده شده.
بازی با **Wine** اجرا می‌شود و گرافیک از مسیر **DXVK (d3d8 → Vulkan)** می‌رود — همان مسیری که Steam Deck و Proton استفاده می‌کنند.

---

## 🆕 در بیلد دسامبر ۲۰۲۶ چه چیزهایی عوض شده؟ (خلاصه‌ی `FIX-Farsi.txt`)

- **پکیج کاملاً مستقل**: ۲۲ آرشیو از خود پوشه + `Base\` لود می‌شوند؛ دیگر هیچ آرشیوی از بازیِ نصب‌شده روی سیستم یا رجیستری لود نمی‌شود → **Mismatch در LAN رفع شد**
- **`Base\`** (W3D.big / Terrain.big / shaders.big) و **`Textures.big`** سر جای درست → نقشه‌ی سیاه و ساختمان صورتی رفع شد
- **`AudioFix.big`** (~۲۴۹ مگابایت، ۱۷۵۴ فایل صوتی) → موزیک نبرد و صدای انفجار/شلیک/تانک کامل شد
- **`VCRUNTIME140.dll` / `MSVCP140.dll` / ...** (x64) همراه بازی آمدند
- کرش‌های Waypoint / Skybox / Locater رفع شد؛ سرعت لود نقشه‌ها بهتر شد
- روی لپ‌تاپ‌های اینتل (ویندوز) مسیر D3D9On12 خودکار فعال می‌شود — **فقط ویندوزی**؛ روی Wine بی‌اثر است و نصب‌کننده فایل خنثی‌کننده `DisableD3D9on12.txt` را می‌گذارد
- لاگ‌های سنگین تشخیصی در بازی عادی نوشته نمی‌شوند (با `--diag` فعال می‌شوند)

> ⚠️ **مهم:** پوشه‌ی نسخه‌ی قدیمی (قبل از دسامبر ۲۰۲۶) باید **کامل** جایگزین شود؛ فایل `W3DFix.big` نباید وجود داشته باشد. بعد از جایگزینی پوشه‌ی بازی، `install-linux.sh` را دوباره اجرا کن (idempotent است و فایل‌های DXVK را دوباره سر جایشان می‌گذارد).

---

## 📁 ساختار پکیج

```
Generals-ZH-x64-Package/
├── Generals Zero Hour x64/     ← خود بازی (دست نخورده؛ فقط D3D8.dll جایگزین DXVK می‌شود)
│   ├── generalszh.exe             بیلد دسامبر ۲۰۲۶ (x64)
│   ├── *.big (۱۹ آرشیو ریشه)     شامل AudioFix.big و Textures.big
│   ├── Base/                      W3D.big، Terrain.big، shaders.big
│   ├── Data/                      Chinese/ (متن‌ها و فیلم‌ها)، Scripts/، ...
│   ├── VCRUNTIME140*.dll, MSVCP140*.dll (x64)
│   ├── OpenAL32.dll (صدا)، av*.dll (ویدیو)، D3D8.dll (wrapper ویندوزی d3d8→d3d9)
│   ├── *.bat, zh-filecheck.ps1    ← فقط ویندوزی (زیر توضیح داده شده)
│   └── FIX-Farsi.txt, README-Farsi.txt
└── linux-port/
    ├── install-linux.sh          ← نصب‌کننده (یک بار اجرا کن)
    ├── generals-zh.sh            ← لانچر (بعد از نصب داخل پوشه بازی هم کپی می‌شود)
    ├── zh-filecheck.sh           ← چک سلامت فایل‌ها (معادل لینوکسی zh-filecheck.ps1)
    ├── uninstall-linux.sh        ← حذف کامل
    ├── README-LINUX.md           ← همین فایل
    ├── PROMPT-OPENCODE-LINUX.md  ← پرامپت آماده برای opencode روی اوبونتو
    ├── vendor/
    │   ├── dxvk-3.2.1.tar.gz       ← درایور d3d8 (آفلاین همراه پکیج)
    │   └── ea-generals-windows.reg ← کلیدهای رجیستری ویندوز (زبان چینی + سریال LAN)
    └── icons/generals-zh.png
```

### فایل‌های فقط-ویندوزی داخل پوشه بازی
این‌ها روی لینوکس اجرا نمی‌شوند و لازم هم نیستند — معادل‌شان هست:

| فایل ویندوزی | معادل روی لینوکس |
|---|---|
| `Play-Diag.bat` | `play-generals.sh --diag` |
| `zh-filecheck.bat` / `zh-filecheck.ps1` | `zh-filecheck.sh` |
| `Enable/Disable-D3D9on12.bat` | لازم نیست؛ نصب‌کننده `DisableD3D9on12.txt` را می‌گذارد |
| `ZH-DIAG.bat` | لاگ‌ها همان‌جا در پوشه بازی هستند (`logs/` + `zh-*.log`) |

## ✅ پیش‌نیازها

- اوبونتو ۲۴.۰۴ (نسخه‌های Debian-base دیگر هم معمولاً کار می‌کند)
- کارت گرافیک با پشتیبانی Vulkan: انویدیا (درایور پروپرایتری)، AMD یا اینتل با Mesa — هر چیزی از ~۲۰۱۴ به بعد
- حدود **۳ گیگ** فضا (بازی ~۱.۸ گیگ + Wine prefix)
- اینترنت فقط برای نصب Wine (اگر نصب نباشد)؛ خود DXVK داخل پکیج است

## 🚀 نصب سریع (۳ دقیقه)

کل پوشه `Generals-ZH-x64-Package` را به لینوکس منتقل کن (مثلاً به `~/Games/`). بعد:

```bash
cd ~/Games/Generals-ZH-x64-Package/linux-port

# اگه فایل‌ها از ویندوز اومدن، اول این (بی‌خطره حتی اگر لازم نباشد):
sed -i 's/\r$//' ./*.sh

chmod +x ./*.sh
./install-linux.sh
```

نصب‌کننده خودش این کارها را می‌کند:
1. بررسی سلامت پکیج (وجود `Base\`، `AudioFix.big`، `Textures.big` و نبودِ `W3DFix.big`)
2. نصب Wine 64 بیتی (اگر نباشد) — نیازی به multilib/i386 نیست چون بازی کاملاً x64 است
3. ساخت Wine prefix جداگانه در `~/.wine-generals-zh`
4. نصب DXVK داخل پوشه‌ی بازی (نسخه‌ی اصلی `D3D8.dll` به `D3D8.dll.win-wrapper.bak` بکاپ می‌شود)
5. نوشتن کلیدهای رجیستری EA (`InstallPath=G:\`، `Language=chinese`، `UserDataLeafName`، سریال LAN) — هم در نمای ۶۴ بیتی هم ۳۲ بیتی
6. registry override برای DLLها: `d3d8/d3dx9_43` native (DXVK/wrapper) و **VC++ runtime های همراه بازی** (VCRUNTIME140 / MSVCP140 / MSVCP140_ATOMIC_WAIT) native
7. ساخت `DisableD3D9on12.txt` (خنثی‌کردن مسیر ویندوزی D3D9On12 روی Wine)
8. ساخت `Options.ini` با رزولوشن دسکتاپ + حالت پنجره‌ای
9. کپی لانچر + `zh-filecheck.sh` داخل پوشه بازی و ساخت شورتکات «Generals: Zero Hour (x64)» در منوی برنامه‌ها

> ⚠️ اگر پوشه‌ی بازی روی پارتیشن **NTFS** باشد، نصب‌کننده پیشنهاد می‌دهد اول به ext4 (مثلاً `~/Games`) کپی‌اش کند — حتماً قبول کن، Wine روی NTFS درست کار نمی‌کند.

## 🎮 اجرا

```bash
~/Games/Generals-ZH-x64-Package/"Generals Zero Hour x64"/play-generals.sh
```
یا از **منوی برنامه‌ها**: «Generals: Zero Hour (x64)»

```bash
# تمام‌صفحه (تنظیم ذخیره می‌شود):
play-generals.sh --fullscreen

# برگشت به پنجره‌ای:
play-generals.sh --windowed

# تغییر موتور گرافیک:
play-generals.sh --renderer=dxvk      # پیش‌فرض، Vulkan، بهترین کارایی
play-generals.sh --renderer=wrapper   # همان wrapper ویندوزی d3d8→d3d9
play-generals.sh --renderer=builtin   # OpenGL خود Wine (وقتی Vulkan نداری)

# لاگ کامل Wine برای عیب‌یابی:
play-generals.sh --verbose

# لاگ‌های تشخیصی خود بازی (معادل Play-Diag.bat ویندوز):
play-generals.sh --diag
```

## 🔍 چک سلامت فایل‌ها (قبل از بازی LAN)

```bash
~/Games/Generals-ZH-x64-Package/"Generals Zero Hour x64"/zh-filecheck.sh
```
هر ۲۳ فایل (۲۲ آرشیو + exe) را با SHA256 مرجع مقایسه می‌کند؛ خروجی در `zh-filecheck-out-linux.txt` ذخیره می‌شود.
همه باید **MATCH** باشند. برای LAN بین لینوکس و ویندوز، این خروجی باید با `zh-filecheck-out.txt` ویندوز یکی باشد.

## 🔊 صدا و ویدیو

- صدا روی **OpenAL Soft** است و از WASAPI ویندوز → PulseAudio/PipeWire لینوکس رد می‌شود. اگر صدایی نبود: `pactl info` را چک کن و در بازی Options → Audio را ببین.
- سینماتیک‌ها با DLLهای ffmpeg داخل پکیج پخش می‌شوند و روی Wine هم کار می‌کنند.
- موزیک نبرد/صدای انفجارها از `AudioFix.big` می‌آید — اگر نبود یعنی پکیج ناقص است (`zh-filecheck.sh` را بزن).

## 🛠️ عیب‌یابی

| مشکل | راه‌حل |
|---|---|
| بازی اصلاً باز نمی‌شود | `play-generals.sh --verbose` بزن و `logs/` و `zh-crash.log` را ببین |
| خطای Vulkan / صفحه سیاه | `--renderer=builtin` یا `--renderer=wrapper` |
| نقشه سیاه / ساختمان صورتی | پکیج ناقص است (`Textures.big` یا `Base\`) — `zh-filecheck.sh` و جایگزینی پوشه بازی |
| Mismatch در LAN | هر دو نفر دقیقاً همین بیلد دسامبر ۲۰۲۶ را داشته باشند + `zh-filecheck.sh` |
| موزیک نبرد/صدای انفجار نیست | `AudioFix.big` ناقص است — `zh-filecheck.sh` |
| کارایی پایین | مطمئن شو `--renderer=dxvk` است و درایور کارت‌گرافیک پروپرایتری (انویدیا) نصب است |
| فونت‌ها/متن‌ها خراب است (نسخه چینی) | کلید رجیستری `Language` باید `chinese` باشد — نصب‌کننده خودش می‌گذارد |
| ارور سریال در LAN/Online | فایل `vendor/ea-generals-windows.reg` سریال ویندوزت را دارد؛ نصب‌کننده خودش import می‌کند |
| ماوس گیر می‌کند | حالت پیش‌فرض نصب‌کننده `UseAlternateMouse = yes` است (درست‌ترین حالت روی Wine)؛ فقط اگر مشکلی دیدی به `no` برگردان |
| لبه‌های نقشه با موس حرکت نمی‌کند | پیش‌فرض نصب همین است که تست شده: **تمام‌صفحه + دسکتاپ مجازی Wine** (`--fullscreen --vdesktop`). اگر حالتی را عوض کردی و لبه‌ها از کار افتاد، با فلگ‌های `--fullscreen --vdesktop` اجرا کن. برای برگشتن به حالت پنجره‌ای: `--windowed --no-vdesktop` |
| می‌خواهم از اول شروع کنم | `install-linux.sh --reset-options` |
| Wine نسخه قدیمی | `./install-linux.sh --winehq` (آخرین Wine از مخزن رسمی) |
| کرش روی لپ‌تاپ اینتل | روی ویندوز با `Enable-D3D9on12.bat` حل می‌شود؛ روی Wine مسیر Vulkan/Mesa را چک کن و `--renderer=wrapper` یا `builtin` را امتحان کن |

لاگ‌های بازی: `zh-arch.log` (آرشیوهای مانت‌شده — باید ۲۲ تا باشد)، `zh-init.log` (باید به `GameEngine::init complete` برسد)، `zh-swallow.log` (کد خروج — `exitcode=0` یعنی خروج تمیز). لاگ‌های `zh-missing/zh-threads/zh-veh` فقط با `--diag` نوشته می‌شوند.

مسیر ذخیره‌ها (Save) داخل Wine prefix:
```
~/.wine-generals-zh/drive_c/users/<user>/Documents/Command and Conquer Generals Zero Hour Data/
```

## 🗑️ حذف نصب

```bash
cd ~/Games/Generals-ZH-x64-Package/linux-port
./uninstall-linux.sh              # شورتکات‌ها + لانچر + (با تأیید) prefix
./uninstall-linux.sh --restore-dll # اگر بخواهی پوشه بازی دقیقاً مثل ویندوز برگردد
```

## 🌐 نکته شبکه (LAN / GameRanger)

پورت‌های بازی: `TCP 6667, 28900, 29900-29901, 6500` و `UDP 3783, 6500, 13139`. روی LAN محلی مشکلی نیست؛ برای GameRanger باید کلاینت ویندوزی‌اش را هم با Wine نصب کنی.

## 🤖 روش دوم: با opencode روی خود لینوکس

اگر خواستی opencode خودش نصب و **تست واقعی** را انجام بدهد و ایرادها را همان‌جا رفع کند، این فایل را در opencode اوبونتو paste کن:

```
linux-port/PROMPT-OPENCODE-LINUX.md
```

## 🐙 انتشار روی گیت‌هاب (مهم!)

قبل از `git init` / push عمومی این‌ها را رعایت کن:

1. **هرگز commit نکن:** `linux-port/vendor/ea-generals-windows.reg` (سریال شخصی تو داخلش است!) و `linux-port/vendor/dxvk-*.tar.gz` (~۱۸MB، نصب‌کننده خودش در صورت نبود دانلود می‌کند). `.gitignore` کنار بسته این دو را پوشش می‌دهد.
2. **فایل بازی (`.big`ها، `Data/`، `generalszh.exe` و …) را هم آپلود نکن** — محتوای دارای کپی‌رایت EA است و مخزن را در خطر DMCA می‌اندازد. مخزن فقط `linux-port/` + `plan.md`/`task.md`/`walkthrough.md` باشد.
3. برای الگوی عمومی، `vendor/ea-generals-template.reg` (با سریال placeholder) کنار پکیج هست؛ کاربر باید آن را به `ea-generals-windows.reg` کپی و سریال خودش را جایش بگذارد.
4. لاگ‌ها و کش‌های تولیدشده (`logs/`، `*.dxvk-cache`، `zh-filecheck-out-linux.txt`، `linux-generals.conf`) هم توسط `.gitignore` نادیده گرفته می‌شوند.

```bash
cd Generals-ZH-x64-Package
git init
git add linux-port/ plan.md task.md walkthrough.md
git commit -m "Generals ZH x64 - Linux port (Wine + DXVK)"
git remote add origin git@github.com:<user>/<repo>.git
git push -u origin main
```
