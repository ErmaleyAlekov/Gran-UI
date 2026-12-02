## Т-265. WebView: доступность среды и срок жизни браузера

Сначала пройдите [общие пункты ревью кода О-1…О-8](../README.md#code-review-rules), затем переходите к шагам этой задачи.

**Зачем.** Пройдите путь от проверки наличия среды до первого кадра окна. Ошибка в этом порядке оставляет пустое место вместо дочерней разметки. Основные классы ошибок — О-3, О-5, О-7.

**Приоритет.** Желательно до выпуска. Оценка — 30 минут.

**Подготовка.** Откройте исходники по ссылкам ниже. Номера строк относятся к версии, переданной на ревью. Для чтения сборка не требуется.

### Что читать

- [`include/gran/app/application.hpp`](../../../include/gran/app/application.hpp), строки 568–569.
- [`include/gran/app/internal/web_slots.hpp`](../../../include/gran/app/internal/web_slots.hpp), строки 78.
- [`include/gran/data/variable.hpp`](../../../include/gran/data/variable.hpp), строки 8–9.
- [`include/gran/platform/web_view.hpp`](../../../include/gran/platform/web_view.hpp), строки 81–83.
- [`include/gran/platform/webview2/internal/webview2_host.hpp`](../../../include/gran/platform/webview2/internal/webview2_host.hpp), строки 142.
- [`src/app/application.cpp`](../../../src/app/application.cpp), строки 16–17.
- [`src/app/application_data.cpp`](../../../src/app/application_data.cpp), строки 19.
- [`src/app/application_frame.cpp`](../../../src/app/application_frame.cpp), строки 126.
- [`src/app/command_binding.cpp`](../../../src/app/command_binding.cpp), строки 24–28.
- [`src/app/web_content.cpp`](../../../src/app/web_content.cpp), строки 16–20.
- [`src/app/web_slot.cpp`](../../../src/app/web_slot.cpp), строки 50.
- [`src/app/web_sync.cpp`](../../../src/app/web_sync.cpp), строки 25, 36–51.
- [`src/platform/web_view_fallback.cpp`](../../../src/platform/web_view_fallback.cpp), строки 7–11.
- [`src/platform/webview2/webview2_host_layout.cpp`](../../../src/platform/webview2/webview2_host_layout.cpp), строки 7–11.
- [`src/platform/webview2/webview2_loader.cpp`](../../../src/platform/webview2/webview2_loader.cpp), строки 50, 52, 55, 62–63, 70–82.

Поведение среды и отказа отдельного слота зафиксировано в tests/src/app/web_view_tests.cpp и samples/web_view.xml.

### Шаги и ожидаемое поведение

1. Проследите установку $webViewAvailable до вычисления привязок первого окна.
2. Сопоставьте успешное и неудачное асинхронное создание контроллера с флагами слота. Дети должны снова участвовать в компоновке после отказа.
3. Проверьте освобождение интерфейсов COM и библиотеки загрузчика на каждой ветви. Проверьте, кто владеет слотом между обратным вызовом и следующим кадром.

**Что прислать.** Укажите путь оригинала, строку, входные данные, ожидаемое и фактическое поведение.

## Результат

- Итог (прошло / не прошло): подтверждена проблема с согласованностью состояния при отказе COM.
- Наблюдения: src/platform/webview2/webview2_loader.cpp:70-82 runtimeInstalled() проверяет наличие WebView2Loader.dll и версию рантайма без входа в STA (enterApartment()), поэтому на Windows с установленным WebView2, но предварительно инициализированным MTA в потоке UI (CoInitializeEx(nullptr, COINIT_MULTITHREADED)), webViewAvailable() возвращает true, bindTree (src/app/command_binding.cpp:26-27) скрывает дочернюю разметку через suppressWebFallback = true, а первый кадр рисуется пустым до следующего прохода applyWebFailures после отказа environmentFactory() в src/platform/webview2/webview2_loader.cpp:62-63.

## Разбор

1. В проверенной версии `src/platform/webview2/webview2_loader.cpp:70-82` проверяла загрузчик и установленную среду, а создание браузера дополнительно требовало STA. Теперь [проверка доступности](../../../src/platform/webview2/webview2_loader.cpp#L70) использует ту же `environmentFactory`, что и создание браузера. В MTA отказ при входе в STA даёт `false` до привязки дерева, поэтому дочерняя разметка участвует уже в первой компоновке. [Регрессионный тест](../../src/app/web_view_tests.cpp#L179) успешно инициализирует COM в MTA в отдельном потоке и проверяет, что WebView2 недоступен. Тест и набор MinGW прошли командой `make -j2 test WEBVIEW2_SDK=C:/tmp/sdk/webview2/build/native`. Порядок первого кадра проверен чтением `bindTree` и `renderFrame`.
