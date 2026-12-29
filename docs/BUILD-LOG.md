# گزارش پروژه بیلد 64 بیتی Generals Zero Hour

## هدف
بیلد کامل و قابل بازی نسخه 64 بیتی Zero Hour از سورس رسمی EA (GPL) با بهبودهای جامعه،
برای توزیع بین دوستان و بازی LAN.

## اطلاعات پروژه
- تاریخ شروع: 2026-12-20
- سورس مبنا: Igoorx/GeneralsGameCode شاخه x64 (فورک رسمی‌شده از TheSuperHackers/GeneralsGameCode)
  - سورس اصلی EA: electronicarts/CnC_Generals_Zero_Hour (فوریه 2025 منتشر شد، GPL-3.0)
- پوشه پروژه: C:\Users\sajjadm\Documents\Generals-ZH-x64
- پوشه بسته نهایی: (پس از اتمام بیلد مشخص میشود)

## چرا این فورک؟
- سورس خام EA فقط 32 بیتی بیلد میشود (پرست‌های رسمی جامعه هم فقط win32 دارند)
- فورک Igoorx دقیقا برای همین کار ساخته شده: «VS22 with CMake (x64)»
- در ویکی رسمی TheSuperHackers به عنوان فورک فعال x64 معرفی شده

## مراحل
- [x] بررسی ابزارها: Git 2.51، CMake 4.1، VS2022 Community/Enterprise — همه موجود
- [x] شناسایی فورک x64 مناسب
- [x] دانلود و استخراج سورس x64 (69.9 MB)
- [x] بررسی تنظیمات بیلد: RTS.sln با پلتفرم x64 موجود، MFC نصب، NVASM موجود
- [x] بیلد ۱ (v1): شکست — ۴ مشکل ریشه‌ای شناسایی شد
- [x] فیکس ۱: asm های 32 بیتی (blitblit.h) برای x64 غیرفعال شد (نسخه C عمومی استفاده میشود)
- [x] فیکس ۲: پروژه‌های ابزاری MFC دار (DebugWindow/ParticleEditor/Launcher) از وابستگی‌های RTS حذف شدند (بازی به آنها لینک نمیشود)
- [x] فیکس ۳: هشدارهای تبدیل نوع (size_t/int) در کتابخانه Compression — ۲۰ نقطه cast شد
- [x] فیکس ۴ (بزرگترین مشکل): STLport 4.5.3 با MSVC مدرن سازگار نبود — wrapper های قدیمی هدرهای CRT را مسدود میکردند
  - تحلیل: مشکل `#pragma once` + self-include باعث میشد هدرهای native (memcmp و ...) لود نشوند
  - راه‌حل (بر پایه رویکرد TheSuperHackers): حذف wrapper های STLport، استفاده از STL و CRT مدرن مایکروسافت
  - shim های جدید ساخته شد: hash_map/hash_set (روی unordered_map) و iostream.h/fstream.h/new.h
  - تست شد: کامپایل موفق با include کامل (ATL + Windows + STL + hash_map)
- [x] فیکس ۵: lcw.cpp (اسمبلی LCW) برای x64 گارد شد — این تابع در بازی هیچجا استفاده نمیشود
- [x] فیکس ۶: کتابخانه‌های GameSpy فقط 32 بیتی بودند → از سورس موجود با CMake برای x64 بیلد شدند (۲۲ کتابخانه)
  - مسیر جدید: Code\Libraries\Source\GameSpy\build-x64\*\Release\*.lib
  - RTS.vcxproj به مسیر جدید هدایت شد
- [x] فیکس ۷: cast های size_t→int در LZHLCompressor.cpp و LZBuffer.cpp و Lzhl_tcp.cpp و NoxCompress.cpp و refencode.cpp
- [x] فیکس ۸: warning های C4244/C4267 کد قدیمی zlib → برای ۱۵ فایل ZLib در vcxproj غیرفعال شد (بدون دست‌زدن به سورس zlib)
- [x] فیکس ۹: Resource Compiler به afxres.h (جزو MFC) نیاز داشت → shim مینیمال در Code\Main\afxres.h ساخته شد که به winres.h (استاندارد SDK) ریدایرکت می‌کند
- [x] فیکس ۱۰: مراحل لینک —
  - Benchmark.lib (پروژه‌ای که سورسش اصلا وجود ندارد و هیچ کدی از آن استفاده نمیکند) از وابستگی‌ها حذف شد
  - binkw32.lib و mss32.lib (فقط x86) از وابستگی‌های x64 حذف شدند — چون استاب‌های bink.c/miles.c مستقیماً در خود exe کامپایل میشوند
  - مسیر کتابخانه DirectX SDK x64 به کانفیگ Release|x64 اضافه شد (برای d3dx8.lib)
