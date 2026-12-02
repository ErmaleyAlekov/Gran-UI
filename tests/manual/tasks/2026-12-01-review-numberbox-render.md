## Т-270. NumberBox: компоновка, отрисовка и доступность

Сначала пройдите [общие пункты ревью кода О-1…О-8](../README.md#code-review-rules), затем переходите к шагам этой задачи.

**Зачем.** Проследите соответствие геометрии поля его доступной роли и публикуемому значению. Основные классы ошибок — О-1, О-2, О-6.

**Приоритет.** Желательно до выпуска. Оценка — 30 минут.

**Подготовка.** Откройте исходники по ссылкам ниже. Номера строк относятся к версии, переданной на ревью. Для чтения сборка не требуется.

### Что читать

- [`include/gran/a11y/access_tree.hpp`](../../../include/gran/a11y/access_tree.hpp), строки 29.
- [`include/gran/render/internal/scene_internal.hpp`](../../../include/gran/render/internal/scene_internal.hpp), строки 123.
- [`src/a11y/a11y_describe.cpp`](../../../src/a11y/a11y_describe.cpp), строки 54, 128–136.
- [`src/a11y/a11y_name.cpp`](../../../src/a11y/a11y_name.cpp), строки 42.
- [`src/a11y/a11y_patterns.cpp`](../../../src/a11y/a11y_patterns.cpp), строки 28, 41, 59.
- [`src/layout/leaf_layout.cpp`](../../../src/layout/leaf_layout.cpp), строки 89.
- [`src/platform/win32/uia_properties.cpp`](../../../src/platform/win32/uia_properties.cpp), строки 17.
- [`src/render/scene/instance_place.cpp`](../../../src/render/scene/instance_place.cpp), строки 87–90.
- [`src/render/scene/paint_number_box.cpp`](../../../src/render/scene/paint_number_box.cpp), строки 1–23.
- [`src/render/scene/text_place.cpp`](../../../src/render/scene/text_place.cpp), строки 46, 52.
- [`src/render/text_style.cpp`](../../../src/render/text_style.cpp), строки 51.

Сравните контракт роли и подписи с Т-264. Программные сценарии приведены в tests/src/app/number_box_tests.cpp.

### Шаги и ожидаемое поведение

1. Сравните измерение строки и размещение текста, каретки и стрелок при узкой ширине поля.
2. Сопоставьте попадание в область стрелок с её фактической отрисовкой и отсечением.
3. Проследите роль, подпись, диапазон и значения через UI Automation. Для WebView на тех же путях проверьте, попадают ли подавленные дочерние элементы в сцену или доступное дерево.

**Что прислать.** Укажите путь оригинала, строку, входные данные, ожидаемое и фактическое поведение.

## Результат

- Итог (прошло / не прошло): подтверждены запись RangeValue в NumberBox только для чтения и лишняя отрисовка текста при пустой области.
- Наблюдения: src/a11y/a11y_patterns.cpp:58 не проверяет флаг node.content.readOnly для Role::SPINNER (проверяется только Role::EDIT), поэтому NUMBER_BOX с атрибутом readOnly = true отдаёт в UI Automation IsReadOnly = false и разрешает изменение значения пользователю.
- Наблюдения: src/render/scene/paint_number_box.cpp:13 вызывает paintText до проверки if (size <= 0.0f) return, поэтому при узком NUMBER_BOX, когда contentRect в src/render/scene/instance_place.cpp:89 обрезает ширину текстовой области до 0.0f, движок всё равно строит раскладку текста.

## Разбор

1. В проверенной версии `src/a11y/a11y_patterns.cpp:58` учитывала запрет записи у текстового поля. Теперь [свойство доступности](../../../src/a11y/a11y_patterns.cpp#L53) учитывает его и у NumberBox, а [доставка отложенного запроса](../../../src/input/access_actions.cpp#L63) проверяет флаг снова. [Тест](../../src/app/number_box_tests.cpp#L201) ставит запрос `SET_VALUE` полю только для чтения и проверяет сохранение числа, текста и числа вызовов `onChange`.
2. В проверенной версии `src/render/scene/paint_number_box.cpp:13` добавляла отсечение и запускала отрисовку текста даже при нулевой ширине. Теперь [отрисовка NumberBox](../../../src/render/scene/paint_number_box.cpp#L9) пропускает текст при пустом прямоугольнике. [Тест сцены](../../src/render/atlas_upload_tests.cpp#L137) проверяет, что у поля шириной 12 нет отсечения текста и отрисованы обе стрелки.

Обе регрессии и набор Windows MinGW прошли командой `make -j2 test WEBVIEW2_SDK=C:/tmp/sdk/webview2/build/native`.
