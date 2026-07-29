# Готовые выпуски Apollo для Windows 7 SP1 x64

- `Apollo-Windows7-x64-Setup.exe` — рекомендуемый установщик. Копирует полный релиз, добавляет firewall-правила, устанавливает и запускает автоматическую службу `ApolloService`.
- `Apollo-Windows7-x64-crash-hardened-47d85521.zip` — portable-вариант без автоматической установки.

Setup и portable собраны из одного PE-проверенного релиза. В них нет SudoVDA, virtual audio driver и несовместимого ViGEmBus 1.21. Для gamepad можно отдельно установить подтверждённую Win7-совместимую версию ViGEmBus.

Setup не имеет коммерческой цифровой подписи. Сначала сравните SHA-256 с `SHA256SUMS`. Установщик собран NSIS 3.08 и проверен автоматическим PE-аудитором: обязательных импортов Windows 8/10/11 не найдено. Реальный install/uninstall нового Setup на чистой Windows 7 ещё необходимо подтвердить.

Журнал службы после установки: `%WINDIR%\Temp\sunshine.log`. Ручные service-скрипты находятся в `scripts` внутри portable-релиза.