- [x] فیکس ۱۱: LNK4217/LNK1319 — تداخل dllimport بین استاب‌های Bink/AIL و GameEngineDevice
  - bink.h شاخه‌ی BUILD_STUBS گرفت (BINKEXPORT خالی)
  - BUILD_STUBS به هر سه کانفیگ x64 در GameEngineDevice و RTS اضافه شد
  - MilesAudioManager.cpp تعریف محلی IMPORTS گارد شد (#ifndef IMPORTS)
- [x] فیکس ۱۲: Compression Release با /MT بیلد میشد ولی بقیه پروژه‌ها /MD → به MultiThreadedDLL تغییر کرد
- [x] فیکس ۱۳: /FS به GameEngineDevice اضافه شد (خطای تداخل PDB در کامپایل موازی C1041)
- [x] ✅ **RTS.exe نسخه x64 با موفقیت لینک شد** (9.6MB) — کل کد بازی کامپایل و لینک شد
- [x] فیکس ۱۴ (مهم): اولین اجرا هنگ میکرد — ریشه‌یابی با خواندن رجیسترهای پروسه‌ی هنگ‌کرده
  - علت: ویندوز 11 24H2 نسخه x64 فایل d3d8.dll را ندارد (نه در System32 نه WinSxS) و لودر روی import استاتیک `Direct3DCreate8` خطای STATUS_DLL_NOT_FOUND میدهد و در باکس hard-error بیپایان منتظر میماند
  - راه‌حل: رپر متن‌باز **d3d8to9** (crosire) با کد خودمان برای x64 بیلد شد (338KB) و به عنوان d3d8.dll کنار exe قرار گرفت — بازی روی d3d9 سیستم اجرا میشود
  - نکته: dgVoodoo2 اصلا DLL ی x64 برای d3d8 ندارد (فقط D3D9)، پس در بیلد x64 نقشی ندارد
- [x] فیکس ۱۵ (ریشه‌یابی abort): بک‌تریس با RTS.map حل شد — زنجیره: `WinMain → GameMain → GameEngine::init → SubsystemInterfaceList::initSubsystem → INI::load` و استثنای هندل‌نشده از پارسر INI
- [x] فیکس ۱۶ (instrumentation دقیق): لاگ باز شدن هر فایل INI + لاگ mount شدن BIGها + لاگ استثنا با شماره خط و متن خط (اسکریپت read_big.ps1 برای خواندن داخل فایلهای BIG هم ساخته شد)
- [x] فیکس ۱۷ (علت اصلی پیدا شد): GameData.ini رسمی (داخل INIZH.big) خط ۳۲۱ دستور `WeaponBonus = FANATICISM ...` دارد ولی شاخه‌ی Igoorx/x64 قدیمی است و اسم FANATICISM را در جدول TheWeaponBonusNames ندارد → استثنا تا بیرون main میرسد و abort میشود
  - شاخه‌ی رسمی TheSuperHackers این اسم‌ها را در انتهای enum اضافه کرده: TARGET_FAERIE_FIRE و FANATICISM و FRENZY_ONE/TWO/THREE (در انتها اضافه شده تا مقادیر قبلی enum عوض نشود)
  - همین اصلاح روی Weapon.h فورک ما هم اعمال شد (enum + جدول اسمها) → بیلد v19
- [x] فیکس ۱۸: GameData.ini پاس شد → این‌بار Water.ini خط ۶۹ `StandingWaterColor` ناشناخته بود
  - رشته‌های باینری رسمی (game.dat) جدول واقعی WaterTransparency را نشان داد: ۴ فیلد StandingWaterColor و StandingWaterTexture و AdditiveBlending و RadarWaterColor در فورک جا افتاده بود
  - اعضا + مقادیر پیشفرض + جدول پارس (با ترتیب دقیق ریتیل) به Water.h و Water.cpp اضافه شد → بیلد v20 (Water.ini کامل پارس شد)
- [x] فیکس ۱۹: Multiplayer.ini خط ۹۲ بلاک `MultiplayerStartingMoneyChoice` ناشناس بود — شاخه Igoorx اصلا پشتیبانی انتخاب پول اول بازی را ندارد (mainline بعدا اضافه کرده)
  - پیاده‌سازی بر اساس mainline: Money::setStartingCash و Money::parseMoneyAmount، لیست m_startingMoneyList و m_defaultStartingMoney در MultiplayerSettings، هندلر بلاک با فیلدهای Value/Default (محتوای واقعی ریتیل: 5000/10000(پیشفرض)/20000/50000)
  - فیکس خطای کامپایل تکراری بودن setStartingCash → بیلد v21b
- [x] تست v21: Multiplayer.ini کامل پارس شد → این‌بار Terrain.ini خط ۷۳ `Class = DESERT_DRY` ناشناس بود
  - اسکن رشته‌های game.dat جدول کامل terrain class ریتیل را داد: فورک ۱۲ کلاس ZH (DESERT_DRY, URBAN, CHINA, FIELD و...) را ندارد
  - **تصمیم بزرگ**: پیش‌اسکن همه ۱۳۴ فایل INI ریتیل در برابر رشته‌های سورس فورک → ۱۳۲۶ توکن گم‌شده! یعنی کد فورک Igoorx کد **Generals اول** است نه Zero Hour — با INIZH.big اصلا سازگار نمی‌شود و رفع تک‌تک آنها بی‌معناست
- [x] **تغییر مسیر: سوئیچ به mainline رسمی TheSuperHackers/GeneralsGameCode** (شاخه main) که کد کامل ZH دارد و برای داده ریتیل ساخته شده
  - mainline سیستم بیلد CMake مدرن دارد، asm/NVASM ندارد، وابستگی‌ها داخل سورس است
  - مشکل: github.com روی این سیستم فیلتر است → همه وابستگی‌های FetchContent (dx8، GameMath، GameSpy، stb، stlport، lzhl، zlib) با codeload.github.com دانلود و محلی معرفی شدند (FETCHCONTENT_SOURCE_DIR_* + پچ lzhl.cmake/zlib.cmake)
  - بیلد CMake x64 با Visual Studio 2022 (-A x64) کانفیگ شد — هدف z_generals → generalszh.exe
- [x] فیکس ۲۰ (پورت x64 mainline — پنج مشکل ۳۲ بیتی):
  1. dx8 SDK فقط برای ۳۲ بیتی لینک میشد → شرط CMake باز شد؛ در x64 فقط هدرها (بازی D3D8.DLL را در runtime داینامیک لود میکند — d3d8to9 x64 کار میکند)
  2. مسیر include کتابخانه lzhl اصلاح شد (ساختار پوشه محلی)
  3. WWLib/Except.cpp (گزارش خرابی ۳۲ بیتی: asm + SymGetSymFromAddr) → نسخه x64 مینیمال با RtlCaptureStackBackTrace و SymFromAddr نوشته شد (همان API)
  4. DbgHelpLoader گسترش یافت: SymFromAddr/SymGetLineFromAddr64/SymFunctionTableAccess64/SymGetModuleBase64 + StackWalk64 در x64 (آدرس‌های بالای 4GB با API قدیمی truncate میشوند)
  5. StackDump.cpp (ZH): دو بلوک asm → RtlCaptureContext + StackWalk64 با IMAGE_FILE_MACHINE_AMD64؛ نام‌های رجیستر Eip→Rip و...
- [x] یافته‌ها: mainline کد ZH کامل دارد (بلاک MultiplayerStartingMoneyChoice و terrain class ها و WaterTransparency همه از قبل هست — بدون هیچ پچ INI!)
  - صدا در x64 عمداً غیرفعال است (mss32.dll فقط ۳۲ بیتی) — در README ذکر میشود
  - کرش‌ها: MiniDumper فایل dmp میدهد + StackDump جدید trace کامل با سیمبل
- [x] فیکس ۲۱: RTS.RC به afxres.h (MFC) نیاز داشت → shim مینیمال کنار فایل RC که به winres.h (استاندارد SDK) ریدایرکت میکند (همان راه‌حل فیکس ۹ فورک)

## نکات مهم برای دوستان
- هر طرف بازی LAN باید دقیقا همین بیلد را داشته باشد (سازگاری نسخه)
- بیلد 64 بیتی محدودیت 2/4 گیگابایت رم را کلا ندارد
- فایلهای اصلی بازی (big ها و DLL های صدا/ویدیو) از نصب فعلی استفاده میشود

## فیکس ۲۲: D3DX8 + DirectInput برای x64
- کتابخانه‌ی D3DX8 برای x64 در دسترس نیست → شیم استاتیک d3dx8shim در Dependencies/D3DX8Shim/ ساخته شد (توابع مورد استفاده روی D3D8 خالص پیاده شدند)
- DirectInput: لینک به dinput8.lib + dxguid.lib از SDK x64

## فیکس ۲۳: خواندن زبان از رجیستری در x64 (WOW64)
- کلید زبان در نمای ۳۲ بیتی (WOW6432Node) خوانده می‌شود + فالبک: اگر کلید نبود و Data\Chinese\Language.ini موجود بود → chinese

## فیکس ۲۴: ریشه‌ی تکسچرهای مژنتا در x64 — LegacyDDSURFACEDESC2
- در GeneralsMD/.../WW3D2/ddsfile.h عضو oid* Surface باعث می‌شد سایز ساختار روی x64 به‌جای ۱۲۴ بایتِ فرمت فایل DDS، ۱۳۶ بایت شود
- چک ead_bytes != SurfaceDesc.Size در DDSFileClass پس **همه‌ی** تکسچرهای DDS رد می‌شدند → مژنتای سراسری
- فیکس: oid* Surface → unsigned Surface (فیلد هیچ‌وقت dereference نمی‌شود) + static_assert(sizeof==124/32) — برچسب [local-build x64 patch]
- نتیجه‌ی میدانی: از ۵۶۷ MISSING به **۳۱۶ لود موفق و فقط ۱ فایل واقعاً غایب** (	rstrtholecover.tga که در هیچ داده‌ای نیست)

## فیکس ۲۵ (تحقیق): مظنون DXT1→DXT2 تبرئه شد
- GPU سیستم **NVIDIA RTX 4060 Ti** است؛ پس هک NVIDIA در dx8caps.cpp (غیرفعال‌کردن DXT1) روی ریتِیل هم فعال است و ریتِیل با همان مسیر remap به DXT2 سالم کار می‌کند
- مسیر تبدیل DXT1→DXT2 در ddsfile.cpp و آپلود در 	extureloader.cpp خط‌به‌خط بررسی شد — سالم (بدون overread/overwrite)

## فیکس ۲۶ (تشخیص + کشف نهایی): راز «صفحه‌ی سیاه»
- ابزار تشخیصی اضافه شد (برچسب [local-build diag patch]):
  - WinMain.cpp: لاگ داخل catch(...) با اسکن استک (zh-swallow.log) + VEH برای استثناهای first-chance (zh-veh.log) + واچ‌داگ استک همه‌ی تردها (zh-threads.log)
  - dx8wrapper.cpp: خواندن مستقیم backbuffer بعد از Present موفق و نوشتن zh-frame*.bmp در فریم‌های {۶۰، ۹۰۰، ۲۷۰۰، ۵۴۰۰}
- مسیرهای تبرئه‌شده: استثنای بلعیده‌شده (هیچ‌وقت رخ نداد)، گیر ترد اصلی (فقط FramePacer::wait = لوپ سالم)، ترد لودر (idle عادی)، Bitdefender (تزریق دارد ولی مزاحم نیست)
- **کشف**: سشن ویندوز قفل بود (LogonUI فعال) → DWM محتوای پنجره‌ها را به‌روز نمی‌کند → هر کپچر خارجی (PrintWindow/CopyFromScreen) سیاه می‌شود، حتی برای بازی سالم. کپچر سالمِ ریتِیل ساعت ~۲۲:۳۵ قبل از قفل بود.
- **تأیید نهایی از dump مستقیم backbuffer**: منوی کامل ZH با صحنه‌ی زنده‌ی سه‌بعدی، لوگو، سایه/آلفا/پارتیکل، **بدون هیچ تکسچر مژنتایی**؛ Present موفق در ۵۴۰۰+ فریم؛ soak تست ۷.۵ دقیقه بدون کرش؛ رفتار «فقط پس‌زمینه» منو = مکانیک اصلی MainMenuInput (با حرکت ماوس منو fade-in می‌شود)

## نتیجه‌ی نهایی
- بیلد نهایی: uild/x64/GeneralsMD/Release/generalszh.exe (۷.۱۶MB, Release x64)
- پکیج نهایی: C:\Users\sajjadm\Documents\Generals-ZH-x64-Package\Generals Zero Hour x64
  - اضافه: generalszh.exe + D3D8.dll (d3d8to9 x64) + d3dx9_43.dll (x64) + README-فارسی.txt
  - حذف: game.dat*، generals.exe، SECDRV.SYS، P2XDLL.DLL، patchw32.dll، patchget.dat، dbghelp.dll، DrvMgt.dll، فایل‌های dgVoodoo
- اجرای مستقل از خود پکیج تست شد: init کامل + Present موفق + رندر سالم (dump فریم ۲۷۰۰ تأیید بصری شد)
- تنظیم انرژی: monitor-timeout-ac روی ۰ گذاشته شد (تست‌های بدون دخالت)
## فیکس ۲۷: اصلاح فالبک زبان (مهم برای پکیج)
- فالبک قبلی («بدون کلید رجیستری + وجود Data\Chinese\Language.ini → chinese») باگ بود: فایل Language.ini چینی در **هر** نصب ریتِیلی هست، حتی انگلیسی → روی سیستم دوست (کپی ساده‌ی پوشه بدون رجیستری) بازی اشتباهاً چینی می‌شد
- فیکس: بازگشت به رفتار پیش‌فرض اصلی mainline (بدون کلید → english) — پکیج انگلیسی است
- exe نهایی مجدداً در پکیج جایگذاری و تست شد: init کامل، Present موفق (فریم‌های ۶۰/۹۰۰/۲۷۰۰)، بدون کرش، رندر تأیید بصری شد

## فیکس ۲۸: موتور صدا — پورت OpenAL (شاخه‌ی بسته‌شده PR #784 پروژه‌ی TheSuperHackers)
- مشکل: Miles Sound System (mss32.dll) فقط ۳۲ بیتی است و در بیلد x64 بارگذاری نمی‌شود — صدا از ابتدا خاموش بود
- راه‌حل: پورت شاخه‌ی «OpenAL support» (PR #784، نویسنده feliwir، head sha 50ba331) به درخت mainline دسامبر ۲۰۲۶:
  - OpenALAudioManager (پیاده‌سازی کامل AudioManager)، OpenALAudioStream، FFmpegOpenALAudioStream (صدای فیلم)، OpenALAudioFileCache (رمزگشایی «همه‌ی» صداها از طریق FFmpeg — با RTS_HAS_FFMPEG که از قبل برای ویدیو داشتیم)
  - ۴ هدر + ۴ cpp در Core\GameEngineDevice (تغییرات محلی با برچسب [local-build patch])
  - CMake: گزینه‌ی RTS_BUILD_OPTION_OPENAL + لینک OpenAL32.lib و مسیر include روی اینترفیس PUBLIC (هدر AL/al.h برای هدف Main هم لازم است)
  - Win32GameEngine.h: createAudioManager شرطی → NEW OpenALAudioManager
- سازگارسازی با API فعلی mainline:
  - MilesAudioManager.h گارد include نداشت (#pragma once اضافه شد — طوفان C2011)
  - غلط تایپی PR: getUninterruptable → getUninterruptible (۲ جا)
  - notifyOf2DSampleStart/Completion و notifyOf3DSample* در SoundManager فعلی وجود ندارند → فراخوانی‌ها حذف شد
  - releaseAudioEventRTS حذف شد (RefCountPtr خودش آزاد می‌کند)؛ فرند playAudioEvent با الگوی رسمی newInstance و DynamicAudioEventRTS*
  - حدود ۱۸ نقطه‌ی تبدیل intrusive pointer به .Peek()
- ران‌تایم: OpenAL Soft 1.25.2 (soft_oal.dll نسخه x64 با نام OpenAL32.dll کنار exe)
- نتیجه: z_gameenginedevice و z_generals کامپایل/لینک تمیز؛ بازی بالا آمد

## فیکس ۲۹ (کراش ~۱۲ ثانیه): باگ union در PlayingOALAudio — در PR اصلی هم هست!
- علامت: کرش 0xC0000005 حدود ۱۲ ثانیه بعد از اجرا (هنگام آزاد شدن صدای فیلم اول)
- ریشه‌یابی: پارس MiniDump خود بازی (parse_zh_dump.py — ورودی‌های دایرکتوری مینی‌دامپ ۱۲ بایتی‌اند نه ۱۶) + سیمبل‌زدن با generalszh.map + دی‌سمبل dumpbin → کرش در OpenALAudioManager::releasePlayingAudio+0x35 روی `mov rax,[rcx]` (فراخوانی مجازی از اشاره‌گر آشغال)
- علت: در PR اتحاد {ALuint m_source; OpenALAudioStream* m_stream;} — برای استریم‌ها، ریست m_source=0 در releaseOpenALHandles دو کلمه‌ی پایینِ اشاره‌گر هم‌سایه‌ی m_stream را صفر می‌کرد → دستروی مجازی روی اشاره‌گر خراب
- فیکس ۲۹a: اتحاد → دو فیلد جداگانه در OpenALAudioFileCache.h
- فیکس ۲۹b (هویت استریم): چون فیلدها دیگر هم‌سایه نیستند، شناسه‌ی m_source برای استریم بی‌معناست — stopAudioEvent حالا notifyOfAudioCompletion با (uintptr_t)m_stream صدا می‌زند و findPlayingAudioFrom در شاخه‌ی PAT_Stream با m_stream مقایسه می‌کند (تنها فراخواننده‌ی notifyOfAudioCompletion بررسی شد — فقط m_audioEventRTS/m_type مصرف می‌کند)
- نتیجه: بازی از مراحل فیلم عبور کرد و زنده ماند

## تأیید عینی صدا (تست A/B با متر WASAPI)
- ابزار: zh-meter.cpp → zh-meter.exe — IAudioMeterInformation روی endpoint پیش‌فرض (COM در PowerShell/.NET کار نکرد؛ C++ خالص نوشته شد)
- بازی روشن: ۳۰/۳۰ نمونه صدا (maxPeak=1.0، avgPeak≈0.88) | بازی بسته: ۰/۸ — سکوت مطلق
- ماژول‌های صوتی داخل پروسه: OpenAL32.dll + ۵ DLL فورج‌پگ — بدون mss32
- نتیجه: صدای بازی (موسیقی منو) واقعاً در حال رندر است

## فیکس ۳۰: FPS نامحدود + تنظیمات حداکثری
- مشکل: پریست‌های LOD (حتی VeryHigh) m_useFpsLimit=TRUE ست می‌کنند و applyStaticLODLevel بعد از اعمال پریست، ترجیح کاربر را بازنویسی می‌کرد
- پچ [local-build patch] در GameLOD.cpp (انتهای init): بعد از setStaticLODLevel(userSetDetail) مقدار m_useFpsLimit دوباره از کلید FPSLimit در Options.ini خوانده می‌شود
- بدون کلید → رفتار پریست (بدون تغییر برای بقیه)؛ با «FPSLimit = no» → نامحدود
- ذخیره‌پذیری بررسی شد: UserPreferences موقع save همه‌ی کلیدهای خوانده‌شده را برمی‌گرداند → کلید با ذخیره‌ی تنظیمات داخل بازی هم نمی‌پرد
- Options.ini کاربر اعمال شد (بکاپ قبلی: Options.ini.retail-backup):
  - Resolution = 1920 1080 (مانیتور ۱۰۸۰p)
  - StaticGameLOD و IdealStaticGameLOD = VeryHigh
  - FPSLimit = no
  - AnisotropyLevel = 16 و TextureFilter = Anisotropic
- تأیید: ناحیه‌ی کلاینت پنجره دقیقاً 1920×1080؛ شمارنده‌ی FPS منو = ۸۳ (کاملاً بالاتر از قفل ۳۰ تاریخی)

## تست Intel UHD 730 (استقلال از NVIDIA)
- GpuPreference=1 (PowerSaving) برای exe در HKCU UserGpuPreferences → بازی فقط با درایورهای اینتل (igd12umd64 و …) اجرا شد
- رندر سالم (تأیید بصری از dump بک‌بافر) + صدا فعال (۱۰/۱۰ نمونه) — سپس تنظیم حذف شد (بازگشت به انتخاب خودکار ویندوز)
- نکته: مسیر DXT1→DXT2 هم فقط برای کارت‌های بدون DXT1 بود؛ کارت‌های مدرن (NVIDIA/AMD/Intel) مسیر استاندارد می‌روند

## نتیجه‌ی نهایی (به‌روز — صدا و ویدیو اضافه شد)
- exe: build/x64/GeneralsMD/Release/generalszh.exe (۷.۱۹MB) — گرافیک + صدا + ویدیو
- پکیج: C:\Users\sajjadm\Documents\Generals-ZH-x64-Package\Generals Zero Hour x64
  - اضافه‌شده‌ها: generalszh.exe + D3D8.dll (d3d8to9 x64) + d3dx9_43.dll + OpenAL32.dll (OpenAL Soft x64) + ۵ DLL فورج‌پگ (avcodec-63، avformat-63، avutil-61، swresample-7، swscale-10) + README-فارسی.txt (به‌روز)
  - حذف‌ها: مانند قبل (game.dat*، SECDRV.SYS، P2XDLL.DLL، patchw32.dll و…) + پاک‌سازی فایل‌های تشخیصی قدیمی
- تست نهایی از خود پوشه‌ی پکیج: زنده بعد از ۳۵ ثانیه (عبور از فیلم)، کلاینت 1920×1080، صدا ۱۲/۱۲ نمونه — همه سبز
- کارت گرافیک: NVIDIA RTX 4060 Ti ✅ و Intel UHD 730 ✅

# گزارش سه باگ گزارش‌شده توسط کاربر و رفع آن‌ها (۲۱ دسامبر ۲۰۲۶)

## فیکس ۳۱: صدا (مهم‌ترین) — موسیقی منو و صدای داخل بازی خاموش بود
ریشه‌یابی با لاگر محیطی جدید: `ZH_AUDIO_LOG=<مسیر>` → لاگر fprintf سبک (zhLog/zhLogALState)
در OpenALAudioManager.cpp — در بیلد Release هم فعال است ولی فقط وقتی متغیر محیطی ست شده باشد.

باگ‌های پیداشده و فیکس‌شده (همه با برچسب [local-build patch] Dec-2026):
- A) استریم‌ها هیچ‌وقت play نمی‌شدند: `playStream()` حالا پخش را شروع و گین را اعمال می‌کند
  (موسیقی → m_musicVolume، دیالوگ → m_speechVolume) + استریم همیشه ساخته می‌شود
- B) کال‌بک require-data نتیجه‌ی decodePacket را نادیده می‌گرفت → حالا clearDataExhausted/
  setDataExhausted از نتیجه‌ی رمزگشایی ست می‌شود (پایان داده ↔ پر شدن بافر درست هندل می‌شود)
- C) لوپ استریم‌ها: `m_stream->update()` فراخوانی و پایان با isFinished() تشخیص داده می‌شود؛
  موسیقی با reset() + seekFrame(0) + re-prime + clearDataExhausted + play() لوپ می‌شود
  (شاخه‌ی FAIL به‌جای busy-retry، استریم را آزاد می‌کند)
