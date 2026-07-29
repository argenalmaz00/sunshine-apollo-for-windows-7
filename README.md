Сгенерированы README.md от ChatGPT

# Apollo для Windows 7 SP1 x64

Неофициальная модификация [официального Apollo от ClassicOldSong](https://github.com/ClassicOldSong/Apollo), адаптированная для Windows 7 SP1 x64.

Это независимый порт. Он не является официальной версией Apollo и не означает, что ClassicOldSong официально поддерживает Windows 7.

Основа порта: Apollo commit `adc5c5a0bd80831ce495434bb16aee2cd4175fb8`.

## Скачать стабильную версию

- [GitHub Releases](https://github.com/argenalmaz00/sunshine-apollo-for-windows-7/releases) — страница стабильных выпусков.
- [Скачать Apollo-Windows7-x64-Setup.exe напрямую](release-packages/Apollo-Windows7-x64-Setup.exe).
- [Скачать Portable ZIP напрямую](release-packages/Apollo-Windows7-x64-crash-hardened-47d85521.zip).
- [Проверить SHA-256](release-packages/SHA256SUMS).

Установщик не подписан коммерческим сертификатом. Перед запуском проверьте SHA-256. Требуется Windows 7 SP1 x64 с официальными обновлениями поддержки SHA-2. Extended Kernel, подмена системных DLL и режим совместимости не требуются.

## Установка

1. Запустите `Apollo-Windows7-x64-Setup.exe` от имени администратора.
2. Программа будет установлена в `C:\Program Files\Apollo for Windows 7`.
3. Установщик добавит TCP/UDP-правила Windows Firewall для Apollo.
4. Будет создана и запущена автоматическая служба `ApolloService`.
5. Откройте Apollo через меню «Пуск» или значок tray.
6. Выполните настройку и PIN pairing через локальный HTTPS Web UI.

Служба запускает Apollo в активной пользовательской сессии, чтобы были доступны рабочий стол, захват экрана и tray. Журнал службы:

```text
%WINDIR%\Temp\sunshine.log
```

Удаление выполняется через «Программы и компоненты». Служба и правила Firewall удаляются автоматически.

## Состояние функций

| Функция | Состояние | Описание |
| - | - | - |
| Запуск на Windows 7 SP1 x64 | Работает | Современные обязательные импорты WinAPI удалены или заменены |
| HTTPS Web UI | Работает | HTTPS и проверка сертификатов сохранены |
| PIN pairing | Работает | Используется обычное PIN-подключение |
| Список и запуск приложений | Работает | Использован Win7-совместимый запуск процессов |
| Клавиатура и мышь | Работает | Стандартный удалённый ввод Apollo |
| Touch и pen | Частично | Mouse backend поддерживает одно касание |
| Захват физического экрана | Работает | Используется GDI BitBlt полного кадра |
| Системный звук | Работает | WASAPI loopback для Windows 7 |
| Tray | Работает | Доступен в активной пользовательской сессии |
| Автоматическая служба | Работает | Устанавливается как `ApolloService` |
| Software H.264 encoding | Работает | Основной программный backend кодирования |
| NVIDIA hardware encoder | Не поддерживается | NVENC backend не заявлен как совместимый в этой версии |
| Intel hardware encoder | Не поддерживается | Intel Quick Sync/oneVPL backend не заявлен как совместимый |
| HDR | Не поддерживается | В Windows 7 profile принудительно используется SDR |
| SudoVDA virtual display | Не поддерживается | IddCx и необходимая версия UMDF отсутствуют в Windows 7 |
| AV1 | Не поддерживается | Отключён для Windows 7 profile |
| Virtual gamepad | Опционально | Нужна отдельно установленная версия ViGEmBus, совместимая с Windows 7 |

## Основные замены

| Оригинальная функция или технология Apollo | Замена для Windows 7 | Причина |
| - | - | - |
| Windows Graphics Capture | GDI `BitBlt` полного кадра | WGC отсутствует в Windows 7 |
| DXGI Desktop Duplication | GDI backend физического монитора | Desktop Duplication появился в Windows 8 |
| Современное обнаружение дисплеев | `EnumDisplayDevicesW`, `EnumDisplaySettingsExW`, `CreateDCW` | Используются доступные Win7 Display API |
| `GetDpiForSystem` | `GetProcAddress`, затем `GetDeviceCaps(LOGPIXELSX)` | Прямой импорт отсутствует в Windows 7 |
| `GetHostNameW` | `gethostname` и Unicode-преобразование | `GetHostNameW` отсутствует в WS2_32.dll Windows 7 |
| `SetDefaultDllDirectories` | Динамическая загрузка, затем `SetDllDirectoryW(L"")` | Новая функция может отсутствовать без обновления KB2533623 |
| `WaitOnAddress` и `WakeByAddress*` | Generic Boost wait backend | Эти функции появились после Windows 7 |
| Synthetic Pointer API | Dynamic lookup, Virtual HID adapter или `SendInput` | Synthetic Pointer отсутствует в Windows 7 |
| Современные process attributes | `CreateProcessW`, Job Object и `ResumeThread` | Используется совместимый процессный путь |
| Современный WASAPI loopback | Win7 polling и silent render clock | Event-driven loopback работает иначе на Windows 7 |
| Принудительный формат endpoint 48 kHz | `GetMixFormat()` и внутреннее преобразование в 48 kHz | Сохраняется совместимость со старыми аудиодрайверами |
| SudoVDA/IddCx | Безопасный fallback на физический монитор | Драйверная архитектура отсутствует в Windows 7 |
| HDR negotiation | Принудительный SDR | HDR desktop pipeline отсутствует |
| Необработанное исключение media thread | Запись ошибки и остановка только текущей сессии | Сервер не должен аварийно закрываться вместе со стримом |

Полные отчёты:

- [Таблица заменённых функций](windows7-port/reports/replaced-functions.md)
- [Отключённые функции](windows7-port/reports/disabled-features.md)
- [Отчёт совместимости](windows7-port/reports/compatibility-report.md)
- [Результаты тестов](windows7-port/reports/test-results.md)

## Сборка настоящим компилятором без контейнеров

Сборка выполняется нативным компилятором MinGW-w64 из окружения MSYS2 MINGW64. Нельзя использовать UCRT64, потому что Universal CRT не входит в чистую Windows 7.

Использованный toolchain:

| Инструмент | Версия |
| - | - |
| MSYS2 MINGW64 GCC/G++ | 16.1.0 Rev5 |
| CMake | 4.4.0 |
| Ninja | 1.13.2 |
| Node.js | 22.14.0 |
| npm | 10.9.2 |
| Python | 3.11.2 или новее |
| Boost | 1.89.0 |
| NSIS | 3.08 |

Необходимые компоненты MSYS2 MINGW64:

```text
mingw-w64-x86_64-gcc
mingw-w64-x86_64-cmake
mingw-w64-x86_64-ninja
mingw-w64-x86_64-boost
mingw-w64-x86_64-curl-winssl
mingw-w64-x86_64-MinHook
mingw-w64-x86_64-miniupnpc
mingw-w64-x86_64-onevpl
mingw-w64-x86_64-openssl
mingw-w64-x86_64-opus
mingw-w64-x86_64-pkgconf
mingw-w64-x86_64-winpthreads
mingw-w64-x86_64-nlohmann_json
```

Сначала соберите Web UI из обычного терминала Windows:

```powershell
npm install --ignore-scripts --no-package-lock --no-audit --no-fund
$env:SUNSHINE_SOURCE_ASSETS_DIR="$PWD\src_assets"
$env:SUNSHINE_ASSETS_DIR="$PWD\build-win7"
npm run build
```

Затем откройте `MSYS2 MINGW64` и выполните:

```bash
cmake -S . -B build-win7 -G Ninja \
  -DAPOLLO_WINDOWS7_PORT=ON \
  -DAPOLLO_PREBUILT_WEB_UI=ON \
  -DSUNSHINE_ENABLE_TRAY=ON \
  -DBUILD_TESTS=OFF \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_FLAGS_RELEASE="-O1 -DNDEBUG" \
  -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG"

cmake --build build-win7 --parallel
cmake --install build-win7 --prefix release/windows7-x64
```

Параметры совместимости задаются профилем `APOLLO_WINDOWS7_PORT`:

```text
WINVER=0x0601
_WIN32_WINNT=0x0601
NTDDI_VERSION=0x06010000
```

После сборки обязательно выполните PE-аудит:

```bash
python path/to/pe_audit.py release/windows7-x64
```

Файл `release/windows7-x64/reports/unsupported-imports.txt` должен быть пустым.

## Ограничения

- Поддерживается только физический монитор или отдельно установленный совместимый virtual display для Windows 7.
- SudoVDA не компилируется, не упаковывается и не устанавливается.
- HDR отключён жёстко.
- NVIDIA NVENC и Intel Quick Sync/oneVPL не поддерживаются этой стабильной конфигурацией.
- Основной видеорежим — программное кодирование H.264.
- GDI-захват не равен WGC/DXGI по latency, FPS и нагрузке CPU.
- Для системного звука нужен активный Windows render endpoint.
- Virtual HID touch требует отдельного подписанного драйвера.
- Setup.exe не имеет коммерческой цифровой подписи.

## Свободное программное обеспечение

В проекте используется только бесплатное программное обеспечение с открытым исходным кодом. Закрытые платные компоненты в готовую сборку не включены.

Модификации, документация и этот README подготовлены с помощью OpenAI ChatGPT. OpenAI ChatGPT является инструментом разработки и не заменяет авторов и владельцев лицензий исходного Apollo и сторонних компонентов.

## Лицензия

Оригинальный проект: [ClassicOldSong/Apollo](https://github.com/ClassicOldSong/Apollo).

Порт распространяется на условиях [GPL-3.0](LICENSE). Лицензии сторонних компонентов сохраняются в составе релиза.
