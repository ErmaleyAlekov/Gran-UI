# Грань UI — руководство

**Русский** · [English](guide.en.md)

← [К описанию](../README.md)

## Содержание

1. [Быстрый старт](#быстрый-старт)
2. [Окно и ресурсы](#окно-и-ресурсы)
3. [Элементы](#элементы)
4. [Компоновка](#компоновка)
5. [Значения стилей](#значения-стилей)
6. [Стили, тема и состояния](#стили-тема-и-состояния)
7. [Анимации и таймеры](#анимации-и-таймеры)
8. [Текст и шрифты](#текст-и-шрифты)
9. [Действия и программный интерфейс](#действия-и-программный-интерфейс)
10. [События](#события)
11. [Команды и горячие клавиши](#команды-и-горячие-клавиши)
12. [Отмена и повтор](#отмена-и-повтор)
13. [Списки из данных](#списки-из-данных)
14. [Модели: таблицы, деревья, сортировка, выделение](#модели-таблицы-деревья-сортировка-выделение)
15. [Таблица DataGrid](#таблица-datagrid)
16. [Выражения привязки](#выражения-привязки)
17. [Компоненты](#компоненты)
18. [Вкладки, радиокнопки, переключатели](#вкладки-радиокнопки-переключатели)
19. [Всплывающие слои](#всплывающие-слои)
20. [Каркас окна: меню, панели, строка состояния](#каркас-окна-меню-панели-строка-состояния)
21. [Встроенный браузер: WebView](#встроенный-браузер-webview)
22. [Доступность](#доступность)
23. [Платформа: окна, файлы, иконки](#платформа-окна-файлы-иконки)
24. [Окна и программа](#окна-и-программа)
25. [Ошибки и язык сообщений](#ошибки-и-язык-сообщений)
26. [Свой заголовок окна](#свой-заголовок-окна)

## Быстрый старт

`hello.xml`:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<Window title="Привет" width="420" height="220" background="#0f1117" color="#e6e8ee" fontSize="14">
  <Stack padding="24" spacing="12">
    <Text fontSize="20" fontWeight="600">Привет, Грань UI</Text>
    <Input id="name" placeholder="Как вас зовут?"/>
    <Stack orientation="horizontal" spacing="12" align="center">
      <Button text="Поздороваться" onClick="greet"/>
      <Text id="answer" color="#8b93a7"/>
    </Stack>
  </Stack>
</Window>
```

`main.cpp`:

```cpp
#include "gran/app/application.hpp"
#include <iostream>

// Действие кнопки: прочитать поле и показать ответ
struct GreetAction
{
    gran::Application* app;

    void operator()(gran::ui::Node& button) const
    {
        gran::ui::Node* name = app->find("name");
        gran::ui::Node* answer = app->find("answer");
        (void)button;
        if (name == nullptr || answer == nullptr)
            return;
        answer->content.text = "Привет, " + name->content.text + "!";
        gran::ui::markDirty(*answer, gran::ui::DIRTY_LAYOUT | gran::ui::DIRTY_PAINT);
    }
};

int main()
{
    try
    {
        gran::Application app;
        app.loadFile("hello.xml");
        app.onAction("greet", GreetAction{&app});
        return app.run();
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
```

Как собрать — в [docs/building.md](building.md#подключение-к-своей-программе). Готовые разметки для опытов —
в `samples/`, их открывает `bin/gran_gallery <файл.xml>`.

## Свой заголовок окна

Обычное окно ОС остаётся значением по умолчанию: `titleBar="system"`. Для собственного заголовка
задайте `titleBar="custom"` у `<Window>` и нарисуйте заголовок и кнопки обычными элементами:

```xml
<Window title="Пример" titleBar="custom" width="800" height="500" minWidth="400" minHeight="240">
  <Stack>
    <Stack orientation="horizontal" windowRole="drag" height="40" align="center">
      <Text>Моя программа</Text>
      <Box grow="1"/>
      <Button windowRole="minimize" text="−"/>
      <Button windowRole="maximize" text="□"/>
      <Button windowRole="close" text="×"/>
    </Stack>
    <Text>Содержимое окна</Text>
  </Stack>
</Window>
```

`drag` использует системное перемещение, двойной щелчок, Aero Snap и контекстное меню заголовка;
Alt+Space открывает системное меню. Поля ввода, кнопки, WebView и элементы с `onClick` внутри `drag`
остаются интерактивными. Края и углы изменяют размер с учётом DPI, в развёрнутом режиме содержимое
остаётся в рабочей области монитора. `resizable="false"` выключает изменение размера и разворачивание.
На Windows 11 наведение на `windowRole="maximize"` показывает Snap Layouts, если это включено в ОС.
Тень и скругление предоставляет DWM; Windows 10 может оставить прямые углы. `windowRole="resize"` — ручка
изменения размера: элемент тянет правый нижний угол окна (работает и в окне с системной рамкой; так устроена
ручка `sizeGrip` строки состояния).

Команды ролей работают без `onClick` и доступны с клавиатуры и дикторам; явное `accessibleName`
переопределяет локализованное имя команды. При разворачивании `maximize` меняется на восстановление.
Для смены значка задайте дочерним элементам `<Maximized opacity="…"/>` после остальных состояний.
Пример с двумя значками и полем ввода: `bin/gran_gallery samples/custom_window.xml --d3d11 --debug`.

## Окно и ресурсы

Корень документа — `<Window>`: `title`, `width`, `height` (по умолчанию 800 × 600), `minWidth`, `minHeight`, `onClose`,
`kind`, `position` и `layout` (раздел «Окна и программа»), а также любые атрибуты оформления, которые наследуют дети
(`background`, `color`, `fontSize`, `fontFamily`).
Внутри — необязательный `<Resources>` и ровно один корневой элемент интерфейса.

```xml
<Window title="Окно" width="960" height="620">
  <Resources>
    <Theme>
      <Token name="accent" value="#6d5dfc"/>
      <Token name="radius" value="16"/>
    </Theme>
    <Font family="Inter" source="fonts/Inter-Regular.ttf" weight="400"/>
    <Style name="card" background="#171a23" borderRadius="$radius" padding="20"/>
  </Resources>
  <Stack style="card">…</Stack>
</Window>
```

Разметка проверяется встроенной схемой XSD 1.1 (`schemas/gran-ui.xsd`) прямо во время разбора. Неизвестный
атрибут, неверный цвет, ссылка на необъявленный стиль, повторный `id`, `minWidth` больше `maxWidth` или номер
строки `Grid` за пределами дорожек — ошибка с номером строки и путём ещё до создания окна.

## Элементы

| Элемент | Назначение | Свои атрибуты |
|---|---|---|
| `Stack` | Ряд или столбец детей (подмножество flexbox) | `orientation`, `spacing`, `justify`, `align`, `wrap` |
| `Grid` | Сетка строк и столбцов | `rows`, `columns`, `rowSpacing`, `columnSpacing` |
| `Canvas` | Абсолютное размещение детей | у детей `left`, `top`, `right`, `bottom` |
| `Box` | Пустой прямоугольник (фон, рамка, тень) | — |
| `Scroll` | Прокрутка ровно одного ребёнка | `direction="vertical\|horizontal\|both"` |
| `Text` | Текст, может содержать участки `Span` | `textWrap`, `textOverflow`, `maxLines`, `textAlign` |
| `Span` | Участок оформленного текста внутри `Text` | шрифт, `color`, `background`, `textDecoration`, `onClick` (ссылка) |
| `Icon` | Векторная иконка: путь SVG или файл `.svg`, цвет — `color` | `data`, `viewBox`, `fillRule`, `source` |
| `Image` | Картинка PNG или JPEG | `source`, `fit="fill\|contain\|cover\|none"` |
| `Button` | Кнопка с текстом или содержимым | `text`, `onClick`, `popup` (id своего меню или диалога) |
| `Input` | Однострочное поле | `value`, `placeholder`, `maxLength`, `password`, `readOnly`, `onChange`, `onSubmit` |
| `TextArea` | Многострочное поле с переносом и прокруткой | `rows`, `submitKey="ctrlEnter\|enter"`, `maxHeight`, `onSubmit` |
| `CheckBox` | Флажок | `text`, `checked`, `onChange` |
| `NumberBox` | Числовое поле со стрелками | `min`, `max`, `value`, `step`, `onChange` |
| `Slider` | Ползунок | `min`, `max`, `value`, `step`, `onChange` |
| `RadioButton` | Радиокнопка: из группы отмечена одна | `text`, `value`, `checked`, `group`, `onChange` |
| `Switch` | Переключатель (флажок другого вида) | `text`, `checked`, `onChange` |
| `ProgressBar` | Полоса прогресса | `min`, `max`, `value` |
| `Tabs` | Вкладки: полоса заголовков и выбранная страница | `value`, `onChange`, страницы `Tab` (`text`, `value`) |
| `Popup` | Всплывающий слой (скрыт, пока его не покажут) | — |
| `MenuItem` | Пункт меню в `Popup` или `MenuBar`; вложенный `Popup` — подменю | `text` (`_` перед буквой — буква доступа), `onClick`, `command`, `value` (для `ComboBox`) |
| `MenuBar` | Строка меню окна: пункты `MenuItem` с подменю | Alt, F10, Alt+буква — [каркас окна](#каркас-окна-меню-панели-строка-состояния) |
| `ToolBar`, `ToolGroup` | Панель инструментов и группа в ней; хвост уходит в меню «ещё» | `overflowMode` у детей |
| `Separator` | Разделитель в панели (вертикальный) и в меню (горизонтальный) | — |
| `StatusBar`, `StatusSection` | Строка состояния и её секции; смена текста объявляется дикторам | `sizeGrip` |
| `Splitter` | Две панели и перетаскиваемая ручка между ними | `position`, `minFirst`, `minSecond`, `collapse`, `fixed`, `collapsed`, `onChange` |
| `Tabs` (документы) | Закрываемые, переставляемые вкладки, меню вкладок, вкладки из модели | `closable`, `reorderable`, `overflowMenu`, `onClose`, `onReorder`, `items` |
| `DockHost`, `DockPanel` | Закрепляемые панели по краям вокруг центра | `title`, `dock`, `size`, `active`, `hidden`, `onChange` |
| `Dialog` | Модальный диалог по центру окна | `closable` |
| `ComboBox` | Выпадающий список с выбранным значением | `value`, `placeholder`, `onChange`, пункты `MenuItem` или `items` |
| `WebView` | Страница системного браузера (по желанию, см. [ниже](#встроенный-браузер-webview)) | `source` или HTML в теге, `onMessage` |
| `ItemTemplate` | Вид одной записи списка внутри контейнера с `items` | ровно один элемент |

В `NumberBox` введите число с десятичной точкой и нажмите Enter или переведите фокус. Поле принимает число в пределах `min` и `max`. При ошибке оно восстанавливает последнее принятое значение. Клавиши ↑/↓ и кнопки справа меняют число на `step` и останавливаются на границах. По умолчанию диапазон равен 0–100, шаг равен 1. Двусторонняя привязка `value` и действие `onChange` получают подтверждённое изменение.

Контейнеры (`Stack`, `Box`, `Grid`, `Canvas`, `Button`, `Popup`, `Dialog`) и `ComboBox` принимают `items="модель"`
вместе с `<ItemTemplate>` — см. [Списки из данных](#списки-из-данных).

Общие атрибуты всех элементов: `id`, `style`, `visible`, `enabled`, `tooltip`, `accessibleName`, `labeledBy`
(см. [Доступность](#доступность)), атрибуты размеров, отступов и оформления. Имена атрибутов — camelCase и одинаковые у всех элементов.

### Поля и формы

В `ComboBox editable="true"` набор с конца строки дополняет первый подходящий пункт и выделяет суффикс. Следующий символ заменяет выделение. При полном совпадении подписи в `value` попадает значение пункта, при свободном вводе — текст. Стрелка вниз открывает список. У `SearchBox` клавиша Esc очищает запрос, у `PasswordBox` ввод скрыт. В маске `Input mask="###-??"` знак `#` принимает цифру 0–9, `?` — один символ Unicode, обратная косая экранирует следующий знак. Разделители вводятся как часть значения.

`DatePicker` открывает календарь, `Calendar` показывает месяц прямо в разметке. Кнопки ‹ и › меняют месяц, выбор дня возвращает дату ГГГГ-ММ-ДД. В `TimePicker` выберите час, затем минуту. В `ColorPicker` выберите образец или введите цвет в виде `#rrggbb`. У `RangeSlider` нижняя граница хранится в `value`, верхняя — в `upper`. Мышь захватывает ближайший бегунок. Стрелки меняют нижнюю границу, Shift со стрелкой — верхнюю. В `TagBox` клавиша Enter добавляет метку, кнопка с крестиком удаляет её. Свойство `option` содержит метки через запятую.

`Form` загружает документ и его XSD по путям относительно файла разметки. Атрибут `path` элемента `Field` выбирает один лист XML или один существующий атрибут, например `/profile/name` или `/profile/@age`. Документ при загрузке должен соответствовать схеме. Каждое изменение проверяется по XSD, включая фасеты и утверждения. Ошибка отображается у поля, черновик остаётся доступен для исправления. `required`, `readonly` и `relevant` принимают логические значения и выражения привязки. Приложение читает принятый XML через строковое свойство формы `document` и само управляет сохранением. [Пример формы и элементов ввода](../samples/forms.xml).

## Компоновка

Модель блока: `margin` (без схлопывания) → `borderWidth` → `padding` → содержимое. `width` и `height` — `auto`,
пиксели или проценты; `minWidth`, `maxWidth`, `minHeight`, `maxHeight` соблюдаются всегда. Отступы пишутся как в
CSS: `padding="8"`, `"8 16"`, `"4 8 12 16"`.

**Stack.** `orientation="vertical|horizontal"`, `spacing` — зазор между детьми. `justify` распределяет детей
по главной оси (`start`, `center`, `end`, `space-between`, `space-around`, `space-evenly`), `align` — по
поперечной (`start`, `center`, `end`, `stretch`). У детей: `grow`, `shrink`, `alignSelf`. `wrap="true"` переносит
детей на новую строку. Сжимаясь по вертикали, ребёнок не становится ниже своего содержимого (как `min-height: auto`
в CSS): место отдают прокрутки — `Scroll`, `DataGrid` и блоки с `overflow="hidden"` (так же отказываются от минимума).
По горизонтали ребёнок сжимается до нуля — текст переносится или обрезается многоточием.

**Grid.** Дорожки перечисляются через запятую: число (пиксели), `auto`, `1fr`, `minmax(100, 1fr)`.

```xml
<Grid rows="auto, 1fr" columns="1fr, 1fr, 1fr" rowSpacing="20" columnSpacing="20">
  <Text gridColumnSpan="3">Заголовок во всю ширину</Text>
  <Box gridRow="1" gridColumn="0"/>
  <Box gridRow="1" gridColumn="1" gridColumnSpan="2"/>
</Grid>
```

Номера строк и столбцов — с нуля.

**Canvas.** Дети ставятся по `left`/`top`/`right`/`bottom`; `zIndex` меняет порядок наложения.

**Scroll.** Ребёнок больше `Scroll` — появляется полоса прокрутки, работают колесо и перетаскивание ползунка.

## Значения стилей

| Что | Примеры |
|---|---|
| Цвет | `#rgb`, `#rrggbb`, `#rrggbbaa`, `rgb(…)`, `rgba(…)`, `hsl(…)`, `transparent`, имена CSS, `$токен` |
| Заливка (`background`) | цвет; `linear-gradient(135deg, #6d5dfc, #b05cff)`; `radial-gradient(…)`; `conic-gradient(…)` |
| Скругление | `borderRadius="12"` или по углам `"12 12 0 0"` |
| Тень | `boxShadow="0 10 30 rgba(0, 0, 0, 0.45)"`, несколько через запятую, `inset` — внутренняя |
| Преобразование | `transform="rotate(12deg) scale(1.05) translate(4, 0)"`, `transformOrigin` |
| Прозрачность и стекло | `opacity="0.8"`, `backdropBlur="24"` — размытие того, что под элементом |
| Переход | `transition="background 0.15s ease, transform 0.1s cubic-bezier(0.2, 0, 0, 1)"` |
| Анимация | `animation="pulse 0.8s ease-in-out infinite alternate"` — по ключевым кадрам `<Keyframes>` |
| Курсор | `cursor="pointer\|text\|default"` |

Длины — в логических пикселях: на экране с масштабом 150 % движок сам умножает их на 1,5.
Цвета и смешивание — в sRGB с предумноженной альфой, как в браузерах.

## Стили, тема и состояния

Каскад, от слабого к сильному: умолчания движка ← встроенная тема (`schemas/default_theme.xml`) ← стиль
`style="имя"` ← атрибуты элемента ← активные состояния.

```xml
<Style name="primary" background="linear-gradient(135deg, #6d5dfc, #b05cff)" color="#ffffff">
  <Hover boxShadow="0 6 18 rgba(109, 93, 252, 0.45)"/>
  <Pressed transform="scale(0.98)"/>
  <Disabled opacity="0.5"/>
</Style>
<Style name="ghost" basedOn="primary" background="transparent" borderWidth="1"/>
```

- Состояния: `Hover`, `Pressed`, `Focused`, `Checked`, `Disabled`, `DropTarget` (над зоной `onDrop` несут файлы), `Open` (у пункта меню и `ComboBox` открыт их слой), `Selected` (запись отмечена моделью выделения), `Current` (текущая ячейка `DataGrid`). Смена состояния плавная, если у свойства
  есть `transition`; состояние может и запустить анимацию: `<Hover animation="wiggle 0.4s"/>`.
- `basedOn` наследует другой стиль. Тема по умолчанию задаёт стили с именами элементов (`Button`, `Input`,
  `TextArea`, `CheckBox`, `NumberBox`, `Slider`, `RadioButton`, `Switch`, `ProgressBar`, `Tabs`, `TabBar`, `TabHeader`, `Tab`,
  `Scroll`, `Popup`, `MenuItem`, `Dialog`, `ComboBox`, `Tooltip`, `DataGrid`, `GridHeader`, `GridHeaderCell`, `GridRow`,
  `GridCell`) — свой `Style`
  с таким именем их заменяет.
- Токены темы (`<Token name="accent" value="#6d5dfc"/>`) подставляются в любое значение как `$accent`.
- `color`, `accentColor`, шрифт и кегль наследуются детьми, как в CSS.

## Анимации и таймеры

**Переходы** (`transition`) плавно ведут свойство от старого значения к новому, когда меняется состояние
или стиль. **Анимации по ключевым кадрам** играют сами — при загрузке, при появлении состояния, бесконечно, —
как `@keyframes` в CSS.

```xml
<Resources>
  <Keyframes name="pulse">
    <Frame at="0%" opacity="1" transform="scale(1)"/>
    <Frame at="100%" opacity="0.35" transform="scale(0.8)"/>
  </Keyframes>
  <Keyframes name="appear">
    <Frame at="0%" opacity="0" transform="translate(0, 16)"/>
  </Keyframes>
  <Style name="card" background="#ffffff" padding="16" animation="appear 0.6s ease-out"/>
</Resources>
…
<Box width="28" height="28" borderRadius="14" background="#e11d48"
     animation="pulse 0.8s ease-in-out infinite alternate"/>
```

- `<Keyframes name>` объявляются в `<Resources>` до стилей. В кадре `<Frame at="0%…100%">` — только анимируемые
  свойства: `background` (цвет), `borderColor`, `color`, `accentColor`, `opacity`, `transform`, `boxShadow`,
  `borderRadius`. Свойство, которого нет в кадре 0 % или 100 %, берёт там своё обычное значение (так `appear`
  выше задаёт только начало). `easing` у кадра — кривая участка до следующего кадра.
- `animation="имя длительность [кривая] [задержка] [повторы|infinite] [направление] [заполнение]"`, несколько —
  через запятую, `none` — без анимации. Направление: `normal`, `reverse`, `alternate`, `alternate-reverse`;
  заполнение: `none`, `forwards` (держать последний кадр), `backwards` (первый кадр во время задержки), `both`.
  В отличие от CSS имя всегда стоит первым.
- Анимация запускается, когда имя появляется в стиле узла (загрузка, `setStyle`, состояние вроде `Hover`),
  и снимается, когда исчезает. Закончившаяся не повторяется, пока имя остаётся в стиле; чтобы проиграть её
  снова, смените стиль узла на стиль без неё, а в следующем кадре — обратно.
- Свойства, которые ведёт анимация, переходами не анимируются. Анимации скрытых узлов (`visible="false"` у узла
  или предка: закрытый слой, другая вкладка) не будят перерисовку и при показе сразу оказываются на своём месте.
- Необъявленное имя в `animation` — ошибка загрузки с номером строки. Градиенты и преобразования разной формы
  (`rotate` → `scale`) не смешиваются: значение меняется скачком.

**Таймеры** — функции, которые цикл событий вызывает в потоке интерфейса:

```cpp
gran::TimerId tick = app.setInterval(0.05, ProgressTick{&app});   // каждые 50 мс
app.setTimeout(2.0, ShowHint{&app});                              // один раз через 2 секунды
app.clearTimer(tick);
```

- После срабатывания кадр перерисовывается; в простое поток спит до срока ближайшего таймера. Точность — кадр
  (около 16 мс при vsync) или пробуждение цикла; период не меньше 1 мс.
- Периодический таймер вызывает один и тот же объект-функцию: его поля (например, счётчик) сохраняются между
  срабатываниями. Пропущенные срабатывания (поток был занят) не догоняются пачкой.
- Таймер можно снять из его же обработчика; таймер, поставленный обработчиком, сработает не раньше следующего
  прохода цикла. Ставить и снимать таймеры можно только в потоке интерфейса — фоновый поток делает это через `post`.

Образец — `samples/animations.xml` (`gran_gallery samples/animations.xml`): вращение, пульс, смена цвета,
неопределённый прогресс, появление карточек, анимация при наведении; полоса и счётчик секунд — таймерами галереи.

## Текст и шрифты

- Шрифт: `fontFamily`, `fontSize`, `fontWeight` (100–900), `fontStyle="italic"`, `letterSpacing`, `lineHeight`.
  Системные шрифты Windows находятся по имени семейства; свой файл подключается в ресурсах
  `<Font family="…" source="путь.ttf" weight="…" italic="…"/>`. Глифов нет в шрифте (китайский, японский) —
  движок сам берёт запасной системный шрифт.
- `textWrap="wrap|nowrap"`, `textAlign="start|center|end|justify"`, `textOverflow="ellipsis"`, `maxLines`.
- Оформленный текст — участки `Span` внутри `Text`; пробелы схлопываются через границы участков, перенос идёт
  сквозь них:

```xml
<Text lineHeight="1.6">Обычный, <Span fontWeight="700">жирный</Span>,
  <Span fontStyle="italic">курсив</Span> и <Span style="link" onClick="open">ссылка</Span>.</Text>
```

- Текст `Text` и полей выделяется мышью (двойной щелчок — слово) и клавиатурой (Shift+стрелки, Ctrl+A),
  копируется Ctrl+C и через контекстное меню по правому щелчку. Поле `password="true"` показывает точки и не даёт
  копировать.

## Действия и программный интерфейс

Атрибуты `onClick`, `onChange`, `onSubmit` содержат имя действия. Приложение связывает имя с функцией:

```cpp
app.onAction("save", SaveAction{&app});   // функция получает узел, вызвавший действие
```

`onClick` — щелчок или Enter/Пробел на кнопке, пункте меню, ссылке. `onChange` — изменение поля, флажка,
переключателя, ползунка, выбор радиокнопки (действие у отмеченной) или вкладки (действие у `Tabs`). `onSubmit` — Enter в `Input`, клавиша `submitKey` в `TextArea`.

Класс `gran::Application` (`gran/app/application.hpp`):

| Метод | Что делает |
|---|---|
| `Application(AppOptions)` | `debugLayer` — отладочный слой D3D12, `vsync`, `exitAfter` — выход через N секунд |
| `loadFile(путь)` / `loadString(разметка)` | Загрузить и проверить разметку, построить окно |
| `onAction(имя, функция)` | Связать имя действия из разметки с функцией C++ |
| `onEvent(имя, функция)` | Обработчик событий разметки (`onPointerDown="имя"`…), функция получает узел и `UiEvent` |
| `addEventListener(узел, вид, функция, захват)` / `removeEventListener` | Слушатель события у узла из кода |
| `dispatchEvent(узел, вид, строка)` | Своё событие: захват → цель → всплытие; `false` — отменено |
| `capturePointer(узел)` / `releasePointer(узел)` | Захват указателя до отпускания кнопки |
| `find(id)` | Найти узел по `id` (или `nullptr`) |
| `setStyle(узел, имя)` | Сменить именованный стиль узла |
| `append(родитель, узел)` / `remove(узел)` | Вставить узел (например, копию шаблона `ui::cloneTree`) / удалить |
| `appendMarkup(родитель, "<Stack>…</Stack>")` | Вставить фрагмент разметки (та же схема, стили и тема документа) |
| `markupAttribute(узел, имя)` / `setMarkupAttribute(узел, имя, значение)` / `removeMarkupAttribute` | Атрибут узла в живой разметке: прочитать / записать с проверкой схемой и перестройкой узла / удалить |
| `saveMarkup()` / `saveMarkupFile(путь)` | Живая разметка окна как XML (с правками, вставками и удалениями) |
| `model(имя)` / `itemOf(узел)` | Модель списка `items="имя"` / запись, к которой относится узел |
| `onWebMessage`, `postWebMessage`, `navigate`, `loadHtml` | Встроенный браузер `<WebView>` |
| `focus(узел)` | Передать фокус клавиатуры |
| `showPopup(слой, якорь)` / `showPopupAt(слой, точка)` / `hidePopup(слой)` | Всплывающие слои |
| `showToast(узел, сообщение, миллисекунды = 4000)` | Пассивное уведомление в окне узла. Новое сообщение заменяет предыдущее. В XML — `onClick="gran:showToast:id:Сообщение"`. |
| `showDialog(диалог)` / `hideDialog(диалог)` | Модальный диалог |
| `selectOption(список, значение)` | Выбрать пункт `ComboBox` из кода (без `onChange`) |
| `selectTab(вкладки, значение)` | Выбрать страницу `Tabs` из кода (без `onChange`) |
| `setValue(узел, число)` / `setChecked(узел, да/нет)` | Число `ProgressBar`/`Slider`/`NumberBox`, отметка `CheckBox`/`Switch`/`RadioButton` (без `onChange`) |
| `post(задача)` | Выполнить функцию в потоке интерфейса (безопасно из любого потока) |
| `runTask(работа, итог, прогресс)` / `cancelTask(номер)` | Фоновая задача в пуле потоков, итог и прогресс — в потоке интерфейса |
| `setTimeout(секунды, функция)` / `setInterval(секунды, функция)` / `clearTimer(номер)` | Таймеры в потоке интерфейса |
| `openWindow(путь[, параметры])` / `openWindowString(разметка[, параметры])` / `closeWindow(узел[, результат])` | Ещё одно окно (владелец, модальность, `onClosed`) / закрыть окно узла |
| `openFileDialog(параметры, несколько)` / `saveFileDialog` / `folderDialog` | Системные диалоги файлов |
| `onFileDrop(имя, функция)` | Файлы, брошенные на элемент с `onDrop="имя"` (узлы — событие `drop`, раздел «События») |
| `run()` | Цикл событий до закрытия главного окна; возвращает код выхода |

Узел `gran::ui::Node` (`gran/ui/node.hpp`) хранит вид элемента, `id`, содержимое `content` (`text`, `value`,
`checked`, `placeholder`…) и вычисленный стиль. После изменения содержимого из кода узел помечается
`ui::markDirty(узел, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT)`: движок перекомпонует и перерисует только нужное.

**Шаблоны.** Повторяющийся блок одинакового вида лучше описать списком из данных (раздел ниже).
Если блок собирается сложнее (как ответ с Markdown в `examples/chat/`), его можно вставить фрагментом
разметки `appendMarkup` или скопировать скрытый образец `ui::cloneTree` и вставить `append`.

**Фоновые потоки.** Обращаться к узлам можно только из потока интерфейса. Поток сети или вычислений передаёт
результат через `app.post(задача)` — задача выполнится в цикле событий, а окно проснётся само.

## События

Кроме действий (`onClick`, `onChange`) у любого элемента есть события — как в DOM браузера. Обработчик
получает узел и событие `ui::UiEvent` (`gran/ui/ui_event.hpp`) и может остановить его или отменить действие
движка по умолчанию.

```xml
<Stack id="board" onKeyDownCapture="hotKeys">
  <Box id="pad" onPointerDown="padDown" onPointerMove="padMove" onWheel="padWheel" onContextMenu="padMenu"/>
</Stack>
```

```cpp
app.onEvent("padMove", [](gran::ui::Node& pad, gran::UiEvent& event) {
    // event.local — точка в системе pad (с его transform), event.position — точка окна
});
app.onEvent("padMenu", [&](gran::ui::Node&, gran::UiEvent& event) {
    event.preventDefault();                                   // без встроенного меню «Копировать / Вставить»
    app.showPopupAt(*app.find("myMenu"), event.position);
});
```

**Маршрут.** Событие идёт от корня к цели (фаза захвата, атрибуты с суффиксом `Capture`), затем у самой цели
и обратно к корню (всплытие). `event.stopPropagation()` останавливает путь (обработчики текущего узла
довызываются), `stopImmediatePropagation()` — сразу. `event.target` — узел, которому событие адресовано,
`event.current` — узел, чей обработчик вызван, `event.phase` — фаза. Путь собирается до доставки; если
обработчик удалил узлы (`remove`, правка модели списка), доставка и действие по умолчанию прекращаются.

| Событие | Атрибут | Цель | Отмена (`preventDefault`) |
|---|---|---|---|
| `keyDown` / `keyUp` | `onKeyDown` / `onKeyUp` | узел в фокусе, без него — верхний слой или корень | `keyDown`: Tab, правка поля, Enter/пробел, стрелки и **символы** этой клавиши |
| `pointerDown` / `pointerUp` | `onPointerDown` / `onPointerUp` | узел под мышью или захвативший указатель | нажатие: фокус, выделение, ползунок, контекстное меню; отпускание: щелчок `onClick` и `doubleClick` |
| `pointerMove` | `onPointerMove` | то же | выделение мышью, ползунок, подменю |
| `pointerEnter` / `pointerLeave` | `onPointerEnter` / `onPointerLeave` | каждый узел, вошедший в цепочку под мышью или вышедший из неё | — (не всплывают) |
| `doubleClick` | `onDoubleClick` | узел под мышью (после второго отпускания) | — |
| `wheel` | `onWheel` | узел под мышью | прокрутка |
| `focus` / `blur` | `onFocus` / `onBlur` | получивший / потерявший фокус | — (не всплывают; `related` — второй узел) |
| `contextMenu` | `onContextMenu` | правый щелчок, клавиша меню, Shift+F10 | встроенное меню текста и полей |
| `cellEdit` | `onCellEdit` | ячейка `DataGrid`, чью правку записывают (`event.cell`) | запись значения: редактор остаётся с `<Invalid>` ([правка ячеек](#правка-ячеек)) |
| свои | `on="имя:действие …"` | `Application::dispatchEvent` | по договорённости приложения |

Неотменяемые события (`pointerEnter/Leave`, `focus/blur`, `dragEnter/Leave`, `dragEnd`) `preventDefault`
игнорируют. Уведомления `focus`, `blur`, `pointerEnter`, `pointerLeave` приходят после встроенной обработки
события окна (порядок как в браузере: `pointerDown`, `blur`, `focus`, `pointerUp`, `onClick`). Клавиши —
`event.key` (`platform::Key`: буквы A–Z по физической клавише, цифры, F1–F12, стрелки…), имя —
`platform::keyName(key)` («A», «Enter», «ArrowLeft», «F5»), модификаторы — `event.modifiers`.

**Обработчики.** Имя из атрибута ищется сначала среди `onEvent`, затем среди `onAction` (функция получает
только узел) и встроенных команд: `onDoubleClick="gran:maximize"`, `onPointerDown="gran:capturePointer"`
работают без кода. Из кода — слушатели узла:

```cpp
gran::ListenerId id = app.addEventListener(*app.find("list"), "keyDown", handler, /*capture*/ true);
app.removeEventListener(*app.find("list"), id);   // слушатель уходит и вместе с узлом
```

**Свои события.** `app.dispatchEvent(узел, "itemChosen", "строка")` проходит тот же маршрут; разметка ловит
его атрибутом `on="itemChosen:pickItem"`. Результат — `false`, если обработчик вызвал `preventDefault`.
Так элемент сообщает «наверх», не зная, кто его слушает (пример: кнопка «Сбросить доску» в `samples/events.xml`).

**Захват указателя.** `app.capturePointer(узел)` (или `gran:capturePointer` в разметке) направляет события мыши
узлу, где бы ни была мышь, до отпускания кнопки или `releasePointer(узел)` — так пишутся свои ползунки,
ручки изменения размера, рисование.

### Перетаскивание узлов

```xml
<Stack items="todo" acceptDrop="task" onDrop="moveTask">
  <ItemTemplate>
    <Box style="card" draggable="true" dragFormat="task" dragData="{title}" onDoubleClick="flipTask">…</Box>
  </ItemTemplate>
</Stack>
```

Узел с `draggable="true"` начинает перетаскивание, когда мышь с нажатой кнопкой уходит дальше 4 пикселей.
Данные — формат `dragFormat` (по умолчанию `node`) и строка `dragData` (по умолчанию `id`, в шаблонах —
подстановки `{поле}`); `event.drag` в `dragStart` их можно сменить, `preventDefault` — отменить перетаскивание.
Зона — ближайший к мыши узел с `acceptDrop`, в списке которого есть формат (`*` — любой); поддерево
источника зоной не бывает. Зона получает `dragEnter`, `dragOver` (отмена — «сюда нельзя»), `dragLeave`
и `drop` (`event.related` — перетаскиваемый узел), источник — `dragStart` и `dragEnd` (`event.dropped`).
Пока идёт перетаскивание, источник в состоянии `<Dragging>`, согласная зона — в `<DropTarget>`, курсор
«переместить» или «нельзя»; Esc и потеря фокуса окном отменяют его. `onDrop` у той же зоны принимает и файлы
из Проводника (`onFileDrop`). Типичный обработчик `drop` переносит запись модели списка:

```cpp
app.onEvent("moveTask", [&](gran::ui::Node& column, gran::UiEvent& event) {
    gran::ItemRef item = app.itemOf(*event.related);
    gran::data::Record record = item.model->at(item.index);
    item.model->remove(item.index);                    // узел карточки удаляется привязкой
    app.model(column.content.items).append(record);
});
```

Пример целиком — `gran_gallery samples/events.xml` (обработчики — `examples/gallery/gallery_board.cpp`).

## Команды и горячие клавиши

Команда `<Command>` (как `QAction` в Qt) — одно действие для кнопки, пункта меню и сочетания клавиш.
Элементы ссылаются на неё атрибутом `command`; выключенная команда выключает их все и перестаёт срабатывать
с клавиатуры.

```xml
<Resources>
  <Command id="saveDoc" text="Сохранить" key="Mod+S" action="save"/>
  <Command id="refresh" text="Обновить" key="F5 Mod+R"/>
  <Command id="deleteNote" text="Удалить" key="Del" scope="focus" within="notes" action="deleteNote"/>
  <Command id="quit" text="Выход" key="Mod+Q" action="gran:close"/>
</Resources>
…
<Button command="saveDoc"/>                          <!-- подпись «Сохранить» — из команды -->
<Popup id="fileMenu">
  <MenuItem command="saveDoc"/>                      <!-- справа подпись «Ctrl+S» -->
  <MenuItem command="quit"/>
</Popup>
```

| Атрибут | Значение |
|---|---|
| `id` | имя команды (уникально вместе с `id` элементов окна) |
| `action` | действие (`onAction`, `gran:…`); без него — действие с именем `id` |
| `text` | подпись кнопок и пунктов меню, у которых нет своей |
| `key` | сочетания через пробел: модификаторы `Mod` и `Ctrl` (Ctrl в Windows и Linux, Cmd на macOS), `Shift`, `Alt`, `Meta` через `+` и клавиша — `S`, `F5`, `Enter`, `Del`, `Esc`, `Left`, `PgUp`, `Insert`… (регистр не важен). `Meta` обозначает клавишу Windows, Super на X11 или физическую Control на macOS. Сочетания, занятые системой, могут не доходить до приложения. |
| `scope` | `window` (по умолчанию) — в своём окне; `focus` — пока фокус внутри элемента `within`; `global` — во всех окнах программы |
| `enabled` | `false` — команда и её элементы выключены |

**Кто получает клавишу.** Сначала `keyDown` идёт обработчикам (отменённый `preventDefault` до команд не
доходит), затем ищется команда: области `focus`, чей `within` содержит фокус (самый глубокий — первым), затем
`window` и `global` своего окна, затем `global` других окон. Команды не перехватывают то, что элемент в
фокусе делает сам: в поле ввода — набор и правку (всё без Ctrl и Alt, кроме F1–F12; Ctrl+A/C/X/V/Z/Y,
Ctrl+стрелки, Home/End, Backspace/Delete; Ctrl+Alt — это AltGr), у кнопок, флажков и ползунков — стрелки,
пробел и Enter, у выделенного текста — Ctrl+A/C; Tab всегда переводит фокус. При открытом меню или списке
команды не срабатывают, при модальном диалоге — только команды `focus` внутри него. Сочетания действуют
в пределах программы, не во всей системе. Сработавшая команда поглощает клавишу (её символы в поле не попадают).

**Выполнение.** Действие получает узел: для кнопки и пункта меню — их самих, для сочетания — узел в фокусе
(без фокуса — корень окна). Подпись команды получают только элементы без своего `text` и без детей
(кнопка-иконка остаётся без подписи); подпись первого сочетания видна справа в пункте меню и доступна
дикторам (свойство UIA AcceleratorKey). Атрибуты `command` и `enabled` у одного элемента схема запрещает:
включённость задаёт команда.

```cpp
app.onAction("save", [&](gran::ui::Node& from) { /* … */ });
app.setCommandEnabled("saveDoc", false);   // кнопка, пункт меню и Ctrl+S выключены
app.commandEnabled("saveDoc");             // false
app.runCommand("refresh");                 // выполнить из кода; false — нет такой или выключена
```

`setCommandEnabled` действует на все окна, переживает перезагрузку разметки и окна, открытые позже (можно
вызвать и до `loadFile`). В разметке те же операции — `gran:runCommand:id`, `gran:enableCommand:id`,
`gran:disableCommand:id`. Кнопка другого окна может ссылаться на команду `scope="global"` главного окна.
Пример целиком — `gran_gallery samples/commands.xml` (действия — `examples/gallery/gallery_commands.cpp`).

## Отмена и повтор

**В полях.** У каждого `Input` и `TextArea` своя история правок: Ctrl+Z — отменить, Ctrl+Y и Ctrl+Shift+Z —
повторить; те же пункты «Отменить» и «Повторить» есть в контекстном меню поля (выключены, когда шагов нет).
Набор подряд — один шаг (как в браузере и Qt), так же подряд идущие Backspace и подряд идущие Delete. Новый шаг
начинается после перемещения каретки (мышь, стрелки, Home/End, Ctrl+A), паузы в наборе дольше секунды, вставки,
вырезания, удаления выделения и новой строки. Отмена возвращает текст и выделение, какими они были до правки,
и вызывает `onChange`, как обычная правка. История поля — 100 шагов; текст, заданный из кода (`gran_app_apply`,
запись списка, перезагрузка, присваивание `content.text`), её сбрасывает. `undo="false"` у поля — правки
не записываются вовсе (поле, текст которого ведёт код).

**В программе.** Для своих действий (удалить заметку, переместить фигуру) — стеки отмены приложения
(как `QUndoStack`): шаг кладётся уже выполненным, отмена и повтор вызывают его обработчики.

```cpp
std::string removed = notes.take(index);              // действие выполнено
app.pushUndo([&, index, removed] { notes.insert(index, removed); },   // отменить
             [&, index] { notes.take(index); });                     // повторить
app.undo();                     // или <Command action="gran:undo"/>; false — нечего отменять
app.undoStack().setClean();     // документ сохранён
app.onUndoChanged([&](const std::string& stack, const gran::UndoStack& state) {
    showTitle(state.isClean() ? name : "* " + name);  // своя функция: «*» — есть несохранённое
});
```

```xml
<Command id="undo" text="Отменить" key="Mod+Z" action="gran:undo"/>
<Command id="redo" text="Повторить" key="Mod+Y Mod+Shift+Z" action="gran:redo"/>
<Command id="undoLayer" key="Mod+Alt+Z" action="gran:undo:layers"/>   <!-- свой стек "layers" -->
```

Команды с действием `gran:undo`, `gran:redo` (`:имя` — свой стек) включаются и выключаются сами по стеку —
`setCommandEnabled` для них не нужен. Стеки создаются при первом обращении, `""` — основной.

**Поле и программа вместе.** `gran:undo` и `gran:redo` без имени стека сначала работают с редактируемым полем
окна — как Ctrl+Z в нём: «Правка → Отменить» при фокусе в поле отменяет набор, а когда в поле отменять нечего — шаг
программы. Редактируемое поле — поле в фокусе или поле, откуда открыли меню. Кнопки с `command` или `popup`
(панель инструментов, кнопка меню) при щелчке фокус у поля не забирают, как в настольных программах; Tab переводит
на них фокус как обычно. Включённость этих команд учитывает и поле. Именованные стеки (`gran:undo:имя`), а также
`app.undo()` и `gran_app_command("undo")` из кода работают только со стеком программы.

| Операция | Смысл |
|---|---|
| `undoStack(имя)` | Стек (`gran::UndoStack`): `push`, `undo`, `redo`, `canUndo`, `canRedo`, `isClean`, `setClean`, `clear`, `count`, `index`, `setLimit` (0 — без предела) |
| `pushUndo(отменить, повторить, имя)` | Записать выполненное действие парой обработчиков |
| `undo(имя)`, `redo(имя)` | То же, что `gran:undo[:имя]`, `gran:redo[:имя]` |
| `onUndoChanged(обработчик)` | Вызывается после каждой смены любого стека (шаг, отмена, повтор, `setClean`, `clear`) |
| `gran:clearUndo[:имя]`, `gran:setUndoClean[:имя]`, `gran:setUndoLimit:имя:N` | Те же операции из разметки и C ABI |

Свой шаг с объединением — наследник `gran::UndoStep` (`gran/undo/undo_stack.hpp`): `mergeId()` ≥ 0 и
`mergeWith(next)` вбирает следующий шаг того же вида, пока объединение не прервали (`breakMerge`, отмена, повтор,
`setClean`; на «чистой» позиции шаги не сливаются). Предел отбрасывает самые старые шаги; если с ними ушла
«чистая» позиция, `isClean()` к ней уже не вернётся. Обработчик шага не вызывает `undo`/`redo` своего стека,
а шаги, записанные во время отмены, игнорируются (изменение — следствие отмены, а не новая правка).
Стеки переживают перезагрузку разметки — шаги находят узлы по id (`app.find`), а не хранят указатели.
Пример — `gran_gallery samples/commands.xml` (заметки: удаление и добавление отменяются, «*» в заголовке).

## Списки из данных

Разметка описывает вид одной записи, данные живут в модели внутри движка — коду не нужно строить узлы:

```xml
<Resources>
  <Data name="contacts">                       <!-- начальные данные (можно и из кода) -->
    <Item name="Анна" mail="anna@example.org"/>
    <Item name="Борис" mail="boris@example.org"/>
  </Data>
</Resources>
...
<Stack items="contacts" spacing="8">
  <Text>Контакты</Text>                       <!-- свои дети остаются первыми -->
  <ItemTemplate>
    <Stack style="row" tooltip="{mail}" onClick="openContact">
      <Text fontWeight="600">{name}</Text>
      <Text>Почта: <Span color="#2563eb">{mail}</Span></Text>
    </Stack>
  </ItemTemplate>
</Stack>
```

```cpp
gran::data::ListModel& contacts = app.model("contacts");
contacts.append({{"name", "Вера"}, {"mail", "vera@example.org"}});   // + копия шаблона
contacts.set(0, "name", "Анна С.");                                  // меняется только этот текст
contacts.remove(1);                                                  // удаляется одна копия

// в обработчике действия openContact:
gran::ItemRef item = app.itemOf(node);              // item.model == &contacts, item.index — номер записи
```

- Подстановки `{поле}` работают в `text`, `placeholder`, `source`, `tooltip`, `accessibleName` и в тексте тегов (в том числе
  в `Span`). `{{` и `}}` — сами скобки; поле, которого нет в записи, даёт пустую строку.
- Правка модели меняет только затронутые копии: вставка и удаление — свои узлы, смена поля — только тексты
  с подстановками. Фокус, выделение и прокрутка остальных записей сохраняются.
- Запись — строки (`gran::data::Record`: имя поля → текст); формат значений решает приложение.
- `<Data>` при загрузке заменяет содержимое модели; модель можно заполнять и до загрузки разметки.
- Списки можно вкладывать (шаблон внутри шаблона), но вложенный список связан с моделью по имени — общей
  для всех записей.
- Модель меняется только в потоке интерфейса; фоновый поток передаёт данные через `app.post`.
- **Длинный список** — `virtual="true"` у `Stack` с `items` внутри `Scroll`: копии строятся только для записей около
  видимой области (плюс по 8 с каждой стороны), остальные заменяют две распорки. Список из 100 000 записей строится
  за доли миллисекунды и прокручивается за ~1 мс на кадр. Записи могут быть разной высоты: размер каждой записи,
  побывавшей на экране, запоминается, а ещё не виденные занимают средний размер измеренных — полоса прокрутки
  уточняется по мере прокрутки, а видимые строки при этом не прыгают (якорь прокрутки).
  Копии вне окна не существуют: `app.find` и `itemOf` видят только записи в окне, а состояние внутри копии
  (выделение, фокус) при уходе записи за окно теряется.
- `gran_snapshot` строит списки из `<Data>` без окна — кадр списка проверяется без программы
  (пример — `samples/lists.xml`).

Фрагмент разметки во время работы — `app.appendMarkup(родитель, "<Stack>…</Stack>")`: один корневой элемент,
проверка той же схемой, стили `style="…"` и значения темы `$имя` — из документа. Ошибка — `MarkupException`
с позицией внутри фрагмента; дерево при этом не меняется.

**Живой документ.** Разметка после загрузки не выбрасывается: её DOM остаётся в окне, и узлы знают свои элементы.
Поэтому атрибут можно поменять «в файле» прямо во время работы — `app.setMarkupAttribute(*app.find("sidebar"),
"width", "320")`: правка проверяется схемой (ошибка — `MarkupException`, всё остаётся как было), узел перестраивается,
а текст полей, отметки, выбранные вкладки и прокрутка внутри него сохраняются. `app.saveMarkup()` отдаёт разметку
окна с правками, вставками `appendMarkup` и удалениями `remove` — её можно сохранить и загрузить при следующем
запуске. Перезагрузка файла (`reload`, `--watch`) тоже стала частичной: перестраиваются только изменившиеся
ветви, а набранный текст и фокус не теряются. Подробности — в [API](api.md#живой-документ).

## Модели: таблицы, деревья, сортировка, выделение

Список из `<Data>` — лишь один вид модели. Кроме него в `<Resources>` (после стилей, до `<Variable>`) объявляются
таблицы, деревья и представления поверх них; все они живут в ядре, видны выражениям `{…}` и коду по имени. Имена
моделей всех видов — одно пространство: `orders` не может быть одновременно списком и деревом.

```xml
<Data name="orders" source="data/orders.json" select="orders" fetch="20">  <!-- JSON: свой разборщик, порции по 20 -->
  <Column name="sum" title="Сумма" type="number"/>                           <!-- таблица: описание столбцов -->
  <Field name="client" path="client.name"/>                                  <!-- поле из вложенного объекта -->
  <Field name="sum" path="sum"/>
</Data>
<SortFilter name="visible" source="orders" sort="sum:number desc, client"
            filter="contains(@client, $query)"/>                             <!-- прокси: порядок и фильтр -->
<Selection name="sel" model="visible" mode="extended"/>                      <!-- выделение строк прокси -->
<Tree name="org" source="data/org.xml" select="/org/dept" children="dept"/>  <!-- XML потоково (SAX) -->
<TreeList name="orgRows" tree="org" expanded="1" sort="name"/>               <!-- дерево строками для списков -->
<Variable name="query"/>
...
<Scroll grow="1">
  <Stack items="visible" selection="sel" virtual="true">
    <ItemTemplate>
      <Stack style="row"><Text>{client}</Text><Text>{sum}</Text></Stack>
    </ItemTemplate>
  </Stack>
</Scroll>
<Text>Выбрано {$sel.count} на сумму {sum(sel/Item/@sum)}</Text>
```

- **`<Data>`** — список; с `<Column name title type>` это таблица (тип `text|number|date|boolean` — подсказка
  будущему DataGrid, записи по-прежнему строки). Записи — `<Item>` или файл `source` (путь от файла разметки).
- **Источник XML** разбирается SAX «Берёсты» без DOM всего файла: `select` — шаги `/имя`, `//имя` и `*` (без `/`
  в начале — как `//`), найденный элемент собирается в маленький DOM записи, и пути `<Field path>` — уже полный
  XPath 1.0 относительно него (`@price`, `title`, `sum(line/@qty)`). Без `<Field>` поля — атрибуты записи и простые
  дочерние элементы. **JSON** — свой разборщик (RFC 8259, `\uXXXX`, суррогатные пары): `select` — имена через точку
  к массиву записей, вложенные объекты разворачиваются в поля `клиент.имя`, массивы внутри записи пропускаются.
  Ошибка файла — ошибка загрузки разметки с местом в файле (`DataException`: файл, строка, столбец).
- **Ленивая подгрузка** — `fetch="N"`: сразу N записей, следующие порции — когда окно виртуального списка доходит
  до конца (или `model.fetchMore()` из кода). JSON продолжает читать файл с места остановки; XML разбирается
  в рабочем потоке, который после каждой порции ждёт следующего запроса, — в памяти не больше порции, а результат
  не зависит от планировщика. Из кода — свой `data::ListFetcher` (`model.setFetcher`).
- **`<SortFilter source sort filter>`** — прокси над любым списком (и над другим прокси): ключи «поле[:text|number|natural]
  [asc|desc]» через запятую (текст — без учёта регистра, `natural` — «файл2» раньше «файл10»), фильтр — выражение
  XPath по записи с переменными `$имя`; смена переменной пересчитывает фильтр сама. Правки источника прокси
  обрабатывает точечно: новая запись встаёт на своё место, правка поля переставляет строку (её копия в списке
  переезжает, а не строится заново). Запись через прокси (двусторонняя привязка в шаблоне) уходит в источник.
- **`<Tree>`** — дерево: вложенные `<Item>` или файл (`children` — имя элемента XML или члена JSON с детьми).
  **`<TreeList tree expanded sort filter>`** показывает раскрытые узлы подряд — это обычный список для `items="…"`.
  В шаблоне — `$depth`, `$expanded`, `$hasChildren`; `onClick="gran:toggle"` (`gran:expand`, `gran:collapse`)
  у элемента строки раскрывает её. Сортировка — среди братьев; фильтр оставляет подходящие узлы и всех их предков
  (предки при смене фильтра раскрываются).
- **`<Selection model mode>`** — выделение (`none|single|multi|extended`). Контейнер с `selection="…"` принимает фокус:
  щелчок выделяет (Ctrl — добавить, Shift — диапазон), стрелки, Home/End, PageUp/PageDown двигают текущую запись
  (Shift — диапазон, Ctrl — без смены отметок, Ctrl+Shift — диапазон с сохранением прежних отметок), пробел отмечает, Ctrl+A — все; у плоского дерева стрелки
  вправо/влево раскрывают и сворачивают. Копия отмеченной записи получает состояние стиля `<Selected>`;
  в шаблоне — `$selected` и `$current`; в выражениях — `$sel.current` (номер, -1 — нет), `$sel.count` и элемент
  `sel/Item` с копиями отмеченных записей. Отметки следуют за записями при вставке, удалении и сортировке;
  в дереве отметки свёрнутой ветки сохраняются и возвращаются при раскрытии (в `$sel.count` скрытые не входят),
  текущая запись при свёртке переходит на родителя; щелчок без Ctrl и `clear` снимают и скрытые отметки.
- Выражения видят дерево вложенными `Item` (`count(org//Item)` — все узлы), прокси и `TreeList` — как списки.

Из кода:

```cpp
gran::data::TreeModel& org = app.tree("org");
gran::data::NodeId sales = org.append(org.root(), {{"name", "Продажи"}});  // номер узла стабилен
org.setLazy(sales, true);                         // дети загрузятся при первом раскрытии (setFetcher)
app.createProxy("cheap", "orders").setSort(gran::data::parseSortKeys("sum:number"));
app.setFilterExpression("cheap", "number(@sum) < 1000");
gran::data::SelectionModel& sel = app.createSelection("pick", "cheap");
sel.activate(0, false, false);                    // как щелчок
gran::data::SourceSpec spec;                      // загрузка файла из кода
spec.path = "export.xml"; spec.select = "/rows/row"; spec.fetch = 500;
app.loadData("rows", spec);
```

`ItemRef` (`app.itemOf(node)`) теперь указывает на `data::ListSource` — общий интерфейс хранилища, прокси и
плоского дерева, плюс модель выделения списка. Код, который удалял запись через `item.model->remove(…)`, приводит
указатель к `data::ListModel*` (`dynamic_cast`) или работает с `app.model(имя)`. Пример — `samples/models.xml`.

![Модели: дерево из XML, таблица из JSON с сортировкой и выделением](images/models.png)

## Таблица DataGrid

`<DataGrid>` показывает список записей таблицей: строка заголовков, строки — записи модели `items` (хранилище,
прокси `<SortFilter>` или плоское дерево), столбцы — `<GridColumn>`. Части таблицы строит движок: строку заголовков,
прокрутку и список строк. Строки виртуальные (как `virtual="true"` у списка, 2.2.1): копии есть только у видимых
записей, строки могут быть разной высоты; `virtual="false"` — все строки сразу.

```xml
<SortFilter name="visibleOrders" source="orders" sort="number:number"/>
<Selection name="orderSel" model="visibleOrders" mode="extended"/>
...
<DataGrid items="visibleOrders" selection="orderSel" grow="1">
  <GridColumn field="number" title="№" width="64" textAlign="end"/>
  <GridColumn field="client" title="Клиент" width="1fr" minWidth="160"/>
  <GridColumn field="city" title="Город" width="auto" maxWidth="180"/>
  <GridColumn field="status" title="Состояние" width="130">
    <CellTemplate><Text style="badge">{status}</Text></CellTemplate>
  </GridColumn>
</DataGrid>
```

- **Столбец:** `field` — поле записи (текст ячейки и ключ сортировки), `title` — заголовок. `width` — дорожка сетки:
  число (px), `auto` — по самому широкому содержимому заголовка и показанных строк (при прокрутке не сужается, чтобы
  строки не «прыгали»), `1fr` — доля остатка (по умолчанию), `minmax(…, …)`; `minWidth` и `maxWidth` ограничивают
  итог. Доля не раздвигается содержимым: длинное значение обрезается многоточием. Свойства текста у `<GridColumn>`
  (`textAlign`, `color`, `fontWeight`…) относятся к тексту ячеек поля; `textAlign` выравнивает и заголовок.
- **Своя ячейка** — `<CellTemplate>` с одним элементом, подстановками `{поле}` и выражениями `{…}`, как `<ItemTemplate>`.
- **Выделение** — `selection="…"` (модель того же списка): щелчок и стрелки вверх/вниз, PageUp/PageDown,
  Ctrl+Home/Ctrl+End двигают текущую строку по правилам `<Selection>`; стрелки влево/вправо, Home/End — **текущая
  ячейка** в текущей строке (состояние стиля `<Current>`, у темы — рамка цвета акцента). Щелчок по ячейке делает
  текущим и её столбец.
- **Сортировка** — щелчок по заголовку (или Enter и пробел на заголовке в фокусе), когда `items` — прокси `<SortFilter>`:
  по возрастанию, повторный — по убыванию; ключи прокси заменяются одним ключом столбца. Сравнение — `sortType`
  (`text|number|natural`), по умолчанию по типу `<Column type>` источника; `sortable="false"` — столбец не сортируется.
  У отсортированного столбца — стрелка и состояние `<Checked>` заголовка; начальная сортировка прокси тоже
  отмечается стрелкой. Выделение идёт за записями. Без прокси щелчок по заголовку ничего не делает.
- **Стиль** — стили темы `DataGrid`, `GridHeader`, `GridHeaderCell` (`Hover`, `Pressed`, `Focused`, `Checked`),
  `GridRow` (`Hover`, `Selected`), `GridCell` (`Current`); свой `<Style>` с таким именем заменяет стиль темы.
- Таблица — прокручиваемый блок в обе стороны: её размер не больше места, которое даёт родитель (обычно
  `grow="1"`); столбцы шире таблицы прокручиваются вбок (полоса прокрутки, колесо с Shift, тачпад). Текущий столбец,
  выбранный стрелками, Home или End, прокручивается в видимую часть.

### Ширина, порядок и закрепление столбцов

```xml
<DataGrid id="orders" items="visibleOrders" selection="orderSel" grow="1"
          frozenColumns="1" pinnedTop="bigOrders" pinnedBottom="totals">
  <GridColumn field="number" title="№" width="64" resizable="false"/>
  <GridColumn id="who" field="client" title="Клиент" width="1fr"/>
  ...
</DataGrid>
```

- **Ширина мышью:** край заголовка (курсор ↔) тянет ширину столбца — она становится пиксельной, в пределах
  `minWidth`/`maxWidth` и не уже 24 px; двойной щелчок по краю — ширина по содержимому (`auto`). С клавиатуры: на
  заголовке в фокусе Shift+←/→ — на 10 px. `resizable="false"` у столбца или у таблицы запрещает.
- **Порядок:** заголовок перетаскивается на место другого (за середину соседа); с клавиатуры — Ctrl+←/→ на заголовке
  в фокусе. Переставляются заголовки, ячейки всех строк и шаблоны, текущий и отсортированный столбцы идут за своими.
  Перетаскивание не сортирует: сортирует только щелчок без сдвига. `reorderable="false"` у таблицы запрещает.
- **Сохранение:** у таблицы с `id` в окне с `layout` раскладка столбцов сохраняется в настройках программы сама (как
  положение панелей) — атрибут `columnLayout="ключ[:ширина] …"`: порядок столбцов и ширины, изменённые
  пользователем (`number client:180 sum:auto`). Ключ столбца — `id`, без него `field`. Раскладка пишется, только если
  пользователь её менял: иначе новый порядок разметки в следующей версии программы перекрывался бы сохранённым.
  Неизвестные ключи (столбец убран) пропускаются, новые столбцы встают следом в порядке разметки; испорченное значение
  в файле настроек пропускается с предупреждением в журнал, программа запускается с разметкой.
- **Закреплённые столбцы:** `frozenColumns="N"` — первые N столбцов не уезжают при прокрутке вбок; остальные уходят
  под них. Столбец, перетащенный в первые N, тоже становится закреплённым.
- **Закреплённые строки:** `pinnedTop` и `pinnedBottom` — модели (хранилище или прокси) строк над и под прокруткой:
  итоги, избранные или «крупные» записи. Ячейки — те же столбцы и шаблоны, ширины и сдвиг вбок — общие с таблицей;
  закреплённые строки не виртуальные и не выделяются; на прокси `<SortFilter>` они сортируются щелчком по заголовку
  вместе с таблицей.
- **Остаток ширины:** если долевых (`fr`) столбцов нет — например, пользователь сделал единственный такой столбец
  пиксельным, — остаток отдаётся последнему столбцу (в пределах его `maxWidth`), и справа не остаётся пустоты.
- **Виртуализация столбцов:** ячейки столбцов вне видимой части не меряются, не размещаются и не рисуются — таблица
  с сотнями столбцов прокручивается так же быстро, как с десятком. Высота строки — по видимым ячейкам; ширина
  столбца `auto` считается по всем ячейкам строк окна, а не только видимым.

### Правка ячеек

```xml
<DataGrid items="visibleOrders" selection="orderSel" editable="true" grow="1">
  <GridColumn field="number" title="№" width="64" editable="false"/>
  <GridColumn field="client" title="Клиент" width="1fr"/>
  <GridColumn field="sum" title="Сумма" width="110" type="number"/>
  <GridColumn field="date" title="Дата" width="110" type="date"/>
  <GridColumn field="paid" title="Оплачен" width="90" type="boolean"/>
  <GridColumn field="status" title="Состояние" width="130">
    <EditTemplate>
      <ComboBox>
        <MenuItem value="new" text="Новый"/>
        <MenuItem value="done" text="Выполнен"/>
      </ComboBox>
    </EditTemplate>
  </GridColumn>
</DataGrid>
```

- **Включение:** `editable="true"` у таблицы (по умолчанию таблица только показывает данные); `editable="false"`
  у столбца запрещает править его. Столбец без `field` не правится. Нужна модель выделения `selection` — правится
  текущая ячейка текущей строки.
- **Как открыть редактор:** F2 или Enter на таблице в фокусе, двойной щелчок по ячейке или набор символа — тогда
  значение заменяется набранным (как в электронных таблицах). Пробел по-прежнему отмечает строку.
- **Как закончить:** Enter записывает значение, Esc отменяет, Tab и Shift+Tab записывают и открывают редактор
  следующего (предыдущего) правимого столбца той же строки. Щелчок мимо (фокус ушёл) и закрытие окна тоже записывают —
  обработчик `onClose` видит уже набранное значение. После Enter и Esc
  фокус возвращается таблице — стрелки снова ходят по ячейкам.
- **Тип и проверка** — `type` столбца (`text`, `number`, `date`, `boolean`), по умолчанию — тип `<Column type>`
  источника. Число: цифры с точкой или запятой и порядком (`-3,5` записывается как `-3.5`); дата: `ГГГГ-ММ-ДД` или
  `ДД.ММ.ГГГГ` (записывается как `ГГГГ-ММ-ДД`, дата должна существовать); логическое — флажок (`true`/`false`).
  Пустое значение подходит любому типу. Значение с ошибкой не записывается: редактор остаётся открытым с состоянием
  стиля `<Invalid>` (у темы — красное подчёркивание), Esc отменяет. Если фокус ушёл, а значение с ошибкой, правка отменяется.
- **Свой редактор** — `<EditTemplate>` с одним элементом и подстановками `{поле}`, как `<CellTemplate>`. Значение правит
  первый внутри него элемент: поле ввода, многострочное поле, числовое поле `NumberBox`, список `ComboBox` (значение — `value` пункта),
  флажок, переключатель или ползунок. В многострочном поле Enter — новая строка, запись — Ctrl+Enter (или Enter
  при `submitKey="enter"`).
- **Отмена:** каждая записанная правка — шаг стека отмены (`gran:undo`, `Application::undo`); `undoStack="имя"` — свой
  стек таблицы, `undo="false"` — без шагов. Шаг помнит запись в хранилище, а не строку на экране: отмена работает и после
  сортировки или фильтра прокси.
- **Что видит модель:** значение пишется через `set` источника (прокси пишет в своё хранилище) — подписчики модели
  и выражения привязки получают обычное уведомление `changed`. Пока редактор открыт, записи можно добавлять, удалять
  и сортировать: значение уйдёт в ту же запись; удалённая запись не получит ничего. Если строку с редактором убрала
  прокрутка виртуального списка, набранное значение записывается сразу.
- **Стиль** — поле ввода или список прямо в ячейке получает стиль темы `GridEditor` (без своей рамки и отступов:
  текст стоит там же, где стоял текст ячейки, рамка — у текущей ячейки). Свой `<Style name="GridEditor">` заменяет его.
- **Проверка кодом программы** (2.2.6) — событие `cellEdit`: приходит, когда значение прошло проверку типа столбца,
  но ещё не записано. Цель — ячейка, событие всплывает к таблице, поэтому обработчик ставят у таблицы
  (`onCellEdit="действие"` или `addEventListener(таблица, "cellEdit", …)`). В `event.cell` — `row` (номер записи
  в источнике таблицы), `field`, `oldValue`, `value`. Обработчик может заменить `value` (новое значение снова
  проверяется типом) или отказать: `preventDefault()` либо текст `cell.error` — он станет подсказкой у поля, редактор
  останется открытым с `<Invalid>`. Если правка заканчивается уходом фокуса, отказ отменяет её.

```cpp
app.onEvent("checkOrder", [](gran::ui::Node&, gran::ui::UiEvent& event) {
    if (event.cell.field == "sum" && std::stod(event.cell.value) > 10000000)
        event.cell.error = "Сумма — не больше 10 000 000";
});
```

Си-интерфейс: у `gran_input_event` поля `cell_row`, `cell_field`, `cell_old`, `cell_value`; ответ внутри обработчика —
`gran_event_set_cell(event, value, error)`. В обёртках: Python — `event.cell_value = …` или `event.refuse("…")`,
C# — `e.CellValue = …` / `e.Refuse("…")`, Java — `event.cellValue = …` / `event.refuse("…")`. Пример — `samples/grid.xml`
(обработчик `checkOrder` — в `gran_gallery`).

### Дерево TreeView и таблица-дерево

```xml
<Tree name="org" source="data/departments.xml" select="/org/dept" children="dept"/>
<TreeList name="orgRows" tree="org" expanded="1" sort="name"/>
<Selection name="deptSel" model="orgRows" mode="single"/>
...
<TreeView items="orgRows" selection="deptSel" field="name" width="260"/>

<TreeView items="orgRows" selection="deptSel" indent="20">
  <ItemTemplate>
    <Stack orientation="horizontal" spacing="6" grow="1">
      <Text grow="1">{name}</Text>
      <Text style="muted">{staff}</Text>
    </Stack>
  </ItemTemplate>
</TreeView>

<DataGrid items="orgRows" selection="deptSel" grow="1">
  <GridColumn field="name" title="Отдел" tree="true" width="1fr"/>
  <GridColumn field="staff" title="Сотрудников" width="110" textAlign="end"/>
</DataGrid>
```

- **TreeView** показывает плоское дерево `<TreeList>`: строки — узлы раскрытых веток. Части строит движок: прокрутку
  и виртуальный список строк (`virtual="false"` — все строки сразу). В строке — кнопка раскрытия со сдвигом `indent`
  на уровень (по умолчанию 16) и подпись: поле `field` или своё содержимое `<ItemTemplate>` с `{поле}` и выражениями
  строки `$depth`, `$expanded`, `$hasChildren`.
- **Раскрытие:** щелчок по кнопке (стрелка вправо — ветка свёрнута, вниз — раскрыта; у листа стрелки нет), двойной
  щелчок по строке, стрелки: вправо — раскрыть или перейти к первому ребёнку, влево — свернуть или перейти к родителю.
  Выделение переживает свёртку ветки: ключ строки — её узел.
- **Ленивые ветки:** узел с `setLazy(узел, true)` показывает кнопку раскрытия, а детей загружает подгрузчик
  (`TreeModel::setFetcher`) при первом раскрытии — так строятся деревья папок и больших справочников.
- **Таблица-дерево:** `tree="true"` у столбца таблицы над `<TreeList>` — в ячейках этого столбца кнопка раскрытия со
  сдвигом по глубине (`indent` у столбца), стрелки влево/вправо в нём работают с деревом, двойной щелчок по строке
  без правки раскрывает ветку. Без `tree` дерево по-прежнему ведёт первый столбец. Правка ячейки столбца-дерева
  оставляет кнопку на месте — редактор встаёт на место текста.
- **Стиль** — стили темы `TreeView`, `TreeRow` (`Hover`, `Selected`) и `TreeExpander` (`Hover`; размер кнопки —
  `width`/`height`, цвет стрелки — `color`).

### Строка фильтров

```xml
<DataGrid items="visibleOrders" selection="orderSel" filterRow="true" grow="1">
  <GridColumn field="number" title="№" width="64" filterable="false"/>
  <GridColumn field="client" title="Клиент" width="1fr"/>
  <GridColumn field="sum" title="Сумма" width="110" type="number"/>
</DataGrid>
```

- `filterRow="true"` — под заголовками строка с полем фильтра у каждого столбца с `field`; `filterable="false"`
  у столбца — без поля. Набранное — подстрока без учёта регистра (латиница, кириллица, греческий). У числового столбца
  (`sortType`/`type` или `<Column type="number">` источника) текст «>100», «>=10», «<5», «<=5», «=0», «<>3» сравнивает
  числа; ячейка не числом в сравнение не проходит.
- Условия всех столбцов складываются (И) и ставятся фильтром на прокси `<SortFilter>` или плоское дерево `<TreeList>`,
  на которое смотрит таблица, — **поверх** их выражения `filter`: запись видна, если её пропускают оба. У дерева видны
  подходящие узлы и их предки (предки раскрываются). Стёртые условия возвращают прежний фильтр. Таблица над хранилищем
  без прокси не фильтруется.
- Поле фильтра переезжает вместе со столбцом при перестановке; стиль — `GridFilterRow` (строка) и `GridFilter` (поле).

Таблицы и деревья доступны экранным дикторам — см. «[Доступность](#доступность)». Примеры — `samples/grid.xml`
(строка фильтров) и `samples/models.xml` (TreeView, таблица-дерево).

![Таблица DataGrid: столбцы px, auto и fr, своя ячейка, сортировка, закреплённый столбец и строки сверху](images/grid.png)

## Выражения привязки

Значение атрибута в фигурных скобках — выражение XPath 1.0: движок вычисляет его сам и пересчитывает, когда
меняется то, от чего оно зависит. Интерфейс из примера `samples/bindings.xml` — поиск по списку с подсчётом —
работает без строчки кода приложения:

```xml
<Resources>
  <Data name="tasks">
    <Item title="Разобрать почту" done="true"/>
    <Item title="Проверить печать" done="false"/>
  </Data>
  <Variable name="query"/>                                  <!-- переменная $query, строка -->
  <Variable name="details" type="boolean" value="true"/>
  <Variable name="panel" type="number" value="220"/>
</Resources>
...
<Input placeholder="Поиск" value="{$query}"/>               <!-- двусторонняя: ввод пишет в $query -->
<Text>Найдено {count(tasks/Item[contains(@title, $query)])} из {count(tasks/Item)}</Text>
<Stack items="tasks">
  <ItemTemplate>
    <Stack visible="{contains(@title, $query)}"
           background="{substring('#ffffff#eef2f6', 1 + 7 * ($index mod 2), 7)}">
      <CheckBox checked="{done}"/>                          <!-- двусторонняя: пишет поле done записи -->
      <Text>{title}</Text>
    </Stack>
  </ItemTemplate>
</Stack>
<Button onClick="gran:toggleVariable:details">Подробности</Button>
<Stack id="side" width="{$panel}" visible="{$details}">
  <Slider min="160" max="300" value="{$panel}"/>
  <Text>Ширина: {$side.width} px</Text>
</Stack>
```

Что видно выражению:

| Запись | Значение |
|---|---|
| `$имя` | переменная приложения: `<Variable name type value>` в `<Resources>` (`type` — `string`, `number`, `boolean`) или `app.setVariable` |
| `$id.свойство`, `$self.…`, `$parent.…` | свойство узла: `width`, `height` (после компоновки, логические пиксели), `text`, `checked`, `value` (число у NumberBox/Slider/ProgressBar, выбор у ComboBox/Tabs), `visible`, `enabled` |
| `модель/Item` | записи модели списка как XML: `count(files/Item)`, `files/Item[@done = 'true']` |
| `@поле`, `{поле}` | поле своей записи в шаблоне списка; `{title}` — то же, что `{@title}` |
| `$index` | номер записи в списке (с 0; вне списка — 0) |

- **Где можно.** Целиком в `visible`, `enabled`, `checked`, `value` и любом свойстве стиля (`width`, `opacity`,
  `background`, `color`…); вперемешку с текстом — в `text`, `placeholder`, `tooltip`, `source`, `accessibleName`,
  `dragData` и в тексте тегов. В `<Style>`, состояниях, ключевых кадрах и атрибутах `<Window>` выражений нет
  (их проверяет схема): стиль общий для многих узлов, а выражение принадлежит одному.
- **Язык — XPath 1.0** «Берёсты»: деление — `div`, остаток — `mod`, сравнение — `=`, `!=`, `<` (в XML — `&lt;`),
  строки — `contains`, `concat`, `substring`, `string-length`, числа — `round`, `floor`, `sum`. Вокруг минуса нужны
  пробелы: `$a.width - 10` (без пробела `width-10` — часть имени). Ошибка синтаксиса — `MarkupException` при загрузке
  со строкой и столбцом элемента.
- **Логические атрибуты.** Текст `"false"`, `"0"` и пустой — ложь; поле записи берётся по тексту
  (`checked="{done}"` при `done="false"` — не отмечен), а множество элементов — по наличию
  (`visible="{tasks/Item}"` — есть ли записи). Внутри выражения поля — строки: `@done = 'true'`. Переменная
  `type="boolean"` внутри выражения — настоящее логическое значение: `not($details)`.
- **Двусторонняя привязка.** Если выражение — просто `$имя` или поле записи, а атрибут меняет пользователь
  (`value` у Input/TextArea/NumberBox/Slider/ComboBox/Tabs, `checked` у CheckBox/Switch/RadioButton), правка пользователя
  записывается обратно: в переменную или в поле записи модели. Остальное, что зависит от того же источника,
  пересчитывается в том же кадре.
- **Пересчёт — только изменившегося.** Зависимости выражения собираются при загрузке; перед кадром движок сверяет
  их с прошлыми (строки и номера версий, без вычисления XPath) и вычисляет заново только те выражения, у которых
  что-то изменилось, а узел трогает, только если изменился результат. Выражения от размеров (`$side.width`)
  пересчитываются после компоновки в том же кадре; выражение от собственного размера может не сойтись —
  число проходов ограничено.
- **Преобразователи.** `{выражение ; имя}` пропускает значение через функцию приложения:

  ```cpp
  app.setConverter("bytes", {formatBytes, parseBytes});   // toView, toSource (пустой — только в одну сторону)
  ```

  ```xml
  <Text>Размер: {$size ; bytes}</Text>
  ```

- **Переменные из кода и разметки.** `app.setVariable("query", "abc")` сохраняет тип переменной (новая — строка),
  `setVariableNumber` и `setVariableBoolean` задают тип явно, `app.variable(name)` читает значение текстом.
  Встроенные команды `gran:setVariable:имя:значение` и `gran:toggleVariable:имя` меняют переменную без кода
  (кнопка, пункт меню, `<Command action>`). Перезагрузка разметки возвращает значения из `<Variable>`, как `<Data>`
  возвращает записи.
- Выражения пересчитываются перед каждым кадром; коду, которому значения нужны сразу после правки моделей
  и переменных, — `app.refreshBindings()`.
- Фигурные скобки как текст пишутся удвоенными: `{{` и `}}`.

## Компоненты

Компонент — свой элемент разметки из других элементов: `<w:Card title="Поиск">` вместо десятка строк Stack и Text.
Компоненты объявляются в файле-библиотеке, окно подключает её `<xi:include>` и пишет экземпляры в пространстве
имён библиотеки. Пример — `samples/components.xml` и библиотека `samples/components/widgets.xml`:

![Компоненты: карточки со слотами, поле, показатели](images/components.png)

```xml
<!-- samples/components/widgets.xml -->
<Library namespace="urn:gran:samples:widgets" xmlns:w="urn:gran:samples:widgets">
  <Style name="Title" fontSize="16" fontWeight="700"/>       <!-- стиль библиотеки: виден её компонентам -->
  <Component name="Card">
    <Param name="title" required="true"/>                    <!-- type="string" по умолчанию -->
    <Param name="subtitle"/>
    <Param name="accent" type="color" default="$accent"/>
    <Param name="compact" type="boolean" default="false"/>
    <Style name="Frame" orientation="horizontal" borderRadius="12" background="#ffffff"/>  <!-- только для Card -->
    <Stack id="frame" style="Frame">                         <!-- тело: ровно один корневой элемент -->
      <Box width="4" background="{$accent}"/>
      <Stack padding="14 16" spacing="8" grow="1">
        <Stack orientation="horizontal" spacing="8">
          <Text id="heading" style="Title" grow="1">{$title}</Text>
          <Slot name="actions"/>                             <!-- именованный слот -->
        </Stack>
        <Text visible="{not($compact)}">{$subtitle}</Text>
        <Slot>                                               <!-- безымянный слот -->
          <Text>Пока пусто</Text>                            <!-- запасное содержимое -->
        </Slot>
      </Stack>
    </Stack>
  </Component>
</Library>
```

```xml
<!-- samples/components.xml -->
<Window xmlns:xi="http://www.w3.org/2001/XInclude" xmlns:w="urn:gran:samples:widgets">
  <Resources>
    <Variable name="query"/>
    <xi:include href="components/widgets.xml"/>              <!-- в конце Resources, путь — от файла разметки -->
  </Resources>
  <Stack>
    <w:Card id="search" title="Поиск" subtitle="Поле пишет в $query" grow="1">
      <Button slot="actions" text="Сбросить" onClick="gran:setVariable:query:"/>
      <w:Field label="Название задачи" text="{$query}"/>     <!-- в безымянный слот -->
    </w:Card>
    <w:Card title="Без содержимого" accent="#d92d20"/>      <!-- покажет «Пока пусто» -->
  </Stack>
</Window>
```

- **Параметры** `<Param name type required default values>` — атрибуты экземпляра. Типы: `string` (по умолчанию),
  `number`, `boolean`, `color`, `paint`, `length`, `size`, `action`, `model` (имя модели для `items` и `selection`
  в теле: `items="{$rows}"`); `values="small large"` — перечисление для строки.
  `required="true"` — экземпляр обязан задать параметр, `default` — значение, если не задал.
- **Параметр в теле — `{$имя}`.** Атрибут целиком `{$title}` получает значение экземпляра как есть: литерал, `$токен`
  темы или его собственное выражение `{…}`. Внутри выражения `$title` становится значением XPath (строка в кавычках,
  число, `true()`/`false()` или выражение экземпляра в скобках), то же в тексте тегов: `<Text>Привет, {$title}</Text>`.
  Поэтому выражение экземпляра остаётся живой привязкой: `title="{$name}"` пересчитывается при смене `$name`,
  а `value="{$text}"` в теле вместе с `text="{$query}"` у экземпляра — двусторонняя связь поля с `$query`.
  Незаданный параметр без `default`: атрибут вида `{$имя}` пропадает целиком (действует стиль), в тексте —
  пустая строка, в выражении — `''`, `0` или `false()`. Параметр закрывает переменную окна с тем же именем.
- **Где параметр работает:** в атрибутах, принимающих выражения (свойства стиля, `visible`, `enabled`, `checked`,
  `value`, тексты), в отступах и радиусах (`padding="{$pad}"`) и в действиях (`onClick="{$onOpen}"`, тип `action`).
  В `style` и перечислениях (`orientation`, `align`) параметров нет — схема их не пропустит.
- **Атрибуты экземпляра.** Кроме параметров — `id`, `visible`, `enabled`, `slot` и компоновка (`width`, `height`,
  `margin`, `padding`, `grow`, `shrink`, `alignSelf`, `gridRow`…, `left`…, `zIndex`). Своего узла у экземпляра
  нет: корень тела получает эти атрибуты поверх своих и становится узлом экземпляра.
- **Слоты.** `<Slot/>` — безымянный, `<Slot name="x"/>` — именованный; дети слота — запасное содержимое.
  Дети экземпляра со `slot="x"` встают в слот `x`, остальные — в безымянный. Содержимое слота принадлежит тому,
  кто написал экземпляр: его выражения и id — из окна (или из тела внешнего компонента — так слот пересылают дальше:
  `<w:Card><Slot/></w:Card>` в теле другого компонента).
- **Стили.** `style="X"` в теле ищется в компоненте, затем в библиотеке, затем в окне; так же `basedOn`. Окну стили
  библиотеки не видны.
- **id в теле локальны.** Настоящий id узла — «id экземпляра.id»: `search.heading`, `$search.heading.text`,
  `app.find("search.heading")`. Ссылки внутри тела (`$heading.text`, `labeledBy`, `popup`) переписываются сами,
  группа RadioButton — своя у каждого экземпляра. id корня тела — id экземпляра. У экземпляра без id приставка —
  «Компонент-строка-столбец» (`Card-12-5.heading`).
- **Вложенные компоненты.** Тело может содержать экземпляры (той же и других подключённых библиотек), корень тела —
  тоже. Компонент, включающий сам себя, — ошибка.
- **Проверка схемой.** На каждую библиотеку загрузчик генерирует XSD (`targetNamespace` — namespace библиотеки):
  элемент на компонент, параметры — атрибуты с типами `gran-ui.xsd`, `required` — `use="required"`, содержимое —
  элементы интерфейса, если в теле есть слоты. Окно и библиотеки проверяются схемой «gran-ui.xsd + сгенерированные»
  при загрузке и при каждой живой правке: пропущенный обязательный параметр, лишний атрибут, `compact="maybe"`
  у логического — ошибки схемы с путём и строкой. Ошибки, которые видит построитель (нет слота, нет компонента,
  Slot вне компонента, рекурсия, занятое имя параметра), — из каталога сообщений, с позицией экземпляра и строкой
  внутри тела. Текст схемы — `app.componentSchema("urn:…")`: сохраните его рядом с `gran-ui.xsd`, и редактор XML
  подскажет параметры экземпляров.
- **Живой документ.** В DOM остаются экземпляры и `<xi:include>`: `saveMarkup` сохраняет их, а не развёртку.
  `app.setMarkupAttribute(*app.find("search"), "title", "Найти")` перестраивает развёртку с проверкой схемой;
  дети в слотах — настоящие элементы разметки и правятся как обычно; узлы тела только для чтения (правьте
  экземпляр или файл библиотеки). При `--watch` (`watchMarkup`) правка файла библиотеки тоже перезагружает окно.
- **XInclude** здесь — способ подключить библиотеку целиком: `<xi:include href="…"/>` только в `<Resources>`, корень
  файла — `<Library>`, без `xpointer` и `parse="text"`. Включение делает Gran, а не парсер, поэтому в DOM
  остаётся сам `<xi:include>`. Одна библиотека — одно пространство имён; объявлять компоненты прямо в окне нельзя.
- **Доступность.** Узлы развёртки — обычные узлы: диктор видит Stack, Text, Button тела и имена из `labeledBy`.

## Вкладки, радиокнопки, переключатели

**Радиокнопки** одной группы отмечаются по одной. Без `group` группа — соседние радиокнопки без имени; с `group`
— все радиокнопки окна с этим именем, где бы они ни стояли. Значение — `value` (без него — подпись), `onChange`
вызывается у кнопки, которую отметили. **Переключатель** `Switch` ведёт себя как `CheckBox`.

```xml
<RadioButton text="Светлая" value="light" checked="true" onChange="theme"/>
<RadioButton text="Тёмная" value="dark" onChange="theme"/>
<Switch text="Звук" checked="true" onChange="sound"/>
<ProgressBar id="progress" value="65" width="320"/>
```

**Полоса прогресса**: дорожка — фон стиля `ProgressBar`, заполнение — `accentColor`; высота и скругление — из
стиля. Значение из кода — `app.setValue(*app.find("progress"), 80)`.

**Вкладки**: страницы `Tab` с подписью `text`; движок сам строит над ними полосу заголовков (стили темы `TabBar`
и `TabHeader`, выбранный заголовок — в состоянии `Checked`). Видна только выбранная страница; `value` у `Tabs` —
значение выбранной (значение страницы — `value`, без него — `text`), без него выбрана первая.

```xml
<Tabs value="general" onChange="tabChanged">
  <Tab text="Общие" value="general"> … </Tab>
  <Tab text="Загрузка" value="download"> … </Tab>
</Tabs>
```

Клавиатура как в браузерах: Tab попадает только на отмеченную радиокнопку группы и на выбранную вкладку, стрелки
переносят выбор внутри группы (у вкладок — влево и вправо), пробел и Enter выбирают. Образец —
`gran_gallery samples/widgets.xml`.

## Всплывающие слои

```xml
<Button id="more" text="Файл ▾" onClick="more"/>
<Popup id="moreMenu">
  <MenuItem text="Открыть…" onClick="open"/>
  <MenuItem text="Экспорт" enabled="false"/>
</Popup>
```

```cpp
// В действии "more": показать меню под кнопкой
app.showPopup(*app.find("moreMenu"), button);
```

`Popup` вынут из потока компоновки и рисуется поверх всего. Он встаёт под якорем (над ним, если внизу не хватает
места), `showPopupAt` — у точки с отражением внутрь окна. Esc и щелчок мимо закрывают слой, стрелки ходят по
пунктам, Enter выбирает. Атрибут `tooltip` у любого элемента показывает подсказку через 0,6 с.

**Меню без кода.** Кнопка с `popup="id"` открывает свой слой сама: щелчком, Enter, пробелом и стрелкой вниз.
С клавиатуры фокус сразу встаёт на первый пункт (так же и у меню, которое открывает код в `onClick`).
Esc закрывает меню и возвращает фокус кнопке.

**Подменю** — `Popup` внутри `MenuItem`. Оно открывается сбоку от пункта (справа, а если там не хватает места —
слева), наведением мыши, стрелкой вправо или Enter; стрелка влево и Esc закрывают только его. Пункт с подменю
помечен стрелкой и сам команду не выполняет; выбор пункта в подменю закрывает всю цепочку.

```xml
<Button text="Файл ▾" popup="fileMenu"/>
<Popup id="fileMenu">
  <MenuItem text="Открыть…" onClick="open"/>
  <MenuItem text="Экспорт">
    <Popup>
      <MenuItem text="PDF" onClick="exportPdf"/>
      <MenuItem text="PNG" onClick="exportPng"/>
    </Popup>
  </MenuItem>
</Popup>
```

**Выпадающий список** `ComboBox` показывает подпись выбранного пункта (без выбора — `placeholder`). Выбор
другого пункта меняет значение и вызывает `onChange`; значение пункта — его `value`, а без него — текст.
Пункты пишутся прямо в теге или берутся из модели — так же, как [списки из данных](#списки-из-данных).
Открытый список не уже поля, фокус в нём стоит на выбранном пункте, выбранный пункт отмечен стилем `Checked`.

```xml
<ComboBox id="theme" value="light" onChange="themeChanged">
  <MenuItem value="light" text="Светлая"/>
  <MenuItem value="dark" text="Тёмная"/>
</ComboBox>
<ComboBox id="size" placeholder="Выберите…" items="sizes" onChange="sizeChanged">
  <ItemTemplate><MenuItem value="{key}" text="{name}"/></ItemTemplate>
</ComboBox>
```

```cpp
// В обработчике themeChanged: значение — combo.content.option, подпись — combo.content.text
app.selectOption(*app.find("size"), "m");   // выбрать из кода, onChange не вызывается
```

**Диалог** `Dialog` — модальный слой: встаёт по центру окна, окно под ним затемняется (свойство стиля `scrim`,
в теме — полупрозрачный тёмный), щелчки и колесо мимо диалога никуда не попадают, Tab и Shift+Tab ходят только
по его элементам. При открытии фокус встаёт на первый элемент диалога, при закрытии возвращается туда, где был.
Esc закрывает диалог, если не задано `closable="false"` (тогда закрыть его может только код). Меню и списки
внутри диалога работают как обычно и рисуются над ним.

```xml
<Button text="Удалить…" popup="confirm"/>
<Dialog id="confirm" closable="false">
  <Text fontWeight="700">Удалить файл?</Text>
  <Stack orientation="horizontal" spacing="8" justify="end">
    <Button text="Отмена" onClick="cancel"/>
    <Button text="Удалить" onClick="remove"/>
  </Stack>
</Dialog>
```

```cpp
app.showDialog(*app.find("confirm"));   // открыть из кода
app.hideDialog(*app.find("confirm"));   // закрыть (обычно в обработчике кнопки)
```

Слои рисуются в порядке дерева: вложенный слой (меню в диалоге, подменю) — над своим, поэтому диалог, который
открывается из другого диалога, удобно объявить внутри него. Пример всего вместе — `samples/dialogs.xml`
(`gran_gallery samples/dialogs.xml`).

## Каркас окна: меню, панели, строка состояния

**Строка меню** `MenuBar` — ряд пунктов `MenuItem`, у каждого — меню `Popup` (или команда, тогда пункт без меню).
Меню пункта строки открывается под ним; пока одно меню открыто, наведение на соседний пункт переключает меню.
Щелчок по пункту строки фокус не забирает: команды меню «Правка» работают с полем, где стоял курсор.

```xml
<MenuBar>
  <MenuItem text="_Файл">
    <Popup>
      <MenuItem command="newDoc"/>                    <!-- <Command id="newDoc" text="_Новый" key="Mod+N" …/> -->
      <MenuItem text="_Открыть…" onClick="open"/>
      <MenuItem text="_Экспорт">
        <Popup><MenuItem text="_PDF" onClick="exportPdf"/></Popup>
      </MenuItem>
    </Popup>
  </MenuItem>
  <MenuItem text="_Правка">…</MenuItem>
</MenuBar>
```

**Буква доступа.** Знак `_` перед буквой подписи (`text` пункта или `text` команды) делает её буквой доступа,
`__` — сам знак `_`. Действует только в меню и строке меню: у пунктов `ComboBox` подчёркивание остаётся текстом.
Буква подчёркнута, пока зажат Alt или меню открыто с клавиатуры (как в Windows).

**Клавиатура.**

| Клавиши | Что делают |
|---|---|
| Alt (нажать и отпустить), F10 | фокус на первый пункт строки меню; ещё раз — назад, туда, где был фокус |
| ← / → в строке | соседний пункт по кругу; в открытом меню — меню соседнего пункта |
| ↓, Enter, пробел в строке | открыть меню пункта (фокус на первый пункт меню) |
| Alt+буква | сразу открыть меню пункта строки с этой буквой (в поле ввода буква не печатается) |
| буква в открытом меню | выбрать пункт с этой буквой (пункт с подменю — открыть его) |
| Esc | закрыть меню, затем выйти из строки |

AltGr (правый Alt в европейских раскладках) и Shift+Alt (смена раскладки) строку меню не открывают. В Windows
Alt+буква больше не даёт звукового сигнала ошибки: движок сам обрабатывает меню окна с клавиатуры (Alt+пробел
по-прежнему открывает системное меню окна).

**Состояние `Open`.** Пока меню открыто, у его пункта-владельца — пункта строки меню или пункта с подменю —
стоит состояние `Open` (так же у `ComboBox` с открытым списком). В теме пункт строки берёт стиль `MenuBarItem`,
сама строка — `MenuBar`.

Доступность: строка — элемент UI Automation типа MenuBar, у пунктов — свойство AccessKey («Alt+Ф» в строке,
«О» в меню), у пунктов с подменю — шаблон ExpandCollapse.

**Панель инструментов** `ToolBar` — ряд плоских кнопок (обычно `Button command="…"` со значком `Icon` или подписью
команды), разделителей `Separator` и групп `ToolGroup`. Кнопки панели берут стиль темы `ToolBarButton` и, как
все кнопки команд, не забирают фокус у поля ввода. Когда места не хватает, хвост панели уходит в меню кнопки
«ещё» (её строит движок, стрелка вниз в конце панели): пункты меню выполняют те же команды и `onClick`, подпись —
текст кнопки, а у кнопки-значка — её `tooltip` или `accessibleName`. Группа уходит в меню целиком. Режим ребёнка —
атрибут `overflowMode`: `asNeeded` (по умолчанию), `always` (всегда в меню), `never` (всегда в панели).

```xml
<ToolBar>
  <Button command="saveDoc" tooltip="Сохранить"><Icon source="icons/save.svg"/></Button>
  <Separator/>
  <ToolGroup>
    <Button command="undo"/>
    <Button command="redo"/>
  </ToolGroup>
  <Button text="Справка" onClick="help" overflowMode="always"/>
</ToolBar>
```

`Separator` годится и в меню `Popup` — там он горизонтальный. Доступность: панель — элемент UI Automation типа
ToolBar, разделитель — Separator, кнопка «ещё» — Button с именем «Ещё» из каталога сообщений.

**Строка состояния** `StatusBar` — ряд секций `StatusSection` (ширина — `width` или `grow`) с любым содержимым,
обычно текстом с [привязками](#выражения-привязки); между секциями удобно ставить `Separator`. `sizeGrip="true"`
добавляет в конец ручку размера окна (точки в правом нижнем углу): её можно тянуть, как угол окна.

```xml
<StatusBar sizeGrip="true">
  <StatusSection grow="1"><Text text="{$status}"/></StatusSection>
  <Separator/>
  <StatusSection><Text text="Строка {$line}, столбец {$column}"/></StatusSection>
</StatusBar>
```

Секция строки состояния для дикторов — текст (имя — тексты её потомков) и «вежливая» живая область UI Automation:
когда её текст меняется (привязкой или кодом), диктор прочтёт новый текст, не перенося фокус. При загрузке окна
ничего не объявляется. Строка — элемент типа StatusBar.

**Разделитель** `Splitter` — две панели и перетаскиваемая ручка между ними (её строит движок). `orientation="horizontal"`
(по умолчанию) ставит панели рядом, `vertical` — одну над другой. `position` — длина панели в пикселях или процентах
места (`"240"`, `"30%"`); `fixed="second"` — `position` задаёт вторую панель, и при изменении размера окна держится
её длина. `minFirst` и `minSecond` — пределы. `collapse="first"` (или `second`) разрешает сворачивать панель двойным
щелчком по ручке или Enter, `collapsed` — свёрнута ли она сейчас.

```xml
<Splitter id="split" position="220" minFirst="120" minSecond="240" collapse="first"
          persist="position collapsed" onChange="splitChanged">
  <Stack>…панель…</Stack>
  <TextArea/>
</Splitter>
```

Ручка принимает фокус (Tab): стрелки двигают её на 10 пикселей (с Shift — на 50), Home и End — к пределам.
Курсор над ручкой — двусторонняя стрелка. `onChange` вызывается после перетаскивания (один раз, при отпускании),
шага клавишей и сворачивания. `persist="position collapsed"` сохраняет положение и свёрнутость между запусками
(нужен `layout` у окна и `id` у разделителя). Для дикторов ручка — элемент типа Thumb с шаблоном RangeValue:
число — длина первой панели, пределы — `minFirst` и место минус `minSecond`.

**Вкладки документов** — те же `Tabs` с атрибутами редактора. `closable="true"` рисует на заголовках крестик: щелчок
по нему, средняя кнопка мыши и Ctrl+W (Ctrl+F4), когда фокус внутри вкладок, вызывают `onClose` со страницей `Tab`.
Закрывает вкладку сама программа — например, спросив о несохранённом, — вызовом `app.remove(страница)` (или
командой `gran:remove`): заголовок уходит вместе со страницей, выбор переходит на последнюю оставшуюся.
`reorderable="true"` разрешает переставлять заголовки мышью, по отпусканию — `onReorder` со сдвинутой страницей
(порядок меняется в живом дереве, а не в файле разметки). `overflowMenu="true"` уводит не поместившиеся заголовки
в меню кнопки в конце полосы. Ctrl+Tab и Ctrl+Shift+Tab переключают вкладки по кругу.

```xml
<Tabs id="docs" closable="true" reorderable="true" overflowMenu="true" onClose="closeTab" onReorder="tabMoved">
  <Tab text="Документ 1.txt"><TextArea/></Tab>
  <Tab text="Заметки.md"><TextArea/></Tab>
</Tabs>
<!-- Вкладки из модели: страница на каждую запись -->
<Tabs items="openFiles" closable="true" onClose="closeFile">
  <ItemTemplate><Tab text="{name}" value="{path}"><TextArea text="{body}"/></Tab></ItemTemplate>
</Tabs>
```

```cpp
app.onAction("closeTab", CloseTab{&app});   // void(ui::Node& страница): app.remove(страница)
```

У вкладок из модели закрытие — удаление записи из модели: страница и её заголовок уходят сами.

**Закрепляемые панели** `DockHost` — панели `DockPanel` по краям вокруг одного содержимого центра (обычно вкладки
документов). Края: `dock="left|right|top|bottom"`, верхний и нижний — во всю ширину. Панели одного края — вкладки с
полосой заголовков: щелчок по заголовку выбирает панель, крестик скрывает её. Заголовок можно перетащить к другому
краю хоста — край подсвечивается, по отпусканию панель переходит туда. Ручка между краем и центром меняет длину края;
начальная длина — `size` первой панели края.

```xml
<DockHost id="dock" onChange="layoutChanged">
  <Tabs>…документы…</Tabs>
  <DockPanel id="props" title="Свойства" dock="right" size="220">…</DockPanel>
  <DockPanel id="output" title="Вывод" dock="bottom" size="140">…</DockPanel>
  <DockPanel id="problems" title="Ошибки" dock="bottom" hidden="true">…</DockPanel>
</DockHost>
<MenuItem text="_Ошибки" onClick="gran:dockToggle:problems"/>   <!-- меню «Вид» -->
```

Встроенные действия: `gran:dockShow:id`, `gran:dockHide:id`, `gran:dockToggle:id` (панель) и `gran:dockReset:id`
(хост: раскладка из разметки). Из кода — `app.showDockPanel(панель, true)`, из обёрток и Си — та же команда
(`app.command("dockShow", "props")`). Раскладка — край, выбранная панель, скрытость и длины краёв — сохраняется в
настройках окна сама (нужен `layout` у окна и `id` у хоста и панелей); при следующем запуске панели встают на свои места,
новые панели — на места из разметки, а сохранённые записи панелей, которых больше нет, пропускаются. `onChange` хоста
вызывается после каждой смены раскладки. Для дикторов панель — Pane с именем-заголовком, заголовок — кнопка.

**Отрыв панели в окно.** Заголовок, брошенный в середину хоста или за его пределы, отрывает панель в окно-инструмент
над главным окном (из кода — `app.floatDockPanel(панель)`). В окно переносятся те же узлы, а не копия: текст полей,
прокрутка и выделение сохраняются, привязки `{$…}` и команды главного окна продолжают работать. Закрытие окна
(крестик, Alt+F4) или `gran:dockShow` возвращает содержимое на прежний край, панель становится там выбранной.
Оторванность между запусками не сохраняется: после перезапуска панель на своём крае.

Пример всего каркаса — `samples/editor_frame.xml` (`gran_gallery samples/editor_frame.xml`).

## Встроенный браузер: WebView

Грань UI сама браузер не содержит и для интерфейса его не использует: окно, текст, поля и списки рисует
движок. Если программе нужна веб-страница (справка, отчёт, вход через сайт, готовый веб-виджет), её показывает
элемент `<WebView>` — **гибрид**: всё окно рисует движок, а внутри прямоугольника `<WebView>` страницу
показывает браузер системы.

```xml
<WebView id="page" source="https://example.org" height="320" onMessage="fromPage"/>
<WebView id="help" source="help/index.html" grow="1"/>          <!-- файл рядом с разметкой -->
<WebView id="card" height="200"><![CDATA[<h2>HTML прямо в разметке</h2>]]></WebView>
```

```cpp
app.onWebMessage("fromPage", FromPage{&app});   // void(ui::Node& webView, const std::string& text)
app.postWebMessage(*app.find("page"), R"({"theme":"dark"})");
app.navigate(*app.find("help"), "help/faq.html");
```

В странице:

```js
window.chrome.webview.postMessage("ready");                            // → обработчик onMessage
window.chrome.webview.addEventListener("message", e => show(e.data));  // ← postWebMessage
```

Как это устроено:

- **Ленивое создание.** Браузер создаётся, только когда `<WebView>` впервые появляется на экране. Окно без
  видимых `WebView` не тратит на браузер ни памяти, ни времени запуска.
- **Отдельный процесс.** Страница живёт в процессах браузера системы, не в процессе программы; её сбой
  не роняет интерфейс.
- **Только строки.** Мост — сообщения-строки в обе стороны (формат, например JSON, выбирает программа).
  Объекты C++ в скрипт страницы не передаются; инструменты разработчика (F12) включены только
  с `AppOptions::debugLayer`.
- **Размер — из стиля.** У страницы нет собственного размера: задайте `width`/`height` или `grow`.
  Рамка и отступы элемента видны вокруг страницы; часть, ушедшая за край `Scroll` или `overflow="hidden"`,
  обрезается.
- **Ограничения.** Страница лежит поверх нарисованного движком: всплывающий слой (`Popup`, подсказка)
  над `WebView` окажется под страницей, а `borderRadius`, `opacity` и `transform` к самой странице
  не применяются. Их снимет режим композиции через DirectComposition — следующий шаг.

**Платформы и сборка.** Windows — WebView2 (Edge, Chromium); macOS (WKWebView) и Linux (WebKitGTK) — в планах.
Поддержка включается при сборке: `make WEBVIEW2_SDK=<пакет>/build/native` или
`cmake -DGRAN_WEBVIEW2_SDK=<пакет>/build/native` (пакет NuGet `Microsoft.Web.WebView2`). Без этого параметра
движок собирается как раньше, а `<WebView>` показывает дочерние элементы.

Программе с `WebView` нужны две вещи: `WebView2Loader.dll` рядом с exe (сборка кладёт её рядом с программами;
ищется только в каталоге программы и в System32) и среда WebView2 Runtime (в Windows 11 уже есть, в Windows 10
ставится отдельно). При запуске логическая переменная `$webViewAvailable` получает результат проверки среды и загрузчика.
В headless она равна `false`. Браузер создаётся при первом показе элемента. Если создать его не удалось,
этот элемент показывает дочернюю разметку, а значение переменной сохраняется.
Например, `<WebView source="help.html"><Text>Справка доступна в help.html</Text></WebView>`.
Прямой текст и CDATA задают HTML, дочерние элементы образуют запасной интерфейс. Данные браузера (кэш, cookies) хранятся в
`%LOCALAPPDATA%\GranUI\<имя программы>\WebView2`. Пример — `samples/web_view.xml`.

## Доступность

Окно отдаёт дерево элементов экранным дикторам (Экранный диктор, NVDA, JAWS) и средствам автотестов через
Microsoft UI Automation. Роль элемента берётся из его вида, имя — по порядку:

1. `accessibleName="…"` — явное имя (как `aria-label`);
2. `labeledBy="id"` — текст другого элемента, например подписи рядом с полем (как `aria-labelledby`; схема
   проверяет, что такой `id` есть);
3. свой текст; у `Input`, `TextArea` и `ComboBox` — `placeholder` (текст поля — его значение); у кнопки без
   текста — тексты детей;
4. `tooltip`.

```xml
<Text id="volumeLabel" text="Громкость"/>
<Slider labeledBy="volumeLabel" min="0" max="100"/>
<Input accessibleName="Поиск по контактам" placeholder="Найти…"/>
```

Шаблоны управления — то, что клиент может сделать с элементом сам:

| Элемент | Шаблон UI Automation | Что делает клиент |
|---|---|---|
| `Button`, `MenuItem`, любой элемент с `onClick` | Invoke | нажать (как щелчок: onClick, меню, выбор пункта) |
| `MenuItem` с подменю | ExpandCollapse | раскрыть и свернуть подменю, узнать, открыто ли оно |
| `CheckBox`, `Switch` | Toggle | переключить (отметка и onChange) |
| `RadioButton`, заголовок вкладки | SelectionItem | выбрать (соседи по группе снимаются, onChange) |
| `Input`, `TextArea`, `ComboBox` | Value | прочитать текст; у поля — заменить (как «выделить всё и вставить», с `maxLength` и onChange) |
| `NumberBox` | RangeValue | Диктор получает подтверждённое число, границы и шаг. Запись из UI Automation учитывает режим только для чтения. |
| `RangeSlider` | RangeValue | Диктор получает имя активной границы. Стрелки меняют нижнюю границу, Shift со стрелкой — верхнюю. |
| `Slider`, `ProgressBar` | RangeValue | прочитать число, минимум, максимум и шаг; у ползунка — задать (с шагом и onChange) |
| `DataGrid` | Grid, Table, Selection | число строк (все записи источника) и столбцов, ячейка по строке и столбцу, заголовки столбцов, выделенные строки, можно ли выделить несколько |
| строка `DataGrid`, строка `TreeView` | SelectionItem, ExpandCollapse (у дерева) | выбрать (как щелчок), добавить к выделению и снять (как Ctrl+щелчок), раскрыть и свернуть ветку |
| ячейка `DataGrid` | GridItem, TableItem | номер строки и столбца, своя таблица, заголовок столбца; ячейка столбца-дерева ещё раскрывает ветку |
| `TreeView` | Selection | выделенные строки, можно ли выделить несколько |

Поле `readOnly`, `ComboBox` и `ProgressBar` отвечают «только чтение». Действия клиента выполняются в цикле
приложения теми же функциями, что ввод человека: отключённый элемент (`enabled="false"`, в том числе через
предка) и элементы под открытым диалогом не нажимаются. Клиент может перевести фокус на элемент, который
принимает его с Tab. Изменения отметки, текста и числа у элемента в фокусе сообщаются дикторам событиями —
они читают новое значение сразу. Пароль не раскрывается: значение поля `password="true"` пустое.

**Таблицы и деревья** (пункт 2.2.6). `DataGrid` — элемент типа DataGrid: строка заголовков (Header, заголовки
столбцов — HeaderItem, сортируемый нажимается Invoke), строки — DataItem, ячейки — DataItem с шаблонами GridItem и
TableItem; своя прокрутка таблицы и строка фильтров дикторам не показываются (поля фильтров названы заголовками
столбцов). `TreeView` — Tree, строки — TreeItem с уровнем вложенности (свойство Level, с 1); кнопка раскрытия
не отдельный элемент — раскрывает сама строка. Строка без детей — «лист» (ExpandCollapse LeafNode), раскрыть её
нельзя. Строка таблицы сообщает своё место среди всех записей («строка 5 из 1000»: PositionInSet и SizeOfSet).

Фокус ввода остаётся у списка строк (клавиши идут ему), а дикторам фокус — текущая строка дерева или текущая ячейка
таблицы: когда стрелки двигают текущую запись или столбец, диктор читает новую строку (ячейку) с заголовком столбца.
Раскрытие и выделение текущей строки сообщаются событиями. Виртуальная таблица строит копии строк только около
видимой области: Grid отдаёт число всех записей, а ячейку записи вне этой области — пустым ответом (не ошибкой);
выделенные строки (Selection) — среди построенных. Действия клиента идут теми же путями, что мышь: выбор — как
щелчок по строке, добавление и снятие — как Ctrl+щелчок, раскрытие — как кнопка раскрытия.

Поток окна входит в однопоточный апартамент COM (как и для `WebView`): так UI Automation вызывает провайдер
в потоке окна, через его очередь сообщений, и дерево не читается параллельно с изменениями. Если программа
до создания окна перевела поток в многопоточный апартамент, дерево доступности окну не отдаётся.

## Платформа: окна, файлы, иконки

Образец всего раздела — `samples/platform.xml` (`gran_gallery samples/platform.xml`).

**Несколько окон.** Первое загруженное окно (`loadFile`) — главное, его закрытие завершает `run()`. Ещё одно окно —
`openWindow("окно.xml")`: у него своя тема, стили, данные и дерево, а действия (`onAction`), модели списков, таймеры
и задачи — общие. Метод возвращает корень содержимого окна; окно появляется на ближайшем проходе цикла.
`closeWindow(узел)` закрывает окно, которому принадлежит узел (после текущего прохода событий). `find(id)` ищет
во всех окнах, начиная с главного.

```xml
<Window title="Настройки" width="380" height="200" onClose="settingsClosing">…</Window>
```

`onClose` — действие на попытку закрыть окно (крестик, Alt+F4). Если оно задано, окно не закрывается само: решает
обработчик — `app.closeWindow(узел)` или ничего (например, сначала спросить о несохранённом). Без зарегистрированного
обработчика окно закрывается как обычно.

**Диалоги файлов.** Системные диалоги Windows, модальные над окном узла `owner` (по умолчанию — над главным).
На Linux диалог показывает системная программа `zenity` (GTK) или `kdialog` (KDE, Fly): движок запускает её
отдельным процессом, новых библиотек не нужно; если нет ни одной — исключение `PLATFORM` с подсказкой.
Пока диалог открыт, окно Linux не перерисовывается.
Пустой результат — пользователь отказался.

```cpp
gran::FileDialogOptions options;
options.title = "Открыть картинку";
options.filters = {{"Картинки", "*.png;*.jpg"}, {"Все файлы", "*.*"}};
std::vector<std::string> files = app.openFileDialog(options, true, &node);   // несколько файлов
std::string target = app.saveFileDialog(options);                           // спросит о замене файла
std::string folder = app.folderDialog(options);
```

Поля параметров: `title`, `folder` (начальная папка), `fileName` (предлагаемое имя), `filters`, `defaultExtension`
(без точки; добавляется при сохранении, если пользователь его не написал). Пути — в UTF-8.

**Перетаскивание файлов.** Атрибут `onDrop="имя"` делает элемент зоной сброса. Пока над ней несут файлы, у неё
состояние `DropTarget` (подсветка в стиле), над остальным окном курсор показывает «нельзя». Файлы принимаются
из Проводника Windows и из файловых менеджеров Linux (протокол XDND: Nautilus, Dolphin, Fly и другие): приходят
только локальные файлы (`file://`), пути в UTF-8; адреса сети и корзины (`smb:`, `trash:`) пропускаются.

```xml
<Box onDrop="filesDropped" borderWidth="2" borderColor="#c3c8d2" transition="background 0.15s">
  <DropTarget borderColor="#2f6fed" background="#eaf1ff"/>
  <Text>Перетащите сюда файлы</Text>
</Box>
```

```cpp
app.onFileDrop("filesDropped", DropHandler{&app});   // void(ui::Node& зона, const std::vector<std::string>& пути)
```

**Иконки.** `<Icon>` рисует векторную фигуру цветом `color` (как текст, с переходами и анимациями цвета). Размер
по умолчанию — размер `viewBox`; `width`/`height` растягивают иконку, растр строится под итоговый размер
в пикселях устройства, поэтому иконка резкая при любом масштабе и DPI.

```xml
<Icon data="M11 5h2v6h6v2h-6v6h-2v-6H5v-2h6z" color="$accent"/>      <!-- viewBox по умолчанию 0 0 24 24 -->
<Icon data="M12 2a10 10 0 1 0 0 20a10 10 0 1 0 0-20zM12 6a6 6 0 1 0 0 12a6 6 0 1 0 0-12z" fillRule="evenodd"/>
<Icon source="icons/folder.svg" width="32" height="32"/>
```

- `data` — путь SVG: все команды (`M L H V C S Q T A Z`, в обоих регистрах), неверный путь — ошибка загрузки
  разметки с позицией. `viewBox` и `fillRule` (`nonzero` или `evenodd`) — только вместе с `data`.
- `source` — файл `.svg`: учитываются `viewBox` (или `width`/`height`) и залитые `<path>`, `<rect>` (со скруглением),
  `<circle>`, `<ellipse>`, `<polygon>`, `<polyline>` внутри любых `<g>`, `fill="none"` пропускается. Обводки,
  `transform` и стили CSS не поддерживаются — для иконок с обводкой (Lucide, Feather) нужен вариант с заливкой.
- Испорченный или недоступный файл, как у `Image`, не останавливает окно: иконка просто не рисуется.

**JPEG.** `Image` понимает PNG и JPEG (формат — по содержимому файла, а не по расширению): последовательный
и прогрессивный JPEG, серый и цветной, любая субдискретизация цветности. CMYK, 12 бит и арифметическое кодирование
не поддерживаются.

## Окна и программа

Образец раздела — `samples/program.xml` (`gran_gallery samples/program.xml`).

**Окна-владельцы.** `openWindow(путь, параметры)` с `WindowOptions::owner` (любой узел окна-владельца) открывает
подчинённое окно: оно всегда над владельцем, сворачивается вместе с ним, у него нет своей кнопки в панели задач.
Закрытие владельца сначала закрывает подчинённые окна.

**Модальные окна.** `modal = true` (только вместе с владельцем) выключает владельца и всю цепочку его владельцев,
пока окно открыто: щелчок по ним поднимает модальное окно, их крестик не действует. Модальность асинхронная:
`openWindow` возвращается сразу, вложенного цикла событий нет (задачи, таймеры и перерисовка остальных окон идут
как обычно), а результат приходит в `onClosed` после закрытия окна.

```cpp
gran::WindowOptions options;
options.owner = &node;                       // узел нажатой кнопки — владелец его окно
options.modal = true;
options.onClosed = SaveAnswer{&app};         // void(const std::string& результат), в потоке интерфейса
app.openWindow("ask_save.xml", options);
```

Результат задаёт `closeWindow(узел, "ok")` или действие `gran:close:результат` прямо в разметке — кнопкам «ОК» и
«Отмена» код не нужен. Крестик и закрытие вместе с владельцем дают пустой результат; обычное `gran:close` по-прежнему
идёт через `onClose`, а `gran:close:результат` закрывает окно сразу. `onClosed` вызывается, когда окна уже нет,
и из него можно открыть следующее окно.

```xml
<Window title="Подтверждение" width="380" height="190" kind="dialog" resizable="false">
  <Resources>
    <Command id="accept" text="ОК" key="Enter" action="gran:close:ok"/>
    <Command id="reject" text="Отмена" key="Escape" action="gran:close:cancel"/>
  </Resources>
  <Stack padding="20" spacing="16">
    <Text>Сохранить изменения?</Text>
    <Stack orientation="horizontal" spacing="10" justify="end">
      <Button command="reject"/>
      <Button command="accept"/>
    </Stack>
  </Stack>
</Window>
```

| Атрибут `<Window>` | Значения |
|---|---|
| `kind` | `normal` (по умолчанию); `dialog` — без кнопок свёртки и развёртки и значка в заголовке; `tool` — узкий заголовок (Windows), тип UTILITY (X11) |
| `position` | `default` — место выбирает ОС (у окна с владельцем — по центру владельца); `center` — по центру монитора; `centerOwner` — по центру владельца |

На Windows владелец — окно-хозяин Win32 (`hWndParent`), модальность — `EnableWindow`. На Linux (X11) окно получает
`WM_TRANSIENT_FOR`, тип `_NET_WM_WINDOW_TYPE_DIALOG` и состояния `_NET_WM_STATE_MODAL`, `_NET_WM_STATE_SKIP_TASKBAR`;
ввод заблокированного окна отбрасывает сам движок, а щелчок по нему активирует модальное окно (`_NET_ACTIVE_WINDOW`).

`<Dialog>` (раздел «Всплывающие слои») — другое: это слой внутри окна, а не отдельное окно ОС.

**Фоновые задачи.** `runTask(работа, итог, прогресс)` выполняет работу в пуле потоков, а итог и прогресс доставляет
в поток интерфейса — их обработчики меняют дерево как обычные действия, без замков. Работа дерева не трогает.
Потоков по умолчанию — на одно меньше, чем ядер (от 1 до 8; `AppOptions::taskThreads`), создаются они при первой задаче.

```cpp
struct LoadReport                       // работа: поток пула
{
    std::string path;
    void operator()(gran::TaskContext& task) const
    {
        Report report;
        for (std::size_t line = 0; line < total && !task.cancelled(); ++line)
        {
            report.add(readLine(path, line));
            task.progress(double(line + 1) / total, "Строк: " + std::to_string(line + 1));
        }
        task.setResult(report);              // любое копируемое значение (std::any)
    }
};

struct ShowReport                       // итог: поток интерфейса
{
    gran::Application* app;
    void operator()(gran::TaskOutcome& outcome) const
    {
        if (outcome.status == gran::TaskStatus::DONE)
            show(*app, std::any_cast<Report&>(outcome.result));
        else if (outcome.status == gran::TaskStatus::FAILED)
            showError(*app, outcome.error);  // исключение работы → FAILED с текстом
    }
};

gran::TaskId id = app.runTask(LoadReport{path}, ShowReport{&app}, ShowProgress{&app});
app.cancelTask(id);                     // итог придёт с CANCELLED
```

- Исключение в работе не роняет программу: итог `FAILED`, текст — в `outcome.error`.
- Прогресс сливается: тысяча вызовов `progress` за кадр дают один вызов обработчика с последним значением;
  после итога прогресс не приходит.
- `cancelTask` только просит: работа сама проверяет `cancelled()` и заканчивается; итог приходит с `CANCELLED`
  (результат отбрасывается), задача из очереди не начинается вовсе.
- При выходе из программы задачи отменяются, и приложение ждёт потоки пула; недоставленные итоги пропадают.
- `post(задача)` по-прежнему годится для своих потоков (сеть, устройство); `activeTasks()` — число незавершённых задач.

**Журнал и отчёт о сбое.** У оконной программы stderr не виден, поэтому движок ведёт журнал в файл — достаточно
дать программе имя:

```cpp
gran::AppOptions options;
options.appName = "Склад";                 // журнал и отчёты о сбое включаются по имени
gran::Application app(options);
if (!app.previousCrash().empty())          // отчёт прошлого запуска (один раз)
    offerToSend(app.previousCrash());
gran::log::write(gran::log::Level::INFO, "orders", "загружено заказов: 120");
```

- Файл — `%LOCALAPPDATA%\<программа>\logs\<программа>.log` (Windows) или `~/.local/state/<программа>/logs/` (Linux,
  `$XDG_STATE_HOME`); свой каталог — `AppOptions::logDirectory`. Больше 1 МБ — файл переименовывается в `.1.log`,
  хранится 5 файлов. Строка: `время | уровень | поток | категория | текст`; уровни `SEVERE`, `WARNING`, `INFO`, `VERBOSE`.
- Движок сам пишет: запуск (версия ОС), видеокарту, API и драйвер, потерю устройства GPU, сообщения отладочного слоя,
  ошибки разметки, неизвестные команды, недоступный WebView. Ошибки и предупреждения дублируются в stderr.
- Отчёт о сбое (`crashReports = true` по умолчанию) — в каталог `crashes` рядом с журналом. Windows: необработанное
  исключение, `std::terminate`, `abort`, неверный параметр CRT → минидамп `.dmp` (открывается в Visual Studio и WinDbg)
  и текст `.txt`: код исключения, текст непойманного исключения, стек «модуль+смещение», последние записи журнала.
  Linux: `SIGSEGV`, `SIGBUS`, `SIGILL`, `SIGFPE`, `SIGABRT` → `.txt` (сигнал, адрес, регистры, backtrace, копия
  `/proc/self/maps` для `addr2line`, хвост журнала) и `.stack` (64 КБ стека); затем процесс завершается так же,
  как без обработчика (код выхода, core dump).
- `make test-crash` проверяет отчёты: программа падает тремя способами и проверяет свои файлы.

**Ресурсы внутри программы.** Разметку, картинки, иконки, шрифты и файлы данных можно встроить в exe — программа
поставляется одним файлом, а разметка не лежит рядом открытым текстом. Манифест (`schemas/gran-resources.xsd`):

```xml
<Bundle name="store">
  <File path="ui/main.xml" alias="ui/main.xml"/>
  <Folder path="assets" alias="assets" include="*.png *.svg *.ttf"/>
</Bundle>
```

`gran_rcc resources.xml resources.cpp [--depfile resources.d] [--blob store.bin]` превращает его в `.cpp` с функцией
`granResources_store()`; программа подключает пакет до загрузки разметки и открывает файлы по путям `res:/`:

```cpp
const gran::res::Bundle& granResources_store();   // из сгенерированного resources.cpp

gran::res::mount(granResources_store());
app.loadFile("res:/ui/main.xml");                 // относительные пути внутри тоже идут в res:/
```

- `res:/` понимают `loadFile`, `openWindow`, `xi:include` библиотек компонентов, `<Image>`, `<Icon source>`, `<Font>`,
  источники `<Data source>` (JSON и XML). Шрифты читаются прямо из памяти программы, без копии. `<WebView source>`
  по-прежнему требует файл или адрес.
- `path` — относительно манифеста; `alias` — путь внутри `res:/` (латиница, цифры, `_ . / -`, без `..`), по умолчанию
  равен `path`. `<Folder>` берёт файлы по шаблонам `include` (`*` и `?`, через пробел), с подпапками (`recursive="false"`
  — без них). Повтор пути — ошибка `gran_rcc`.
- Make: в `examples/<имя>/resources.xml` пакет собирается и встраивается в пример автоматически (файл `.d` пересобирает
  его при правке любого встроенного файла). CMake: `gran_add_resources(цель resources.xml)`.
- Обёртки языков подключают пакет одним блоком: `gran_rcc … --blob store.bin`, затем `mount_resources("store.bin")`.
- Пример: `gran_gallery res:/samples/program.xml` — пример раздела без файлов рядом с программой.

**Предкомпиляция окна.** Выполните `gran_compile window.xml window.granc` при сборке приложения.
Компилятор проверяет XML, схему и построение окна. В приложении вызовите `app.loadFile("window.granc")`
или `app.openWindow("window.granc")`. Исходный XML при запуске не требуется. Библиотеки компонентов,
шрифты и изображения разместите по прежним относительным путям от файла `.granc`.
Файл также можно включить в пакет ресурсов и открыть через `res:/`. Для сохранения правок
вызовите `saveMarkupFile("edited.xml")` и пересоберите артефакт.

Формат предназначен для доверенных результатов сборки. Загрузчик проверяет версию, отпечаток схемы,
структуру записей и CRC32, восстанавливает DOM и строит окно без разбора исходного XML и повторной
проверки встроенной XSD. Внешние библиотеки компонентов загружаются и проверяются совместно с окном
при запуске. После изменения схемы или версии формата пересоберите артефакт. Для входных файлов
от пользователей используйте XML с обычной проверкой схемы.

**Настройки и раскладка окон.** Файл настроек — XML со своей схемой (`schemas/gran-settings.xsd`):
`%APPDATA%\<программа>\settings.xml` (Windows) или `~/.config/<программа>/settings.xml` (Linux, `$XDG_CONFIG_HOME`);
свой путь — `AppOptions::settingsFile`. Загружается в конструкторе по `appName`, сохраняется в конце `run()`.

```xml
<Window title="Склад" layout="main">                          <!-- место, размер, развёрнутость -->
  <Resources>
    <Variable name="sideWidth" type="number" value="240" persist="true"/>
  </Resources>
  <Stack orientation="horizontal">
    <Stack width="{$sideWidth}">…</Stack>
    <Box id="details" width="300" persist="width visible"/>   <!-- атрибуты узла по id -->
  </Stack>
</Window>
```

- `layout` у `<Window>` — имя записи в настройках: при следующем открытии окно встаёт на прежнее место того же размера
  (и развёрнутым, если было); место вне всех мониторов не применяется.
- `persist="имена"` у элемента с `id` — эти атрибуты живой разметки сохраняются и возвращаются (так же их будут хранить
  панели и разделители этапа 2.1). `persist="true"` у `<Variable>` — значение переменной выражений.
- Свои значения программы — `app.settings()`: `getString/getNumber/getBool/getList` с запасным значением,
  `setString/setNumber/setBool/setList`, `remove`, `save()` (сохранить сейчас).
- Запись атомарная (временный файл и переименование). Испорченный файл переименовывается в `.bad`, в журнал идёт
  предупреждение, программа стартует со значениями по умолчанию.

```cpp
gran::settings::Settings& settings = app.settings();
std::vector<std::string> recent = settings.getList("recentFiles");
settings.setNumber("zoom", 1.25);
```

## Ошибки и язык сообщений

Полный [справочник C++ API](api.md) описывает время жизни узлов, потоки, выбор D3D11/D3D12 и перезагрузку
разметки. Для автоматического обновления XML: `gran_gallery samples/showcase.xml --watch`.
Эталоны кадров и проверки обоих API — [проверки отрисовки](render_testing.md).

Все ошибки движка — исключения `gran::GranException` (`gran/core/gran_exception.hpp`) с кодом `ErrorCode`:

- `MarkupException` — ошибка разметки или схемы: `getLine()`, `getColumn()`, путь к элементу в тексте;
- `GpuException` — ошибка видеокарты с исходным кодом `HRESULT`.

Тексты сообщений хранятся в каталоге (русский и английский). Язык меняется вызовом
`gran::i18n::setLanguage("en")` (`gran/core/i18n.hpp`).

## Настройка интерфейса пользователем

В редакторе нажмите **Ctrl+Shift+F12** (на macOS **Cmd+Shift+F12**) или выберите **View → Customize Layout**. Цветная рамка рабочего окна обозначает режим правки. Перетаскивайте кнопку или область за середину. У края соседнего элемента она встанет перед ним или после него, в центре принимающего контейнера — внутри. Угловая ручка меняет размер с шагом 4 логических пикселя. Delete скрывает выбранный элемент.

Правый щелчок открывает свойства элемента прямо в рабочем окне. С клавиатуры перейдите к элементу клавишей Tab и нажмите Shift+F10 или клавишу контекстного меню. В свойствах можно назначить команду из авторской палитры, изменить размеры или применить токен стиля к элементу либо ко всему окну. Esc закрывает свойства, ещё одно нажатие завершает правку.

Если автор открыл только глобальные токены, Shift+F10 в рабочем окне открывает общие стили.

Для сохранения или выбора профиля нажмите **Ctrl+F12** (на macOS **Cmd+F12**) либо выберите **View → Layout Profiles**. Это отдельная команда `gran:profiles`. Окно профилей можно вызвать и во время обычной работы.

В разметке ближайшее явное значение `customizable` полностью заменяет унаследованное. Пустой список закрывает правки. `move` разрешает перемещать сам элемент, `insert` позволяет контейнеру принимать элементы, `hide` разрешает скрытие, `style` открывает локальное оформление и размер. Право `command` разрешает заменить действие кнопки командой палитры. Операция `Rebind` снимает прежние `onClick` и `popup`. Для перестановки внутри одного контейнера достаточно права `move` у перемещаемого элемента. Каждому адресуемому элементу нужен стабильный `id`.

На вкладке «Атрибуты» право `style` разрешает правку свойств оформления. Для общей правки атрибутов по схеме, включая действия, автор может явно разрешить `customizable="attributes"`. Такое разрешение наследуется как остальные права. Запись и удаление меняют только открытый документ. После изменения `id` или `customizable` инспектор закрывается.

```xml
<Window>
  <Resources>
    <Theme><Token name="captionSize" type="size" value="16" min="12" max="24"/></Theme>
    <Command id="save" text="Save"/>
    <Palette><CommandRef ref="save"/></Palette>
  </Resources>
  <Stack id="tools" customizable="insert" minTargetSize="24" requireAccessibleName="true">
    <Button id="saveButton" command="save" customizable="move hide style"
            fontSize="$captionSize"/>
  </Stack>
</Window>
```

В палитру можно добавить `<Template name="…">` с экземпляром компонента из подключённой библиотеки и его параметрами. Типы открытых токенов — `color`, `font`, `size`, `density`, `radius`. Числовые значения поддерживают `min` и `max`. Токены без типа сохраняют прежнее поведение. Для области можно задать `minTargetSize`, `minTextContrast` и `requireAccessibleName`. `minTargetSize` задаёт минимальный размер области нажатия после применения `transform` к элементу и его предкам, включая преобразования в состояниях. Во время анимации область нажатия при необходимости расширяется вокруг текущего центра элемента. Отрисовка продолжает следовать анимации. В разделе стилей выберите токен и область либо всё окно. При ошибке в панели появляется причина, а прежний профиль остаётся активным.

В режиме правки щёлкните область с правом `insert`. Если под указателем дочерний элемент, Alt+↑ поднимает выбор к родителю. Нажмите Ctrl+Shift+F11 (на macOS Cmd+Shift+F11, команда `gran:createElement`). Заголовок диалога показывает выбранную область. Для контейнера Tabs предлагаются страницы Tab, для обычной области — опубликованные шаблоны элементов. Автор может поместить в Template готовый Button, Input, Tab либо экземпляр компонента. Права у созданного элемента определяются тем же правилом наследования, что у исходной разметки.

В примере редактора выберите `ActionButton`, добавьте «Paste», затем «Save», введите подпись. Для изменения фона выберите локальный токен `surface` и введите цвет. Кнопка «Создать элемент» применяет все настройки за один шаг. Шаблон `NotesField` создаёт перемещаемое поле, `PinnedField` разрешает оформление и закрепляет поле на месте. Чтобы добавить страницу, выберите заголовок Files и нажмите Alt+↑ до контейнера `sidebarTabs`. Страницу `WorkspaceTab` можно переставить или наполнить своими элементами. Одна отмена охватывает шаги, записанные обработчиками в основной и именованные стеки приложения. Внешний эффект, например отправка сообщения, выполняется при нажатии и сохраняется после отмены. Сочетание для команды можно назначить в свойствах элемента.

Составные команды выполняются в заданном порядке, включая вложенные команды. Цикл отклоняется при проверке разметки и профиля. За один запуск можно выполнить до 1024 действий, считая каждое повторное вхождение команды во вложенных последовательностях. Отключённые и отсутствующие команды пропускаются. Исходная последовательность проверяется до первого действия. Если обработчик делает доступной новую ветвь, она проверяется по остатку лимита до своего первого действия. В примере «Вставить → Сохранить» сохранение выполняется и при пустом буфере обмена или поле только для чтения. Исключение обработчика прерывает последовательность. Если повторное выполнение группы прерывается исключением, успешно повторённые обратимые шаги автоматически отменяются. Если отмена тоже завершается ошибкой, применённая часть остаётся доступной для отмены, а оставшаяся часть — для повтора.

Профиль хранит операции по идентификаторам. Его можно сохранить под именем, переключить, экспортировать в файл, импортировать и сбросить целиком или для области. Пример экспортированного файла:

```xml
<Overlay version="1">
  <Insert id="extraSave" parent="tools" command="save"/>
  <Hide id="saveButton"/>
  <Token name="captionSize" value="18"/>
</Overlay>
```

Для хранения между запусками задайте `AppOptions::appName` или `settingsFile`. Для безопасного запуска удерживайте Shift при открытии программы или запустите `gran_editor --no-overlay`. Утилита `gran_lint window.xml --previous old-window.xml` проверяет окно и предупреждает об исчезнувших идентификаторах. Через C доступны `gran_app_edit_mode`, `gran_profile_import/select/export/reset` и `gran_app_on_layout_changed`. Строку результата экспорта освободите через `gran_string_free`. Обёртки Python, C# и Java предоставляют соответствующие методы.

### Уведомления, состояние и навигация

В `<GroupBox labeledBy="title">` дочерний `<Text id="title">` может служить видимым заголовком и доступным именем группы.
`InfoBar` объявляет появление сообщения и изменение его доступного имени через UI Automation. Для неопределённой операции
используйте `<ProgressBar indeterminate="true"/>` или `<BusyIndicator/>`. Режим полосы можно привязать к логической переменной.

`Expander` содержит кнопку `Button` и тело `Stack` в этом порядке. Атрибут `expanded` поддерживает двустороннюю
привязку. `Wizard` содержит страницы `WizardPage` с уникальными ID. Необязательный `start` выбирает начальную
страницу. Откройте диалог действием `gran:showDialog:connection`, где `connection` — ID мастера в том же окне.
Кнопка завершения вызывает `onSubmit`, а отмена закрывает мастер. [Пример разметки](../samples/feedback.xml).

Библиотека [navigation.xml](../samples/components/navigation.xml) задаёт `Breadcrumbs` с доступным именем группы,
`Crumb` с подписью и действием и `CurrentCrumb` для текущей страницы. [Пример подключения](../samples/breadcrumbs.xml).

### Редактор кода

В `<CodeEditor rows="8">` значение `rows` задаёт высоту в строках, если высота не указана явно. Редактор переносит текст по ширине окна и показывает номер рядом с началом каждой логической строки. Перенос учитывается при щелчке мышью и вертикальном перемещении каретки. Высота области прокрутки уточняется при просмотре новых строк.

Для подсветки снимите копию текста и его версию на UI-потоке через `gran::ui::codeSnapshot`. Анализатор может работать в фоне. Верните массив `CodeToken` на UI-поток и вызовите `setCodeTokens(node, version, tokens)`. Каждый токен содержит полуинтервал в байтах UTF-8 и цвет RGBA с компонентами от 0 до 1. Например, в слове «ёж» диапазон [2, 4) окрашивает букву «ж». Диапазоны должны лежать на границах символов и не пересекаться. Пустой список снимает подсветку. Устаревшая версия возвращает false; недопустимый пакет для текущей версии отклоняется целиком. В C используются `gran_code_editor_snapshot` и `gran_code_editor_set_tokens`, в Python — `code_snapshot` и `set_code_tokens`, в C# — `CodeSnapshot` и `SetCodeTokens`, в Java — `codeSnapshot` и `setCodeTokens`.

Ctrl+F открывает поиск над текстом, Ctrl+H добавляет поле замены. Enter и Shift+Enter переходят к следующему и предыдущему точному совпадению с учётом регистра. F3 и Shift+F3 повторяют поиск, Esc возвращает фокус в редактор. Переход через конец или начало продолжает поиск с другого края. Команды `codeShowFind`, `codeShowReplace`, `codeCloseFind`, `codeSetQuery`, `codeSetReplacement`, `codeFindNext`, `codeFindPrevious`, `codeReplace` и `codeReplaceAll` принимают ID редактора. Две команды с префиксом `codeSet` принимают строковый аргумент. Замена всех непересекающихся совпадений создаёт один шаг отмены.

Стрелка у номера строки сворачивает и раскрывает блок. Общий режим распознаёт пары скобок и рост отступа; табуляция выравнивается до следующей позиции, кратной четырём. Кавычки и комментарии //, # и /* … */ учитываются при разборе скобок. Приложение может передать собственный набор блоков для версии из `codeSnapshot` через `setCodeFolds`. Границы — номера логических строк с нуля, обе включены. Строка заголовка остаётся видимой. Допустимы вложенные и раздельные блоки. Пустой набор отключает маркеры для текущей версии. Команда `codeAutoFolds` включает общий режим, `codeToggleFold` переключает блок по номеру строки или у каретки. Поиск раскрывает блоки, попавшие в диапазон совпадения.

### Графики на моделях данных

`Chart` строит график по записям модели `items` или её представления. Изменения, перестановки и фильтрация данных обновляют изображение. Каждая серия задаётся элементом `ChartSeries` с обязательным `field`, необязательными `title` и `color`. Атрибут `labelField` задаёт подписи категорий. Типы `line` и `area` поддерживают числовой `xField`; без него категории размещаются с равным шагом. Для `bar` серии стоят рядом, а `stacked="true"` складывает положительные и отрицательные значения отдельно. Круговой график `pie` использует одну серию и положительные значения. Пустое или нечисловое значение разрывает линию. Наведение на точку, столбец или сектор показывает категорию, серию и значение. `legend="false"` скрывает легенду. [Пример всех четырёх типов](../samples/charts.xml).

### Промышленные шкалы и сигналы

`Gauge` показывает значение `value` на линейной шкале или на циферблате при `kind="radial"`. Атрибуты `min` и `max` задают границы, `unit` — единицу измерения. Вложенный `GaugeRange` задаёт `from`, `to`, `color` и необязательный `label`. Диапазоны могут соприкасаться. Общая граница относится к следующему диапазону, максимальное значение шкалы входит в последний диапазон, если тот доходит до максимума. Активная подпись выводится вместе с числом и единицей.

Значение можно привязать к переменной или выражению над моделью. Из программы его меняют через `setValue` или существующий C API `gran_app_apply` со свойством `value`. Изменение ограничивается границами шкалы. У шкалы доступны для чтения `min`, `max` и `value`; в UI Automation она предоставляет RangeValue только для чтения.

`SignalIndicator` показывает состояние одновременно текстом (`text`) и цветом (`accentColor`). Оба атрибута поддерживают привязки. UI Automation сообщает имя и текст сигнала; смена состояния использует вежливое объявление live region. [Пример с обеими шкалами, ползунками и сигналом](../samples/hmi.xml).