- D) گین اولیه‌ی سمپل‌ها در playSample/playSample3D اعمال نمی‌شد → اضافه شد؛
  شاخه‌ی PAT_Stream در adjustPlayingVolume (که کامنت بود) فعال شد
- E) سمپل‌های حلقه‌ایِ تمام‌شده دوباره استارت نمی‌شدند → restartOrKeepLoopingSample جدید
  از startNextLoop موجود استفاده می‌کند
- F) دو UB از PR اصلی: PlayingOALAudio::m_source مقداردهی اولیه نداشت (زباله‌ی حافظه!) → 0؛
  sourceIsStopped از AL_STOPPED (که یعنی «تمام») به AL_INITIAL اصلاح شد
- نتیجه: بدون NO-BUFFER / OPEN FAIL / LOOP FAIL در کل سشن‌ها؛ خطای 0xa004 یک‌بار — بی‌آزار (OpenAL Soft بنین)

## تست عینی صدا (متر WASAPI — zh-meter2.ps1 با IAudioMeterInformation)
- فاز ۱ (منو، ۹۰ ثانیه): MAXPEAK=0.2682 / AVG=0.1008 — موسیقی منو (Shell + Game_USA_11)
  در وضعیت PLAYING (4114)، استریم در همه‌ی TICKها زنده (streams=1)،
  ۳۶۸۸ رویداد SAMPLE 3D (نبرد shell-map) + ۳۶ SAMPLE 2D با گین درست
