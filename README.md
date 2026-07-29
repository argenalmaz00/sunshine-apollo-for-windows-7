# Apollo for Windows 7 SP1 x64

Неофициальная модификация [Apollo от ClassicOldSong](https://github.com/ClassicOldSong/Apollo) для запуска на чистой Windows 7 SP1 x64. Это не официальный выпуск Apollo и не означает, что разработчик Apollo поддерживает Windows 7.

Основа порта: официальный commit Apollo `adc5c5a0bd80831ce495434bb16aee2cd4175fb8`. Актуальная ветка порта содержит последующие исправления совместимости, захвата, звука, tray и защиты стрим-сессии от аварийного завершения всего сервера.

## Скачать

- [Apollo-Windows7-x64-Setup.exe](release-packages/Apollo-Windows7-x64-Setup.exe) — рекомендуемый установщик x64: файлы, firewall и автоматическая служба `ApolloService`.
- [Portable ZIP](release-packages/Apollo-Windows7-x64-crash-hardened-47d85521.zip) — версия без установки.
- [SHA256SUMS](release-packages/SHA256SUMS) — контрольные суммы опубликованных файлов.

Установщик не подписан коммерческим сертификатом. Перед запуском обязательно проверьте SHA-256. Windows 7 должна иметь SP1 и официальные обновления поддержки SHA-2. Extended Kernel, подмена системных DLL и режим совместимости не требуются.

## Установка

1. Скачайте `Apollo-Windows7-x64-Setup.exe` и запустите от имени администратора.
2. Установщик скопирует Apollo в `C:\Program Files\Apollo for Windows 7`.
3. Будут добавлены TCP/UDP правила firewall только для Apollo.
4. Будет создана и запущена автоматическая служба `ApolloService`.
5. Откройте Apollo из меню «Пуск» или tray и завершите настройку в HTTPS Web UI.

Служба запускает Apollo в активной интерактивной сессии пользователя, чтобы были доступны рабочий стол, захват экрана и tray. Журнал службы: `%WINDIR%\Temp\sunshine.log`. Удаление выполняется через «Программы и компоненты»; служба и firewall-правила удаляются автоматически.

Для ручной portable-установки распакуйте ZIP полностью, не копируйте один `Apollo.exe`, затем запустите `scripts\install-service.bat` от администратора.

## Что работает сейчас

| Подсистема | Состояние | Примечание |
| - | - | - |
| Запуск на Windows 7 SP1 x64 | **Работает** | Нет обязательных импортов новых WinAPI в проверенных PE-файлах |
| HTTPS Web UI и настройки | **Работает** | HTTPS и проверка сертификатов сохранены |
| PIN pairing и список приложений | **Работает** | Подтверждено на реальной Windows 7 |
| Запуск приложений | **Работает** | Использован совместимый Win7 process/job path |
| Клавиатура и мышь | **Работает** | Включая удалённый курсор |
| Touch/pen | **Частично** | Mouse fallback: одно касание; Virtual HID требует отдельного подписанного драйвера |
| Захват физического экрана | **Работает** | Полный кадр GDI BitBlt, обновление Explorer и курсора |
| H.264 software streaming | **Работает** | Стабильность и качество подтверждены пользователем |
| Системный звук на клиенте | **Работает** | WASAPI loopback Win7, native mix format и преобразование в 48 kHz |
| Tray | **Работает** | В активной пользовательской сессии |
| Автоматическая служба | **Реализовано** | Setup создаёт, запускает и удаляет `ApolloService`; новый Setup требует проверки на реальной Win7 |
| Переподключение дисплея | **Частично** | Есть переинициализация; не все topology/lock сценарии проверены |
| Gamepad | **Опционально** | Нужна отдельно установленная совместимая с Win7 версия ViGEmBus |
| Встроенный SudoVDA | **Не работает на Win7** | IddCx/UMDF-архитектуры нет в Windows 7; драйвер не устанавливается |
| HDR и AV1 | **Отключены** | Win7-профиль принудительно использует SDR |

## Главные замены WinAPI и технологий

| Оригинал Apollo | Реализация Windows 7 | Причина и отличие |
| - | - | - |
| Windows Graphics Capture | GDI `BitBlt` полного кадра | WGC отсутствует; больше CPU/latency, нет GPU zero-copy |
| DXGI Desktop Duplication | GDI backend физического монитора | Desktop Duplication появился в Windows 8 |
| DXGI/DisplayConfig discovery | `EnumDisplayDevicesW`, `EnumDisplaySettingsExW`, `CreateDCW` | Сохраняет физические дисплеи без новых режимов конфигурации |
| `GetDpiForSystem` | Dynamic lookup → `GetDeviceCaps(LOGPIXELSX)` | Win7 fallback использует системный DPI |
| `GetHostNameW` | `gethostname` + Unicode-конвертация | Устраняет отсутствующую точку входа WS2_32.dll |
| `SetDefaultDllDirectories` | Dynamic lookup → `SetDllDirectoryW(L"")` | Legacy hardening менее гранулярный, но убирает current directory |
| `WaitOnAddress` через Boost | Generic Boost wait backend | Устраняет Windows 8 import; накладные расходы не измерены |
| Synthetic Pointer API | Dynamic lookup; Virtual HID adapter; `SendInput` mouse fallback | На Win7 mouse mode — одно касание без pressure/tilt |
| Modern process attributes | `CreateProcessW`, suspended start, Job Object, `ResumeThread` | Job назначается после создания процесса |
| Event-driven modern WASAPI loopback | Win7 polling + silent render clock | Системный звук передаётся клиенту без virtual audio driver |
| Принудительный endpoint 48 kHz | `GetMixFormat()` + внутренний resampler 48 kHz | Для нестандартной частоты используется линейное преобразование |
| SudoVDA/IddCx virtual display | Безопасный unavailable fallback | Apollo продолжает работать с физическим монитором |
| Необработанное исключение media thread | Catch, запись причины и остановка только сессии | Сервер остаётся доступным для повторного подключения |
| HDR negotiation | Жёсткий SDR | HDR на Win7 не рекламируется и не включается |

Полная таблица с файлами и состоянием: [replaced-functions.md](windows7-port/reports/replaced-functions.md). Отключённые функции: [disabled-features.md](windows7-port/reports/disabled-features.md). Результаты: [test-results.md](windows7-port/reports/test-results.md).

## Важные ограничения

- Нужен включённый физический монитор или совместимый сторонний Win7 virtual display. Встроенный SudoVDA не портирован и не устанавливается.
- Для звука нужен активный исправный render endpoint Windows. Отдельный виртуальный аудиодрайвер не включён.
- GDI-захват функционален, но не эквивалентен аппаратному WGC/DXGI по latency, FPS и нагрузке CPU.
- HEVC/NVENC/AMF/Intel зависят от конкретного старого драйвера GPU и не получили универсальный статус PASS.
- Последняя защита от crash и новый Setup статически проверены, но финальное подтверждение именно этих двух изменений на чистой Win7 ещё требуется.
- Сборка не получает обновления безопасности автоматически; владелец системы должен контролировать OpenSSL и остальные зависимости.

## Сборка в Docker

```bash
docker build -f docker/windows7/Dockerfile -t apollo-win7-builder .
docker run --rm \
  -v "$PWD:/src" \
  -v "$PWD/release:/release" \
  -e APOLLO_BUILD_JOBS="$(nproc)" \
  apollo-win7-builder
```

Результаты:

- `release/windows7-x64/` — portable directory;
- `release/packages/Apollo-Windows7-x64-Setup.exe` — установщик;
- `release/windows7-x64/reports/unsupported-imports.txt` — должен быть пустым;
- SHA-256 создаются автоматически.

Docker-сборка компилирует Web UI и native часть, упаковывает runtime, проверяет PE imports и только после успешного аудита создаёт Setup.exe.

## Лицензия и происхождение

Исходный проект: [ClassicOldSong/Apollo](https://github.com/ClassicOldSong/Apollo). Этот репозиторий — независимый неофициальный порт. Код распространяется на условиях [GPL-3.0](LICENSE); лицензии сторонних компонентов находятся в документации релиза.
