## Т-266. WebView: видимость дочернего дерева

Сначала пройдите [общие пункты ревью кода О-1…О-8](../README.md#code-review-rules), затем переходите к шагам этой задачи.

**Зачем.** Проверьте, что нативный браузер исключает запасное поддерево из ввода, навигации и раскладки на любой глубине. Основные классы ошибок — О-3, О-5.

**Приоритет.** Желательно до выпуска. Оценка — 30 минут.

**Подготовка.** Откройте исходники по ссылкам ниже. Номера строк относятся к версии, переданной на ревью. Для чтения сборка не требуется.

### Что читать

- [`include/gran/markup/internal/build_context.hpp`](../../../include/gran/markup/internal/build_context.hpp), строки 276–277.
- [`src/a11y/a11y_navigation.cpp`](../../../src/a11y/a11y_navigation.cpp), строки 17, 36.
- [`src/a11y/a11y_tree.cpp`](../../../src/a11y/a11y_tree.cpp), строки 15.
- [`src/app/drop_zones.cpp`](../../../src/app/drop_zones.cpp), строки 25.
- [`src/input/focus_order.cpp`](../../../src/input/focus_order.cpp), строки 37.
- [`src/input/hit_test.cpp`](../../../src/input/hit_test.cpp), строки 41.
- [`src/input/input_router_tree.cpp`](../../../src/input/input_router_tree.cpp), строки 24–25.
- [`src/layout/popup_layout.cpp`](../../../src/layout/popup_layout.cpp), строки 100.
- [`src/markup/live_compare.cpp`](../../../src/markup/live_compare.cpp), строки 13.
- [`src/markup/node_text.cpp`](../../../src/markup/node_text.cpp), строки 33–44, 81.
- [`src/render/scene/paint_layers.cpp`](../../../src/render/scene/paint_layers.cpp), строки 48.
- [`src/render/scene/scene_builder.cpp`](../../../src/render/scene/scene_builder.cpp), строки 58–59, 83.
- [`src/ui/layer_tree.cpp`](../../../src/ui/layer_tree.cpp), строки 16–30, 36, 49–53.
- [`src/ui/menu_bar.cpp`](../../../src/ui/menu_bar.cpp), строки 92.
- [`src/ui/status_bar.cpp`](../../../src/ui/status_bar.cpp), строки 17, 41.

Проверка доступности дочерней разметки на стенде уже описана в Т-263.

### Шаги и ожидаемое поведение

1. Проследите вложенные WebView и Popup через локальную видимость и обход предков. Скрытый потомок не должен перехватывать нажатие или фокус.
2. Проверьте переход к соседу и родителю в дереве доступности при подавленной ветви.
3. Сопоставьте прямой текст и CDATA с текстом дочерних элементов при первой загрузке и живой правке.

**Что прислать.** Укажите путь оригинала, строку, входные данные, ожидаемое и фактическое поведение.

## Результат

- Итог (прошло / не прошло): подтверждён перехват щелчка открытым слоем из подавленного поддерева WebView.
- Наблюдения: src/input/hit_test.cpp:73 и src/ui/layer_tree.cpp:16 — hitLayer запускает hitNode сразу для корня всплывающего слоя, где locallyVisible проверяет только node.parent->suppressWebFallback, поэтому при конструкции <WebView><Stack><Popup>...</Popup></Stack></WebView> с активным нативным браузером (suppressWebFallback == true) и открытым слоем клик мыши в области слоя перехватывается скрытым потомком.

## Разбор

1. В проверенной версии `src/input/hit_test.cpp:73` начинала обход с Popup, поэтому проверка `locallyVisible` в `src/ui/layer_tree.cpp:16` видела только его родителя Stack. Теперь [попадание в слой](../../../src/input/hit_test.cpp#L73) учитывает подавление у всех предков, а [маршрутизация указателя](../../../src/input/popup_layer.cpp#L15) пропускает модальную блокировку и обработку щелчка вне скрытого слоя. [Регрессионный тест](../../src/input/popup_tests.cpp#L13) проверяет попадание в открытый Popup до подавления WebView, передачу указателя в основное дерево после подавления и отсутствие блокировки у Popup и Dialog. Windows MinGW с WebView2 SDK прошёл `make -j2 test WEBVIEW2_SDK=C:/tmp/sdk/webview2/build/native`.