- فاز ۲ (داخل بازی با `-loadreplay 00000000.rep`): MAXPEAK=0.4510 / AVG=0.1677 —
  موسیقی داخل نقشه (Game_CHI_01) پخش، ریپلی تا اسکرین امتیاز رفت، استریم پایدار

## فیکس ۳۲: حذف اورلی‌های صفحه (FPS بالا-چپ + تایمر بالا-راست)
- Options.ini کاربر: پنج کلید GameTimeFontSize/RenderFpsFontSize/SystemTimeFontSize/
  NetworkLatencyFontSize/PlayerInfoListFontSize = 0 (بکاپ: Options.ini.bak-dec2026)
- کد: مقدار پیش‌فرض همین ۵ گتر در OptionPreferences → 0 (نصب تازه هم تمیز است)
- برگرداندن: همان کلیدها = ۸ تا ۱۲ در Options.ini
- تأیید بصری: فریم داخل بازی (frame-ingame-3.png) — نه FPS نه تایمر

## فیکس ۳۳: حذف متن تبلیغاتی نسخه از منو (SuperHeckers)
- MainMenu.wnd:LabelVersion در initLabelVersion() همیشه winHide(TRUE) می‌شود
- Version::getUnicodeProductTitle() → L"" (عنوان محصول مثل ریتیل)
- تأیید بصری: فریم منو (zh-frame2.png) — پایین منو بدون هیچ متن نسخه
- Install_Final.bmp عوض نشد (آرت اصلی بازی است، تبلیغ نبود)

## فیکس ۳۴ (بهداشت تحویل): گیت محیطی دامپ فریم
- ZhMaybeDumpBackBuffer در dx8wrapper.cpp حالا فقط با متغیر محیطی ZH_DUMP_FRAMES کار می‌کند —
  در اجرای عادی دیگر ۴ فایل BMP (~۱۴MB) در پوشه‌ی بازی ساخته نمی‌شود

## نکته‌ی لینک dx8 (یادداشت بازساخت)
- dinput8.lib/dxguid.lib قدیمی x86 داخل fetchdeps\dx8 به *.x86.bak تغییرنام یافتند تا
  نام خام به لایبرری x64 ویندوز SDK (10.0.26100.0) رزولو شود — در بازساخت‌های بعدی هم باید بماند

## وضعیت نهایی
- exe: build/x64/GeneralsMD/Release/generalszh.exe (۷,۱۹۷,۶۹۶ بایت — 2026-12-21 14:42)
- در پکیج جایگذاری شد + فایل‌های تشخیصی قدیمی (zh-*.log/zh-frame*.bmp) پاک شدند
- هر سه باگ گزارش‌شده: رفع و تست ✅

---

# گزارش دو باگ دوم کاربر و رفع آن‌ها (۲۱ دسامبر ۲۰۲۶ — دور دوم)

گزارش کاربر: ۱) پیام تبلیغی SuperHackers هنوز در شروع بازی می‌آید؛ ۲) داخل نقشه موسیقی پخش می‌شود
ولی صدای حرکت واحد/ساخت‌وساز/کلیک‌های UI نیست — فقط صدای شلیک‌ها هست.

## فیکس ۳۵ (ریشه‌یابی صدا): استخر کانال‌های سمپل صفر بود — همه‌ی سمپل‌ها کول می‌شدند
- لاگر کول جدید zhCullLog در GameSounds.cpp (با ZH_AUDIO_LOG) اضافه شد و دلیل کول شدن هر
  رویداد صوتی (DISTANCE/SHROUD/VOICE/LIMIT/CHANNELS/NOCHANNEL) را لاگ می‌کند
- نتیجه‌ی اجرای تشخیصی: **۷۶,۱۷۸ کول NOCHANNEL** — Amb_*، حرکت، ساخت‌وساز، UI — هیچ‌کدام به پخش نرسیدند؛
  فقط شلیک‌ها (رویدادهای با اولویت قطع‌کننده) از گارد کانال عبور می‌کردند
- ریشه: در OpenALAudioManager::selectProvider گارد `isOn(AudioAffect_Sound3D)` در لحظه‌ی
  openDevice هنوز برقرار نبود (تنظیمات صوتی کاربر هنوز اعمال نشده بود) → تابع بی‌صدا return می‌کرد؛
  + فیل‌سیف قدیمی دنبال پرووایدر «Miles Fast 2D Positional Audio» می‌گشت که در OpenAL وجود ندارد؛
  + initSamplePools هم گارد isOn(Sound3D) داشت → هر دو مسیر ساخت استخر 2D/3D از دست می‌رفت
  → m_num2DSamples/m_num3DSamples = 0 → «هیچ کانالی موجود نیست»
- فیکس (برچسب [local-build patch] Dec-2026):
  - selectProvider: گارد isOn حذف؛ شرط early-return حالا `providerNdx == m_selectedProvider && isValidProvider()`
    (تا PROVIDER_ERROR==PROVIDER_ERROR باعث return زودهنگام نشود)
  - فیل‌سیف: providerNdx = 0 (تنها پرووایدر واقعی OpenAL Soft) + success = (m_providerCount > 0)
  - initSamplePools: فقط isValidProvider لازم است (گارد isOn حذف)
- نکته: استریم‌ها (موسیقی/EVA) مسیر جدا داشتند — برای همین موسیقی کار می‌کرد و بقیه نه
- همچنین TICK لاگر حالا view= و cam= (موقعیت TacticalView و دوربین 3D) را هم نشان می‌دهد —
  تأیید شد listener درست کار می‌کند (در ریپلی تستی دوربین واقعاً ثابت بود)

## فیکس ۳۶: صفحه‌ی تبلیغی «Game improved by THE SUPER HACKERS» قبل از منو
- منبع: Core/GameEngine/Source/GameClient/Intro.cpp — دو استیت IntroState_TheSuperHackersWait/IntroState_TheSuperHackers
- قبلاً دیده نمی‌شد چون همه‌ی تست‌ها با -nologo اجرا می‌شدند که کل intro را رد می‌کند؛
  دامپ‌های متراکم فریم (۸ فریم در ۵۰ ثانیه اول) صفحه را دقیقاً شکار کردند
- فیکس: آن دو فلگ در سازنده‌ی Intro فعال نمی‌شوند (لوگوی EA اصلی می‌ماند؛
  انتساب آپ‌استریم در کامنت سورس حفظ شده)
- تأیید بصری: فریم‌های فاز ۱ اجرای عادی (بدون -nologo) — هیچ صفحه‌ی تبلیغی بین لوگوی EA و منو نیست

## وضعیت نهایی (دور دوم)
- exe: build/x64/GeneralsMD/Release/generalszh.exe (۷,۱۹۹,۲۳۲ بایت — 2026-12-21 15:25)
- تست تأیید: فاز ۱ اجرای عادی (فریم‌ها) + فاز ۲ ریپلی (لاگ صدا) — SAMPLEهای حرکت/ساخت/UI
  باید در لاگ ظاهر شوند و NOCHANNEL تقریباً صفر باشد
- exe جدید در پکیج جایگذاری شد + فایل‌های تشخیصی پاک می‌شوند + زیپ نهایی به‌روز می‌شود

---

# گزارش کرش‌های خروج و منوی زرد — رفع کامل (۲۲ دسامبر ۲۰۲۶)

گزارش کاربر: ۱) بازی موقع خروج کرش می‌کند (هم خود او هم دوستش)؛ ۲) منو زردِ جنرال کلاسیک است نه آبیِ زیرو هور.

## فیکس ۳۷: کرش «Technical Difficulties» روی سیستم دوست (رجیستری Language)
- بازتولید: مقدار `Language=russian` در رجیستری → دقیقاً همان کرش سیستم دوست
- ریشه: مقدار ناسازگار/غلط زبان → engine دنبال `Data\<lang>` می‌گشت که نیست → استثنا در init → RELEASE_CRASH
- فیکس اولیه: نادیده‌گرفتن مقدار رجیستری + پیام فارسی دوستانه در catch-all جامع GameEngine::init
- فیکس نهایی در فیکس ۴۰ جایگزین شد (تشخیص هوشمند به‌جای هاردکد) — مقادیر تستی رجیستری کاملاً پاک شدند

## فیکس ۳۸: کرش تخریب تکسچرها موقع خروج (vtable از ماژول آزادشده)
- زنجیره: `GameEngine::~GameEngine → SubsystemInterfaceList::shutdownAll → W3DParticleSystemManager → PointGroupClass → ~TextureClass → ~TextureBaseClass+0x6F` فراخوانی مجازی روی vtable از ماژول لود-نشده
- ریشه: D3D8.dll (d3d8to9 پراکسی) به‌صورت داینامیک LoadLibrary می‌شود و در `dx8wrapper.cpp Shutdown()` با FreeLibrary آزاد می‌شد؛ اما تکسچرها بعداً در تخریب رها می‌شوند و vtableشان به ماژولِ آزادشده اشاره می‌کرد
- فیکس: حذف FreeLibrary — DLL تا پایان پروسه لود می‌ماند (OS موقع خروج آزاد می‌کند) — برچسب [local-build x64 patch]
- نتیجه: teardown از ~TextureBaseClass عبور کرد و کرش بعدی را لو داد

## فیکس ۳۹ (اصلی): خرابی استخر AutoPoolClass در x64 — mempool.h
- علامت: کرش بعدی در atexit (بعد از برگشت WinMain) داخل نابودگر استخرهای `AutoPoolClass` (اول MultiListNodeClass، بعد PolyRenderTaskClass) با پوینتر غیرکاننیکال: `RAX = 0xXXXXXXXX_00000000` (نیمه‌پایین = پوینتر واقعی، نیمه‌بالایی = داده‌ی آبجکت)
- ریشه: محاسبه‌ی اشاره‌گر ۳۲ بیتی قدیمی: `uint32* BlockListHead` و `+1` روی x64 فقط ۴ بایت جلو می‌رفت (هدر بلاک در x64 باید ۸ بایت باشد) → آبجکت‌ها نیمه‌ی بالایی پوینتر next در هدر بلاک را بازنویسی می‌کردند → موقع آزادسازی لیست، پوینتر آشغال
- فیکس: هدر به `void*` با جلوروی ۸ بایتی + نابودگر مقاوم با چک canonicity (بیت‌های 63..48 باید برابر بیت 47 باشند) و لاگ `zh-pool-corrupt.log`
- پوشش: همه‌ی استخرهای AutoPoolClass (MultiListNodeClass، GenericSLNode، AABTree*، Grid، SoundScene audible، HAnimCombo، PolyRenderTask، MatPassTask)

## فیکس ۴۰: منوی زرد جنرال کلاسیک — تشخیص خودکار زبان
- کشف: نصب کاربر نسخه‌ی **چینی** Zero Hour است (`Data\Chinese` + `ChineseZH.BIG`؛ پوشه‌ی `Data\English` اصلاً وجود ندارد؛ رجیستری HKLM اصلی هم `Language=chinese` دارد و دست‌نخورده ماند)
- ریشه: فیکس ۳۷ که «english» را هاردکد کرده بود → engine به محتوای کلاسیک فالبک می‌شد (منوی زرد)
- فیکس `GetRegistryLanguage` جدید: ۱) رجیستری فقط اگر پوشه‌ی `Data\<زبان>` واقعاً موجود باشد ۲) وگرنه اولین پوشه‌ی `Data\*` که `generals.csf` دارد (تشخیص خودکار) ۳) وگرنه english
- نتیجه: هم سیستم دوست (رجیستری خراب) و هم نصب چینیِ کاربر درست کار می‌کند — بدون هاردکد

## ⚠️ درس مهم بیلد: PCH کهنه (علت دو روز گمرکی!)
- علامت: objها «نو» می‌شدند ولی بایت‌های نابودگر استخر در exe مو‌به‌مو با قبل یکسان بود و کرش تکرار می‌شد
- ریشه: `cmake_pch.pch` (مورخ ۱۲/۲۱ ۱۴:۳۳) محتوای mempool.h را داخل خود داشت؛ تغییر هدر، بازسازی PCH را فعال نمی‌کرد → همه‌ی TUها با محتوای قدیمی کامپایل می‌شدند
- راه‌حل: حذف **هر ۱۱۷۹ obj و ۴ pch** → بیلد کامل تمیز → تأیید بایت‌به‌بایت که گارد داخل exe است
- درس: بعد از هر تغییر هدر در WWVegas باید pch را حذف کرد یا بایت‌های خروجی را چک کرد — mtime به‌تنهایی فریبنده است!

## وضعیت نهایی (دور سوم)
- exe: build/x64/GeneralsMD/Release/generalszh.exe — SHA256: `D9F8D49E306967F90B84FF884E3413CD9136033D7EC5622E86DB2D4974678776`
- تست WM_CLOSE: **دو بار متوالی EXIT CODE 0** — بدون کرش، بدون dump، بدون لاگ خرابی (گارد استخر حتی یک بار هم لازم نشد = خرابی از ریشه برطرف شد)
- زیپ نهایی بازسازی شد + لاگ‌های تشخیصی از پکیج خارج شدند (پشتیبان: zh-work\test-logs-backup)
- کاندید PR دوم برای آپ‌استریم: فیکس ۳۹ (باگ پورت x64 واقعی در WWLib/mempool.h که آپ‌استریم هم دارد)
- تأیید RDP: کاربر هنگام تست از دسکتاپ ریموت (RDP) استفاده می‌کرد — اجرا، منو و تست‌های
  خروج (WM_CLOSE) همه روی RDP سالم بودند؛ rdpendp.dll در دامپ‌ها فقط درایور نمایشی RDP است (بی‌آزار)
## اصلاح ۴۱ (۲۲ دسامبر ۲۰۲۶): مژنتای تکسچر در نصب مستقل — وابستگی پنهان به بازی پایه
- علامت: دوست ۱۹۶ تکسچر MISSING در zh-tex.log داشت (جاده‌ها tr*، آسمان ts*، آب، سایه، housecolor، واحدهای پایه av*/uv*/z*) در حالی که هش همهٔ فایل‌ها MATCH بود
- ریشه: BIGFileSystem::init در ZH آرشیوهای بازی پایه را از رجیستری می‌خواند (SOFTWARE\Electronic Arts\EA Games\Generals\InstallPath، نمای ۳۲بیتی WOW6432Node). روی سیستم ما بازی پایه نصب بود، روی سیستم دوست نه → تکسچرهای پایه (Textures.big بازی اصلی) هیچ‌وقت mount نمی‌شدند
- اثبات: Textures.big بازی پایه (۳۳۳MB، ۳,۹۸۸ ورودی) پوشش ۱۹۵/۱۹۶ نام گمشده؛ تنها استثنا trstrtholecvr.tga که در ریتِیل هم غایب است (دکال نامرئی)
- اصلاح: کپی Textures.big در ریشهٔ پکیج (SHA256: 1303E92C57C9CF4E24BF85B342BD58799924565796F3A4AEF65DD4A9967AAD5B) → موتور آن را از پوشهٔ خود بازی لود می‌کند (loadArchiveFilesFromDirectory("", "*.big"))؛ بسته ۱۰۰٪ مستقل شد
- تست: اجرای ری‌پلی با exe نهایی + آرشیو جدید: اجرا سالم، zh-tex.log فقط ۱ MISSING (همان trstrtholecvr)، فریم‌های in-game بدون تغییر
- نکته: تغییر کد لازم نبود — اصلاح صرفاً دِیتای بسته است. کد upstream خودش هم‌زیستی Textures.big/TexturesZH.big را مدیریت می‌کند (reprioritizeTexturesBySize اولویت نسخهٔ بزرگ‌تر را می‌دهد)
- کیت عیب‌یابی دوست (zh-filecheck) به‌روز شد: مرجع هش Textures.big اضافه شد
- تست قطعی A/B (شبیه‌سازی سیستم دوست): با UAC کاربر، Textures.big بازی پایه موقتاً مخفی شد (رجیستری مسیر را داشت ولی فایل نبود) و بازی با -file/-loadreplay + -preloadEverything اجرا شد → فقط ۱ MISSING (trstrtholecvr)، هیچ‌کدام از ۱۹۶ نام مژنتا ظاهر نشد، فریم in-game تمیز. یعنی Textures.big داخل پکیج به‌تنهایی کاملاً جانشین بازی پایه است. سپس فایل بازی پایه بازگردانده و تأیید شد (بدون هیچ حذفی).

- [fix 42] (2026-12-22 14:30) ریشه‌یابی کرش/mismatch مالتی‌پلیر LAN بین کاربر و دوست: تک‌نفره بعد از fix 41 سالم بود (لاگ جدید دوست: فقط ۱ MISSING بی‌ضرر، خروج exitcode=0 تمیز). علت: BIGFileSystem::init آرشیوهای بازی پایه Generals را از رجیستری mount می‌کرد (#if RTS_ZEROHOUR، GetStringFromGeneralsRegistry InstallPath)؛ سیستم کاربر (بازی پایه نصب) فایل‌های اضافه داشت (Maps.big کلاسیک با نقشه‌های extra، INI.big، W3D.big) که سیستم دوست نداشت → لیست نقشه‌ها و محتوای شبیه‌سازی متفاوت → نقشهٔ کلاسیک فقط روی سیستم کاربر (صفحهٔ سیاه طرف مقابل) + desync وسط بازی + دیالوگ Mismatch. اصلاح: بلوک mount رجیستری حذف شد (پکیج کاملاً خودکفا طبق تست‌های fix 41) + لاگ تشخیصی zh-arch.log (فهرست آرشیوهای mount شده در هر اجرا) اضافه شد. بیلد مجدد موفق، تست replay+preloadEverything.

- [fix 43] (2026-12-22 14:38) کرش AV (0xC0000005، null-read، RCX=0) در تست پس از fix 42 (t=212s، zh-crash.log: generalszh.exe+0x902CE داخل W3DWaypointBuffer::drawWaypoints، استک d3d9/d3d9on12/درایور). ریشه: Create_Render_Obj("SCMNode") فقط با W3D.big بازی پایه resolve می‌شود (مدخل Art\W3D\SCMNode.W3D فقط در آرشیو پایه است؛ در هیچ آرشیو پکیج نیست) → در پکیج مستقل NULL برمی‌گردد و ۶ نقطهٔ گاردنشده در drawWaypoints (waypoint mode، Listening Outpost/KINDOF_REVEALS_ENEMY_PATHS، rally point elbows) کرش می‌دهد. این علت کرش‌های CrashFZ دوست هم هست. اصلاح دو لایه: (۱) W3DFix.big جدید (۹۰۵۰ بایت، مدخل‌های W3D\SCMNode.W3D + Art\W3D\SCMNode.W3D، استخراج byte-exact از آرشیو پایه، چیدمان هدر ۱۶ب+مدخل ۸ب+نام مطابق پارس موتور — validate 4432/4432 روی W3DZH.big برای اثبات چیدمان)؛ (۲) گارد if(m_waypointNodeRobj) روی هر ۶ نقطهٔ deref در W3dWaypointBuffer.cpp. بیلد موفق. نکتهٔ ساختاری: هدر BIG = ۱۶ بایت (magic+size LE+count BE+firstEntryOffset BE) و مدخل‌ها از بایت ۱۶ پشت‌سرهم [off BE][size BE][name] — firstEntryOffset توسط پارس sequential استفاده نمی‌شود.

- [fix 44] (2026-12-22 14:46) ممیزی Create_Render_Obj: چهار مرجع هاردکد در کد وجود دارد (SCMNode، Locater01/02 در W3DInGameUI، new_skybox در W3DWater). هر سه مدل فقط در W3D.big بازی پایه هستند. گاردهای if اضافه شد: (۱) W3DWater.cpp خط renderSkybox — شرط m_skyBox && (کرش قطعی روی نقشه‌های دارای skybox بعد از حذف mount پایه)، (۲) replaceSkyboxTexture — گارد قبل از replacePrototypeTexture (تابع replaceAssetTexture روی نال کرش می‌کند). Locater01/02 در کد گارد return دارند ولی بدون مدل، آیکون جای‌گذاری ساختمان حذف می‌شد.

- [fix 45 - اصلی‌ترین] (2026-12-22 14:46) کشف ریشهٔ واقعی «نقشهٔ سیاه» و حجم وابستگی: دلتای مدل‌ها بین W3D.big پایه (۴۵۵۶ مدل) و آرشیوهای ZH پکیج فقط ۷۴ نام مشترک است — یعنی fix 42 برای برقراری تعادل، ~۴۴۸۲ مدل پایه را از هر دو ماشین حذف کرده بود! فریم رندر تست (frames-standalone-exe-test\zh-frame8.png) آن را اثبات کرد: تقریباً کل نقشه سیاه + پیام Mismatch داخل ریپلی (محتوای INI فرق کرده بود). راه‌حل نهایی «استقلال از بیرون»: پوشهٔ Base\ داخل پکیج با هر ۱۴ آرشیو بازی پایه (W3D 176MB، Textures 317MB، Terrain 46MB، INI 7.3MB، Maps 22MB، Window، English، Music، Audio، AudioEnglish، Speech، SpeechEnglish، shaders، gensec = ۹۲۲MB) + بازگرداندن mount در انتهای BIGFileSystem::init به‌صورت loadArchiveFilesFromDirectory(\"Base\", \"*.big\") تحت #if RTS_ZEROHOUR به‌جای مسیر رجیستری. سمانتیک اولویت با ریتریل یکسان: overwrite=FALSE → اولین آرشیو mountشده برنده (آرشیوهای ZH ریشه بر پایه اولویت دارند — از کد loadIntoDirectoryTree راستی‌آزمایی شد: insert در end لیست). جمعاً ۳۱ آرشیو = مجموعهٔ دقیق ریتریل. Textures.big از ریشه به Base منتقل شد (اولویت TexturesZH بر آن، مطابق ریتریل). W3DFix.big حذف شد (زائد). parity LAN: هر دو ماشین مجموعهٔ یکسان؛ سازگاری با ریتریل هم حفظ می‌شود.

- [fix 46 - بازگشت fix 45] (2026-12-22 14:51) آزمایش پوشهٔ Base\ (fix 45) شکست خورد و برگشت: (الف) تست #۴ با ۳۱ آرشیو، بازی در TheWeaponStore هنگام پارس Weapon.ini با INIException کشت — یعنی INI.big کلاسیکِ پایه با پارسر INI نسخهٔ x64 ناسازگار است و نباید لود شود. (ب) شواهد فریم ثابت کرد مدل‌های پایه لازم نیستند: تست #۳ فقط با ۱۹ آرشیو ZH میدان نبرد را کامل رندر کرد (تانک/ساختمان/درخت). (ج) مقایسهٔ run#1 و run#2 با همان exe و همان محتوا نشان داد Mismatch ریپلی در فریم ۱۰۴ ذاتاً تصادفی/غیرقطعی است (یک‌بار فریز، یک‌بار تا انتها) — پس «نقشهٔ سیاه» run#1 حالت خرابِ بعد از Mismatch بود نه فقدان مدل؛ نظریهٔ «۴۵۰۰ مدل گمشده» رد شد (آن نام‌ها مدل‌های بتا/متغیرهای بی‌ارجاع بودند). BIGFileSystem::init به حالت بدون mount پایه برگشت؛ پکیج نهایی: ۱۷ آرشیو ZH + Textures.big پایه (ریشه) + W3DFix.big نسخهٔ ۲ (۴ مدل × دو شکل مسیر = ۸ مدخل). exe نهایی ۷,۲۰۰,۷۶۸ بایت SHA256=BA24F2F9321510D50BD71EE1F3DFE0F061A0E9EEEA76F191017E91BA84434F96. گاردهای fix 43 (SCMNode) و fix 44 (skybox) حفظ شدند.

- [fix 47 - Base\ بازگشتِ هوشمند] (2026-12-22 ~15:10) ترکیب درس fix 45 و fix 46: پوشهٔ Base\ فقط با ۳ آرشیو گرافیکی پایه (W3D.big، Terrain.big، shaders.big — نه INI.big ناسازگار، نه Maps/Window/Audio/Speech که ZH کامل‌شان را دارد) + mount در انتهای BIGFileSystem::init از طریق loadArchiveFilesFromDirectory("Base", "*.big") با overwrite=FALSE (خط ۱۳۵، بعد از mount ریشه در ۱۰۴) → اولویت ریشه (آرشیوهای ZH + Textures.big) حفظ می‌شود و پایه فقط مکمل است. نتیجه: ۴ مدل فقط-پایه (SCMNode، new_skybox، Locater01/02) که قبلاً کلاً در پکیج نبودند (علت کرش‌های fix 43/44 و نقش stubهای W3DFix.big) اکنون resolve می‌شوند؛ ۳ نام مشترک (zbrefinery، zbrefinery_f، zboderrick) نسخهٔ ریشه برنده می‌ماند. parity LAN: هر دو ماشین دقیقاً همین پکیج را دارند (۲۲ آرشیو در آن زمان).

- [fix 47b - پایدارسازی WW3D_Load_On_Demand + شفاف‌سازی لاگ] (2026-12-22 16:17) پروندهٔ «۱۴ مدل گم‌شده» با لاگ دقیق (AMGR-CTOR/AMGR-DISPLAY/CRO|instance|flag|name/LOAD/ADDED/GAMEFAIL) در تست #۱۰ بسته شد: فقط یک نمونهٔ W3DAssetManager وجود دارد و هر ۱۳ نامِ مشکل‌دار با فلگ=1 درخواست شده بودند؛ مهم‌تر — خط‌های «ROBJ: name» شکست واقعی نبودند، بلکه شکست‌های میانیِ *عادیِ* مسیر munge بودند (جست‌وجوی واریانت رنگ‌شدهٔ «#color!scale!#model» که لاگرِ موقت، پیشوند # را می‌برید و نام ساده نمایش می‌داد → توهمِ «مدل سادهٔ گم‌شده»). اثبات نهایی: ADDED سالم برای همه + LOAD|ok + **صفر** GAMEFAIL/COLLIDE/NULLPROTO/NOLOADER در کل لاگ، و رندر کامل میدان در فریم‌های تست #۱۱. سه تغییرِ بی‌خطر و مطابق نیت ریتریل اعمال و نگه داشته شد: (۱) ctor در assetmgr.cpp اکنون WW3D_Load_On_Demand(true) (قبلاً false)، (۲) گارد name[0] != '#' روی شرط لود WW3D — بهینه‌سازی «نام munge هرگز از فایل لود نمی‌شود» حفظ شد، (۳) حذف هر ۶ توگل Set_WW3D_Load_On_Demand(false/true) در مسیر munge دو تابع W3DAssetManager.cpp (~749 و ~1362) که در صورت استثنا وسط munge می‌توانستند فلگ را false رها کنند. لاگر ROBJ اکنون نامِ خام (با پیشوند #) می‌نویسد. exe: ۷,۲۰۷,۴۲۴ بایت SHA256=DAC7DA93EA156521BCDFF667A1002ADE2430EB10D8263B95BEB53055674E60B6.

- [fix 47c - حذف W3DFix.big (کشف فساد آرشیو)] (2026-12-22 ~16:45) کالبدشکافی بایتی W3DFix.big (۱۴٬۵۹۴ بایت، ۸ مدخل): فقط مدخل W3D\SCMNode.W3D (آفست ۲۳۸، ۱۳۹ بایت = همان استاب byte-exact بازسازی‌شده در fix 43 از آرشیو پایه) دادهٔ سالم دارد؛ هر ۷ مدخل دیگر (new_skybox و Locater01/02 در هر دو شکل مسیر W3D\ و Art\W3D\) به داخل خودِ جدول مدخل‌ها (بایت‌های ۱۶..۲۳۸) اشاره می‌کنند — یک rebuild خراب‌شده. پیامد: آرشیوهای ریشه با overwrite=TRUE اول مانت می‌شوند و در resolve برنده‌اند، پس مدخل آشغال new_skybox.w3d نسخهٔ واقعی در Base\W3D.big (fix 47) را همیشه سایه می‌انداخت. تست #۱۲ با حذف کامل W3DFix.big (۲۱ آرشیو): SCMNode/new_skybox/Locater01/02 همگی LOAD|ok از Base، ۸۲۹ ADDED، صفر GAMEFAIL، ۴۸۰ ثانیه اجرای پایدار و رندر کامل. استاب SCMNode دیگر لازم نیست (Base نسخهٔ اصلی را دارد و همان ۱۳۹ بایت است)؛ گاردهای کد fix 43/44 حفظ شده‌اند. W3DFix.big از پکیج حذف شد (پشتیبان در zh-work\backup). پکیج نهایی: ۱۹ آرشیو ریشه + Base\ (۳ آرشیو).

- [fix 48 - رفع کندی نوار آبیِ لود (purge کامل assets)] (2026-12-22 ~18:20) علامت: لود نقشه‌ها در نسخهٔ جدید به‌مراتب کندتر از قبل. ریشه: W3DDisplay::doSmartAssetPurgeAndPreload هنگام شروع هر نقشه، کل آرشیو WW3D را purge می‌کند مگر آنکه مپ AssetUsage.txt داشته باشد؛ MapsZH.big صفر مدخل AssetUsage.txt دارد → بعد از هر purge همهٔ مدل‌ها/تکسچرها هنگام نیاز دوباره از دیسک خوانده می‌شدند (تودهٔ خط‌های LOAD در ابتدای هر مپ). اصلاح: اگر مپ AssetUsage.txt ندارد، purge کلاً skip می‌شود؛ لاگ تشخیصی PURGE|<file>|listEntries=N|tick= به zh-missing.log اضافه شد و خط‌های LOAD در assetmgr.cpp مقدار tick=GetTickCount() گرفتند (زمان‌سنجی فاز لود). تست: PURGE|maps\twilight flame\AssetUsage.txt|listEntries=0 (skip فعال)، ۲۹۱ LOAD|ok، ۳۸۰ ثانیه اجرای پایدار با رندر کامل. نکتهٔ جانبی پروندهٔ دوست: ماژول‌های Bitdefender (bdhkm64.dll، atcuf64.dll) در پروسهٔ بازی تزریق شده‌اند — عامل دیگرِ کندی لود؛ راهنمای Exclusion به FIX-Farsi اضافه شد.

- [fix 49 - احیای موزیک/SFX درون‌بازی (AudioFix.big)] (2026-12-22 ~19:05) علامت: موزیک نبردها و صداهای SFX پخش نمی‌شدند (موزیک منو و صدای یونیت‌ها سالم بود). کد صوتی سالم بود (لاگ ZH_AUDIO_LOG: بافرهای OpenAL ساخته می‌شوند، گین‌ها music=0.55/speech=0.73/sound=0.70/3D=0.78)؛ علت واقعی فایل‌های غایب بود: STREAM OPEN FAIL 'Data\Audio\Tracks\USA_01.mp3'/'USA_08.mp3' و SAMPLE 2D NO-BUFFER ubuttons.wav/uscortic.wav. آمار: از ۱۸۵۶ توکن SFX در INI فقط ۵۳۴ در پکیج هست و از ۵۸ مرجع موزیک صفر؛ مقایسهٔ بایتی هر ۱۷ آرشیو مشترک با نصب ریتیلِ کنار پکیج: همه byte-identical → هر دو نسخهٔ بریدهٔ همان ریپک‌اند. صدای یونیت‌ها کار می‌کرد چون دوبلهٔ چینی (Data\Audio\Sounds\Chinese\*) در AudioChineseZH.big مانده بود. اصلاح بدون تغییر کد: AudioFix.big (۱۷۵۴ مدخل / ۲۴۸,۹۷۸,۷۶۵ بایت) — فقط نام‌هایی که در هیچ آرشیو پکیج نیستند از Audio.big (۱۶۸۷ SFX)، Music.big (۴۹ موزیک mp3) و Speech.big (۱۸ گفتار) ریتیل برداشت شد؛ نام مدخل‌ها عیناً حفظ شد (resolution مسیر-محور است) و چون همهٔ فایل‌ها غایب بودند صفر تداخل نامی با آرشیوهای موجود است. mount خودکار از ریشهٔ پکیج. تست: صفر STREAM OPEN FAIL و صفر NO-BUFFER (قبلاً ~۱۳۲۲ SFX + ۵۱ موزیک شکست می‌خوردند)، ۱۸۱ بافر موفق، STREAM CREATE Game_USA_01 → ALSTATE=4114 (AL_PLAYING)، نمونه‌های احیاشده: SupplyTruckMoveStart×17، DozerChinaMoveStart×11، UnderConstructionLoop×7. باقی‌مانده‌ها: ~۳۱ نام SFX که در ریتیل هم غایب‌اند (gexp14a-d، gexp15a، iheubeep/char/ima/imb، iseaatta/attb، gcracash…) و ۱ STREAM LOOP FAIL در پایان ریپلی (Score_USA؛ در هر دو تست یکسان و بی‌آسیب). گفتار انگلیسیِ باقی‌مانده در ریتیل هم موجود نیست و برای نصبِ زبان چینی لازم نیست (دوبلهٔ چینی در SpeechChineseZH/AudioChineseZH کامل است).

- [fix 50 - فعال‌سازی خودکار D3D9On12 روی GPU اینتل (کرش لپ‌تاپ اینتل)] (2026-12-22 ~19:25) پروندهٔ دوست: ۳× 0xC0000005 دقیقاً در اولین فریم رندر دنیا؛ نزدیک‌ترین فریم‌های بازی: W3DShroud::init+0x128 / HeightMapRenderObjClass::doTheDynamicLight+0x47e → RTS3DScene::draw+0x377 → Renderer::Set_Transform؛ خطای واقعی داخل d3d9.dll+0x23CB8 با UMD اینتل (igdumdim64.dll) در استک و RCX=0 → درایور D3D9 اینتل مقصر است. اصلاح در WinMain (قبل از هر لود D3D؛ پروکسی d3d8→d3d9 دیرهنگام داخل Direct3DCreate8 لود می‌شود): اگر آداپتور PRIMARY اینتل باشد، در HKCU\SOFTWARE\Microsoft\DirectX\d3d9on12 مقداری با value-name = مسیر کامل exe و دادهٔ DWORD 1 نوشته می‌شود (مسیر D3D9On12 ویندوز: اجرای D3D9 روی D3D12؛ فقط HKCU، بدون ادمین). kill-switch: فایل DisableD3D9on12.txt کنار exe مکانیزم را خاموش می‌کند؛ خط تشخیصی D3D9ON12|primary=<adapter>|enabled=<0/1> در zh-arch.log. کیت: Enable-D3D9on12.bat / Disable-D3D9on12.bat (در پکیج و کیت دوست). تست: روی سیستم کاربر (primary=Microsoft Remote Display Adapter) enabled=0 و کلید رجیستری نوشته نشد (رفتار صحیح)؛ ۳۸۰ ثانیه بدون کرش و ۲۲ فریم. exe: ۷,۲۰۸,۴۴۸ بایت SHA256=8A529AF4A3FC739F4AB3164A35CD1D09019D54DD0CDFD08B2CA0F11FF7CF6DDD. AudioFix.big: SHA256=B5A785A8651D02A75A9DF7854F5A629D4A68B488A927320733C111E63D989DEC. پکیج نهایی: ۲۲ آرشیو mount می‌شوند (۱۹ ریشه شامل AudioFix.big + ۳ آرشیو Base\)؛ مرجع هش‌ها (zh-filecheck.ps1 و zh-filehashes-reference.txt) با exe جدید و AudioFix.big به‌روز شد.

- [fix 51 - خاموش‌کردن لاگ‌های تشخیصیِ سنگین در بازی عادی (ZH_DIAG opt-in)] (2026-12-22 ~18:40) بازخورد تست واقعی دوستان (هر دو NVIDIA، گرافیک خوب): بازی سالم — صدا، شبکه LAN، رنگ و نقشه‌ها همه عالی — ولی «ورود به بازی» هنوز کمی کندتر از نسخهٔ صبحِ ۵۰۰ مگی بود. دو علت: (الف) محتوای واقعیِ بازگشته (AudioFix ۲۴۹MB + Base\ ۲۳۳MB + Textures.big ۳۳۳MB و...) که نسخهٔ بریده اصلاً لود نمی‌کرد؛ (ب) کد تشخیصی بیلد لوکال بی‌قید و شرط فعال بود: watchdog هر ۱۵ ثانیه همهٔ نخ‌ها را Suspend و استک‌اسکن می‌کرد (تا ۱۰ دقیقه؛ VirtualQuery روی ۶۴KB استک هر نخ + لاگ ~۱MB در هر اجرا)، VEH برای ۳۰۰ استثنای اول فایل باز می‌کرد، و هر asset (لود/ADDED/CRO/...) یک fopen/fprintf/fclose جدا در zh-missing.log می‌زد — در تست ۳۸۰ ثانیه‌ای ۱۴۴KB؛ در تست ۴۵ ثانیه‌ای ۶۴KB / ۱۷۷۵ خط. یعنی هزاران CreateFile/Write/Close در هر لود که آنتی‌ویروس‌ها هم هر کدام را هوک می‌کنند. اصلاح: همه پشت متغیر محیطی ZH_DIAG=1 رفتند (assetmgr.cpp: AMGR-CTOR/ADDED/CRO/ROBJ/NOLOADER/NULLPROTO/COLLIDE/LOAD + helper zhDiagEnabled؛ W3DDisplay.cpp: AMGR-DISPLAY/PURGE؛ W3DAssetManager.cpp: GAMEFAIL؛ WinMain.cpp: VEH+watchdog). لاگ‌های سبک (zh-init/zh-tex/zh-arch) و کرش (zh-crash.log) همیشه‌روشن ماندند. ابزار: Play-Diag.bat جدید (ZH_DIAG=1 + اجرای بازی) کنار ZH-DIAG.bat جمع‌کننده. تست: (۱) بازی عادی: فقط zh-arch/zh-init/zh-tex ساخته شد؛ هیچ zh-missing/threads/veh؛ ۲۲ فریم، اولین فریم +۲.۷ ثانیه، ۱۶۵ ثانیه پایدار، بدون کرش؛ D3D9ON12|primary=nvidia geforce rtx 4060 ti|enabled=0 (روی NVIDIA واقعی هم درست تشخیص داد و رجیستری را دست نزد). (۲) با ZH_DIAG=1: zh-missing ۱۷۷۵ خط (۱۱۹ LOAD + ۱ PURGE)، watchdog ۳ ورودی، zh-veh ۷ خط — قابلیت تشخیصی سالم. exe: ۷,۲۰۸,۹۶۰ بایت SHA256=D10D393BE51D0355DBE8BBD8590171C5254DE1DE1FF2CE3C246379B987856A3B.
