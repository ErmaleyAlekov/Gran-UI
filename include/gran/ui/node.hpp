#ifndef GRAN_UI_NODE_HPP
#define GRAN_UI_NODE_HPP

#include "gran/style/style_sheet.hpp"
#include "gran/ui/ui_event.hpp"
#include "gran/utils/geometry.hpp"
#include "gran/vector/shape.hpp"
#include "gran/platform/window_frame.hpp"
#include "gran/undo/undo_stack.hpp"
#include "gran/text/internal/code_document.hpp"
#include "gran/ui/code_search.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace beresta
{
    class Element;
    class Document;
}

namespace gran::markup { class FormDocument; }

namespace gran::ui
{
    struct GridState;
    struct RichFormat;
    struct RichBlock;
    struct ChartState;
    struct GaugeSpec;
    enum class WizardPart : std::uint8_t { NONE, DIALOG, PAGE, FOOTER, BACK, NEXT, CANCEL };
    enum class PickerKind { NONE, DATE, CALENDAR, TIME, COLOR };

    /*
    ** Вид элемента разметки. Виды до NUMBER_BOX включительно пишутся в разметке; TAB_BAR и TAB_HEADER
    ** строит движок (полоса заголовков <Tabs>), TOOL_MORE — кнопку «ещё» панели инструментов, SIZE_GRIP — ручку
    ** размера окна в строке состояния, SPLITTER_HANDLE — ручку разделителя, DOCK_STRIP, DOCK_TITLE и DOCK_HANDLE —
    ** полосы заголовков, заголовки и ручки краёв DockHost; у них только стили темы по их именам.
    **
    ** Таблица DataGrid пишется в разметке, а её части строит движок: строку заголовков GRID_HEADER с ячейками
    ** GRID_HEADER_CELL, шаблон строки GRID_ROW с ячейками GRID_CELL (ui/data_grid.hpp). Дерево TreeView — так же:
    ** шаблон строки TREE_ROW и кнопку раскрытия TREE_EXPANDER строит движок (ui/tree_view.hpp); кнопка раскрытия
    ** стоит и в ячейках столбца-дерева таблицы.
    **
    ** The markup element kind. The kinds up to NUMBER_BOX inclusive are written in the markup; TAB_BAR and TAB_HEADER
    ** are built by the engine (the <Tabs> header strip), TOOL_MORE — the toolbar "more" button, SIZE_GRIP — the window size
    ** grip in the status bar, SPLITTER_HANDLE — the splitter handle, DOCK_STRIP, DOCK_TITLE and DOCK_HANDLE — the title
    ** strips, the titles and the edge handles of a DockHost; they have only the theme styles named after them.
    ** A DataGrid table is written in the markup while the engine builds its parts: the GRID_HEADER header row with
    ** the GRID_HEADER_CELL cells, the GRID_ROW row template with the GRID_CELL cells (ui/data_grid.hpp). A TreeView tree is the same:
    ** the engine builds the TREE_ROW row template and the TREE_EXPANDER expander button (ui/tree_view.hpp); the expander button
    ** also stands in the cells of a table tree column.
    */
    enum class ElementKind : std::uint8_t
    {
        STACK, BOX, GRID, CANVAS, SCROLL, TEXT, IMAGE, BUTTON, INPUT, CHECKBOX, SLIDER, TEXT_AREA, SPAN, POPUP, MENU_ITEM, WEB_VIEW,
        DIALOG, COMBO_BOX, RADIO_BUTTON, SWITCH, PROGRESS_BAR, TABS, TAB, ICON, MENU_BAR,
        TOOL_BAR, TOOL_GROUP, SEPARATOR, STATUS_BAR, STATUS_SECTION, SPLITTER, DOCK_HOST, DOCK_PANEL, DATA_GRID, TREE_VIEW, NUMBER_BOX,
        TAB_BAR, TAB_HEADER, TOOL_MORE, SIZE_GRIP, SPLITTER_HANDLE, DOCK_STRIP, DOCK_TITLE, DOCK_HANDLE, GRID_HEADER,
        GRID_HEADER_CELL, GRID_ROW, GRID_CELL, TREE_ROW, TREE_EXPANDER, INFO_BAR, GROUP_BOX, BUSY_INDICATOR, EXPANDER, CHART,
        GAUGE, SIGNAL_INDICATOR
    };

    // Последний вид перед внутренними узлами / Last markup kind before the internal nodes
    constexpr ElementKind LAST_MARKUP_KIND = ElementKind::NUMBER_BOX;

    // Последний вид вообще: по нему считается число видов (таблицы стилей и имён) / The last kind at all: the kind count is computed from it (the style and name tables)
    constexpr ElementKind LAST_ELEMENT_KIND = ElementKind::SIGNAL_INDICATOR;

    /*
    ** Клавиша отправки многострочного поля (onSubmit). CONTROL_ENTER: Enter — новая строка,
    ** Ctrl+Enter — отправка (как в редакторах); ENTER: Enter — отправка, Shift+Enter — новая строка
    ** (как в мессенджерах).
    **
    ** The submit key of a multi-line input (onSubmit). CONTROL_ENTER: Enter is a new line,
    ** Ctrl+Enter submits (as in editors); ENTER: Enter submits, Shift+Enter is a new line
    ** (as in messengers).
    */
    enum class SubmitKey : std::uint8_t { CONTROL_ENTER, ENTER };

    // Как вписать картинку в блок / How to fit an image into the box
    enum class ImageFit : std::uint8_t { FILL, CONTAIN, COVER, NONE };

    // Направление прокрутки / The scroll direction
    enum class ScrollDirection : std::uint8_t { VERTICAL, HORIZONTAL, BOTH };

    // Ребёнок панели инструментов при нехватке места: уходит в меню «ещё» по надобности, всегда или никогда
    // A toolbar child when room is short: goes into the "more" menu as needed, always or never
    enum class OverflowMode : std::uint8_t { AS_NEEDED, ALWAYS, NEVER };

    // Какую панель разделителя можно свернуть и чья длина держится при смене размера / Which splitter pane can collapse and whose length holds on resizing
    enum class SplitCollapse : std::uint8_t { NONE, FIRST, SECOND };
    enum class SplitFixed : std::uint8_t { FIRST, SECOND };

    /*
    ** Состояние Splitter: положение (длина первой панели в px, при percent — в % от места, при fixed="second" —
    ** длина второй; отрицательное — пополам), пределы панелей, какая сворачивается и свёрнута ли, место под панели
    ** на последней компоновке (для перевода длины в положение).
    **
    ** The Splitter state: the position (the first pane length in px, with percent — in % of the room, with fixed="second" —
    ** the second pane length; negative — in half), the pane limits, which one collapses and whether it is collapsed, the room for the panes
    ** at the last layout (to convert a length into the position).
    */
    /*
    ** Вкладки документов (Tabs): крестик закрытия и запрос onClose (узел — страница), перестановка заголовков
    ** мышью и onReorder (узел — сдвинутая страница), меню всех вкладок в конце полосы при нехватке места.
    **
    ** Document tabs (Tabs): the close cross and the onClose request (the node is the page), reordering the headers
    ** by the mouse and onReorder (the node is the moved page), a menu of all tabs at the strip end when room is short.
    */
    struct TabsState
    {
        bool closable = false;
        bool reorderable = false;
        bool overflowMenu = false;
        std::string onClose;
        std::string onReorder;
    };

    // Место под крестик закрытия вкладки справа в заголовке — в кеглях / The room for the tab close cross at the header right — in font sizes
    constexpr float TAB_CLOSE_SIZE = 1.6f;

    // Край DockHost, к которому прикреплена панель / The DockHost edge a panel is attached to
    enum class DockSide : std::uint8_t { LEFT, RIGHT, TOP, BOTTOM };

    // Число краёв (полос и ручек у DockHost) / The edge count (the strips and handles of a DockHost)
    constexpr std::size_t DOCK_SIDES = 4;

    /*
    ** Закрепляемые панели. DockPanel: край, длина края по умолчанию, выбрана ли на своём крае (панели одного края —
    ** вкладки), скрыта ли, оторвана ли в отдельное окно. DockHost: длины краёв (отрицательная — от первой панели края),
    ** край, куда сейчас бросят перетаскиваемую панель (−1 — никуда, DOCK_SIDES — в отдельное окно). DockTitle и
    ** DockHandle: номер панели среди детей хоста и край.
    **
    ** Dockable panels. DockPanel: the edge, the default edge length, whether it is chosen on its edge (the panels of one edge are
    ** tabs), whether it is hidden, whether it is torn off into a separate window. DockHost: the edge lengths (negative — from the first panel
    ** of the edge), the edge the dragged panel will be dropped onto now (−1 — nowhere, DOCK_SIDES — into a separate window). DockTitle and
    ** DockHandle: the panel number among the host children and the edge.
    */
    struct DockState
    {
        DockSide side = DockSide::LEFT;
        float size = 240.0f;
        bool active = false;
        bool hidden = false;
        bool floating = false;
        float sizes[DOCK_SIDES] = {-1.0f, -1.0f, -1.0f, -1.0f};
        int dropSide = -1;
        std::size_t panel = 0;
        // Раскладка из разметки — для сброса (gran:dockReset) / The layout from the markup — for the reset (gran:dockReset)
        DockSide homeSide = DockSide::LEFT;
        bool homeActive = false;
        bool homeHidden = false;
        float homeSizes[DOCK_SIDES] = {-1.0f, -1.0f, -1.0f, -1.0f};
    };

    struct SplitterState
    {
        float position = -1.0f;
        bool percent = false;
        float minFirst = 0.0f;
        float minSecond = 0.0f;
        SplitCollapse collapse = SplitCollapse::NONE;
        SplitFixed fixed = SplitFixed::FIRST;
        bool collapsed = false;
        float room = 0.0f;
    };

    // Флаги «нужно пересчитать» / The "must recompute" flags
    enum DirtyFlag : std::uint8_t
    {
        DIRTY_STYLE = 1,
        DIRTY_LAYOUT = 2,
        DIRTY_PAINT = 4,
        DIRTY_DESCENDANT = 8,
        DIRTY_FRAME = 16
    };

    /*
    ** История поля хранит текст после последней правки. Внешняя замена текста сбрасывает историю.
    ** Поле привязывается только на время отмены или повтора, чтобы история переживала пересоздание узла.
    **
    ** The field history stores the text after the last edit. External replacements reset the history.
    ** The field is only bound for the duration of undo or redo so the history survives node replacement.
    */
    struct TextHistory
    {
        undo::UndoStack steps;
        std::string expectedText;
        Node* activeField = nullptr;
    };

    /*
    ** Атрибут разметки со значением-выражением ({…}): имя атрибута и исходный текст. Узел хранит только
    ** текст, а компилирует и вычисляет выражение модуль binding (у интерфейса нет зависимости от XPath).
    **
    ** A markup attribute with an expression value ({…}): the attribute name and the source text. The node keeps only
    ** the text, while the binding module compiles and evaluates the expression (the UI has no dependency on XPath).
    */
    struct AttributeBinding
    {
        std::string attribute;
        std::string source;
    };

    /*
    ** Содержимое элемента, не относящееся к стилю: текст, источник картинки,
    ** значения полей ввода и имена действий. Хранится плоско (без иерархии классов
    ** виджетов): у каждого вида свои поля, остальные пусты.
    **
    ** The element content not related to style: the text, the image source,
    ** input values and action names. Stored flat (without a widget class hierarchy):
    ** each kind uses its own fields, the others stay empty.
    */
    struct NodeContent
    {
        platform::WindowRole windowRole = platform::WindowRole::NONE;
        std::string text;
        std::string placeholder;
        std::string source;
        std::string tooltip;
        // Имя для дикторов (как aria-label) и id узла-подписи (как aria-labelledby) / The name for screen readers (as aria-label) and the id of the label node (as aria-labelledby)
        std::string accessibleName;
        std::string labeledBy;
        std::string onClick;
        std::string onChange;
        std::string onSubmit;
        // Имя модели списка (items="…"): дети строятся из шаблона по записям модели / The list model name (items="…"): children are built from the template by the model records
        std::string items;
        // Модель выделения списка (selection="…"): копии отмеченных записей получают состояние Selected / The list selection model (selection="…"): the copies of the marked records get the Selected state
        std::string selection;
        // Действие на строку из страницы <WebView> (Application::onWebMessage) / The action for a string from a <WebView> page (Application::onWebMessage)
        std::string onMessage;
        // Фигура <Icon data="…"> (из разметки; иконка из файла source — у рендерера) / The <Icon data="…"> shape (from the markup; an icon from the source file is the renderer's)
        std::shared_ptr<const vector::Shape> shape;
        // Действие на перетащенные файлы (Application::onFileDrop): элемент — зона сброса / The action for dragged files (Application::onFileDrop): the element is a drop zone
        std::string onDrop;
        float minimum = 0.0f;
        float maximum = 100.0f;
        float value = 0.0f;
        float upperValue = 0.0f;
        bool rangeSlider = false;
        bool upperThumb = false;
        bool searchField = false;
        std::shared_ptr<ChartState> chart;
        std::shared_ptr<const GaugeSpec> gauge;
        bool codeEditor = false;
        SearchPart searchPart = SearchPart::NONE;
        CodeMatch codeMatch;
        text::internal::CodeDocument codeDocument;
        std::optional<std::string> originalNumberText;
        bool tagBox = false;
        PickerKind picker = PickerKind::NONE;
        int pickerYear = 0;
        int pickerMonth = 0;
        int pickerHour = -1;
        float step = 0.0f;
        std::size_t maxLength = 0;
        std::size_t caret = 0;
        // Второй конец выделения (байт UTF-8); выделение — между anchor и caret, пусто при равенстве
        // The other selection end (a UTF-8 byte); the selection lies between anchor and caret, empty when equal
        std::size_t anchor = 0;
        // Наименьшее число видимых строк TextArea (как rows у <textarea>) / The least visible line count of a TextArea (as rows of <textarea>)
        std::size_t rows = 2;
        bool indeterminate = false;
        bool checked = false;
        // Кнопка раскрытия TREE_EXPANDER: у строки дерева есть ветка (checked — ветка раскрыта); ставит привязка списка
        // The TREE_EXPANDER expander button: the tree row has a branch (checked — the branch is expanded); the list binding sets it
        bool branch = false;
        bool password = false;
        bool readOnly = false;
        bool editableCombo = false;
        std::string inputMask;
        std::string fieldPath;
        std::shared_ptr<markup::FormDocument> form;
        bool required = false;
        bool relevant = true;
        bool fieldMessage = false;
        // Input, TextArea: undo="false" — правки не записываются в историю (Ctrl+Z ничего не отменяет)
        // Input, TextArea: undo="false" — the edits are not recorded in the history (Ctrl+Z undoes nothing)
        bool undoable = true;
        // Виртуальный список (virtual="true"): копии только у записей около видимой области / A virtual list (virtual="true"): copies only for the records near the visible area
        bool virtualize = false;
        ImageFit fit = ImageFit::FILL;
        ScrollDirection direction = ScrollDirection::VERTICAL;
        SubmitKey submitKey = SubmitKey::CONTROL_ENTER;
        // Popup: рамка якоря в координатах окна (нулевая высота — точка); passive — подсказка (не ловит мышь)
        // Popup: the anchor frame in window coordinates (a zero height — a point); passive — a tooltip (does not catch the mouse)
        Rect popupAnchor;
        bool popupPassive = false;
        bool toast = false;
        WizardPart wizardPart = WizardPart::NONE;
        // Button: id слоя (Popup или Dialog), который кнопка открывает сама (щелчок, Enter, пробел, стрелка вниз)
        // Button: the id of the layer (a Popup or a Dialog) the button opens by itself (a click, Enter, space, the down arrow)
        std::string popup;
        // Button, MenuItem: id команды <Command> (действие, enabled, подпись) и подпись её сочетания для меню и доступности
        // Button, MenuItem: the <Command> id (the action, enabled, the label) and its shortcut label for menus and accessibility
        std::string command;
        std::string shortcut;
        std::string inheritedCaption;
        // MenuItem в меню или строке меню: буква доступа из «_Файл» (свёрнутый регистр, 0 — нет) и её смещение
        // в байтах подписи text (подчёркивание рисуется под ней, когда видны подсказки клавиатуры)
        // MenuItem in a menu or a menu bar: the access letter from "_File" (folded case, 0 — none) and its byte
        // offset in the text label (the underline is drawn under it when the keyboard cues are shown)
        char32_t mnemonic = 0;
        std::size_t mnemonicAt = 0;
        // Ребёнок ToolBar: режим overflowMode и ушёл ли он сейчас в меню «ещё» (тогда скрыт компоновкой, а не приложением)
        // A ToolBar child: the overflowMode and whether it went into the "more" menu now (then hidden by the layout, not by the application)
        OverflowMode overflowMode = OverflowMode::AS_NEEDED;
        bool overflowed = false;
        // StatusBar: ручка размера окна в конце (sizeGrip="true") / StatusBar: the window size grip at the end (sizeGrip="true")
        bool sizeGrip = false;
        // StatusSection: текст, уже объявленный дикторам, и было ли первое чтение (при загрузке не объявляется)
        // StatusSection: the text already announced to the screen readers and whether the first reading took place (nothing is announced on loading)
        std::string announced;
        bool announcedReady = false;
        // Splitter: положение, пределы и сворачивание / Splitter: the position, the limits and the collapsing
        SplitterState split;
        // Tabs: закрытие, перестановка, меню вкладок / Tabs: closing, reordering, the tab menu
        TabsState tabs;
        // DockHost, DockPanel, DockTitle, DockHandle: раскладка закрепляемых панелей / The dockable panel layout
        DockState dock;
        // MenuItem, RadioButton, Tab — значение (value; пусто — текст), ComboBox и Tabs — значение выбранного
        // MenuItem, RadioButton, Tab — the value (value; empty — the text), ComboBox and Tabs — the selected value
        std::string option;
        // RadioButton: имя группы на всё дерево (пусто — группа из соседей без имени) / RadioButton: the group name for the whole tree (empty — a group of unnamed siblings)
        std::string group;
        // Dialog: Esc закрывает диалог (closable="false" — закрыть может только код) / Dialog: Esc closes the dialog (closable="false" — only the code can close it)
        bool closable = true;
        // Обработчики событий из разметки (onPointerDown, onKeyDownCapture, on="своё:действие"…)
        // The event handlers from the markup (onPointerDown, onKeyDownCapture, on="custom:action"…)
        std::vector<EventBinding> events;
        // Перетаскивание узла: источник (draggable, формат и данные) и зона (форматы acceptDrop через пробел, * — любой)
        // Dragging a node: the source (draggable, the format and the data) and the zone (the acceptDrop formats by spaces, * — any)
        bool draggable = false;
        std::string dragFormat;
        std::string dragData;
        std::string acceptDrop;
        // Input, TextArea: история правок для Ctrl+Z / Ctrl+Y; создаётся при первой правке, сбрасывается значением из кода.
        // shared_ptr — ради копирования содержимого (копии шаблонов списков); копия узла историю не делит (copyTree её снимает).
        // Input, TextArea: the edit history for Ctrl+Z / Ctrl+Y; created on the first edit, reset by a value from code.
        // shared_ptr — for copying the content (the list template copies); a node copy does not share the history (copyTree drops it).
        std::shared_ptr<TextHistory> history;
        // Неизменяемые правки начертания поверх исходных Span / Immutable font edits over the original Span nodes
        std::shared_ptr<const RichFormat> richFormat;
        std::shared_ptr<const RichBlock> richBlock;
        bool richTypingMoved = false;
        // DataGrid: столбцы, их ширины, текущий столбец и сортировка (ui/data_grid.hpp); у прочих узлов — nullptr
        // DataGrid: the columns, their widths, the current column and the sort (ui/data_grid.hpp); nullptr for other nodes
        std::shared_ptr<GridState> grid;
        // Атрибуты с выражениями привязки {…} (копии шаблонов получают их вместе с содержимым)
        // The attributes with {…} binding expressions (the template copies get them together with the content)
        std::vector<AttributeBinding> bindings;
    };

    // Запомненное измерение: доступный размер → результат / A remembered measurement: the available size → the result
    struct MeasureEntry
    {
        Size available;
        Size result;
    };

    // Сколько измерений узла помнит проход: гипотеза и итог гибкого стека, автоминимум при сжатии
    // How many node measurements a pass remembers: the flexible stack hypothesis and final, the automatic minimum when shrinking
    constexpr std::size_t MEASURE_CACHE = 3;

    /*
    ** Результат компоновки: рамка блока (border box) в координатах окна, размер содержимого
    ** (для прокрутки) и кэш измерений текущего прохода (номер прохода — generation).
    **
    ** The layout result: the border box in window coordinates, the content size
    ** (for scrolling) and the measurement cache of the current pass (the pass number is generation).
    */
    struct LayoutBox
    {
        Rect frame;
        Size contentSize;
        Vec2 scrollOffset;
        MeasureEntry cache[MEASURE_CACHE];
        std::uint32_t generation = 0;
        std::uint8_t cacheCount = 0;
    };

    // ---- node_serial.cpp ----

    // Следующий порядковый номер узла (с 1, не повторяется за время работы процесса) / The next node serial number (from 1, never repeats while the process runs)
    std::uint64_t nextNodeSerial() noexcept;

    /*
    ** Узел дерева интерфейса. Родитель владеет детьми (unique_ptr), ребёнок знает
    ** родителя невладеющим указателем — как в «Берёсте», без циклов владения.
    **
    ** A UI tree node. A parent owns its children (unique_ptr), a child knows
    ** its parent through a non-owning pointer — as in Beresta, without ownership cycles.
    */
    struct Node
    {
        /*
        ** Порядковый номер узла: адрес удалённого узла может занять новый, а номер — нет. По нему внешние
        ** клиенты (UI Automation) отличают узел от его преемника по тому же адресу (RuntimeId, «жив ли элемент»).
        **
        ** The node serial number: a removed node address may be taken by a new node, the number may not. By it external
        ** clients (UI Automation) tell the node from its successor at the same address (RuntimeId, "is the element alive").
        */
        std::uint64_t serial = nextNodeSerial();
        ElementKind kind = ElementKind::BOX;
        std::string id;
        const style::StyleRule* rule = nullptr;
        style::DeclarationBlock declared;
        NodeContent content;
        style::ComputedStyle computed;
        LayoutBox layout;
        bool visible = true;
        // Нативный браузер занимает место запасных детей / The native browser occupies the fallback children’s space
        bool suppressWebFallback = false;
        // Отрицательное значение наследует минимум области нажатия от родителя.
        // A negative value inherits the minimum hit extent from the parent.
        float minimumHitSize = -1;
        bool enabled = true;
        // Положение бегунка или фаза индикатора; до первого кадра используется статический вид.
        // Knob position or indicator phase; before the first frame the static appearance is used.
        float controlPosition = -1.0f;
        bool styled = false;
        std::uint16_t stateMask = 0;
        std::uint8_t dirty = DIRTY_STYLE | DIRTY_LAYOUT | DIRTY_PAINT;
        // Явные причины последнего изменения узла / Explicit reasons from the node's last changed frame
        std::uint8_t lastChange = 0;
        std::uint64_t lastChangeFrame = 0;
        // Корень хранит номер открытого кадра / The root holds the current frame identifier
        std::uint64_t redrawFrame = 0;
        std::size_t line = 0;
        std::size_t column = 0;
        Node* parent = nullptr;
        /*
        ** Элемент живого DOM документа, из которого построен узел (невладеющий; владеет UiDocument::dom).
        ** nullptr — узел создан кодом, копией шаблона или движком (TabBar, слой ComboBox): в разметке его нет.
        ** Указатель действителен, пока узел в дереве окна: удаление и перестройка узла снимают его вместе с элементом.
        **
        ** The live DOM element of the document the node is built from (non-owning; UiDocument::dom owns it).
        ** nullptr — the node is created by code, as a template copy or by the engine (TabBar, the ComboBox layer): it is not in the markup.
        ** The pointer is valid while the node is in a window tree: removing and rebuilding the node drop it together with the element.
        */
        const beresta::Element* domElement = nullptr;
        bool layoutInspector = false;
        bool appendedByApplication = false;
        /*
        ** Развёртки компонентов, корнем которых стал узел (<c:Card> → тело Card): копии тел с подставленными
        ** параметрами, на их элементы ссылаются узлы тела. Объявлены до children: дети уничтожаются раньше.
        ** Несколько — если корень тела сам экземпляр другого компонента.
        **
        ** The component expansions whose root the node became (<c:Card> → the Card body): the body copies with the parameters
        ** substituted, the body nodes refer to their elements. Declared before children: the children are destroyed earlier.
        ** Several — if the body root is itself an instance of another component.
        */
        std::vector<std::shared_ptr<const beresta::Document>> expansions;
        std::vector<std::unique_ptr<Node>> children;
        // Шаблон одной записи списка (<ItemTemplate>) — вне дерева, только образец для копий / The template of one list record (<ItemTemplate>) — outside the tree, only a sample for copies
        std::unique_ptr<Node> itemTemplate;
        // Слушатели из кода (Application::addEventListener); копия cloneTree их не получает
        // The listeners from code (Application::addEventListener); a cloneTree copy does not get them
        std::vector<EventListener> listeners;
    };

    // Добавляет ребёнка и возвращает его (node.cpp) / Adds a child and returns it (node.cpp)
    Node& appendChild(Node& parent, std::unique_ptr<Node> child);

    // Вставляет ребёнка перед позицией index (за концом — последним) / Inserts a child before the index position (past the end — as the last one)
    Node& insertChild(Node& parent, std::size_t index, std::unique_ptr<Node> child);

    // Имя элемента разметки ("Stack", "Button"...) / The markup element name ("Stack", "Button"...)
    const char* elementName(ElementKind kind) noexcept;

    /*
    ** Помечает узел. Предки получают DIRTY_DESCENDANT (проход стилей найдёт узел, не обходя
    ** чистые ветви), а при DIRTY_LAYOUT — и DIRTY_LAYOUT: размер ребёнка меняет размер родителя.
    **
    ** Marks the node. The ancestors get DIRTY_DESCENDANT (the style pass finds the node without walking
    ** clean branches), and with DIRTY_LAYOUT — DIRTY_LAYOUT too: a child size changes the parent size.
    */
    void markDirty(Node& node, std::uint8_t flags) noexcept;
    void invalidateLayoutAfterStyle(Node& node) noexcept;

    // Начальные состояния из разметки: enabled="false" → DISABLED, checked="true" → CHECKED (всё поддерево)
    // The initial states from the markup: enabled="false" → DISABLED, checked="true" → CHECKED (the whole subtree)
    void applyInitialStates(Node& node) noexcept;

    // Кнопка управления окном (не область перетаскивания).
    // A window command button (not a drag region).
    bool isWindowButton(const Node& node) noexcept;

    // Состояние Maximized у всего поддерева; изменившиеся узлы получают DIRTY_STYLE.
    // The Maximized state throughout a subtree; changed nodes receive DIRTY_STYLE.
    void setWindowMaximized(Node& node, bool maximized);

    // ---- node_kinds.cpp ----

    // Поле правки текста: однострочное Input или многострочное TextArea / A text editing field: a single-line Input or a multi-line TextArea
    bool hasNumericValue(ElementKind kind) noexcept;
    void requestPaint(Node& node) noexcept;
    bool isTextField(const Node& node) noexcept;

    // Числовое поле: принятое значение и область стрелок / Numeric field: committed value and arrow area
    float numberBoxDraft(const NodeContent& content);
    bool parseNumberBox(const NodeContent& content, float& value);
    std::string numberBoxText(float value);
    bool setNumberBoxValue(Node& node, float value);
    Rect numberBoxStrip(const Node& node) noexcept;

    // Узел участвует в компоновке родителя: видим и не всплывающий слой (Popup размещается поверх всего)
    // The node takes part in the parent layout: visible and not a popup layer (a Popup is placed over everything)
    bool inFlow(const Node& node) noexcept;

    // Ближайший всплывающий слой (Popup или Dialog) среди узла и его предков (nullptr — узел не в слое)
    // The nearest popup layer (a Popup or a Dialog) among the node and its ancestors (nullptr — the node is not in a layer)
    Node* popupOf(Node* node) noexcept;

    // Слой поверх дерева: Popup (меню, список, подсказка) или Dialog (модальный) / A layer over the tree: a Popup (a menu, a list, a tooltip) or a Dialog (modal)
    bool isLayer(const Node& node) noexcept;

    // Включить или выключить узел (enabled и состояние DISABLED) / Enabling or disabling the node (enabled and the DISABLED state)
    void setEnabled(Node& node, bool enabled);

    // ---- menu_bar.cpp ----

    /*
    ** Буква доступа из подписи пункта: «_Файл» → подпись «Файл», буква «ф»; «__» — сам знак «_». Без «_»
    ** перед буквой — ничего не меняется (mnemonic = 0). true — буква найдена.
    **
    ** The access letter from the item label: "_File" → the label "File", the letter "f"; "__" is the "_" sign itself.
    ** Without "_" before a letter nothing changes (mnemonic = 0). true — a letter was found.
    */
    bool takeMnemonic(Node& item);

    // Свёртка регистра буквы доступа (Ф и ф, F и f совпадают) / The case folding of an access letter (Ф and ф, F and f match)
    char32_t foldMnemonic(char32_t symbol);

    // Пункт строки меню: MenuItem, ребёнок MenuBar / A menu bar item: a MenuItem that is a MenuBar child
    bool isMenuBarItem(const Node& node) noexcept;

    // Первый видимый включённый пункт-ребёнок container с буквой доступа symbol (nullptr — нет)
    // The first visible enabled item child of container with the access letter symbol (nullptr — none)
    Node* mnemonicItem(Node& container, char32_t symbol);

    // Видимая строка меню окна вне слоёв (первая в порядке обхода; nullptr — нет)
    // The visible window menu bar outside the layers (the first in the walk order; nullptr — none)
    Node* menuBarOf(Node& root);

    // ---- tool_bar.cpp, tool_bar_sync.cpp ----

    // Кнопка «ещё» панели инструментов (nullptr — не панель или кнопки нет) / The toolbar "more" button (nullptr — not a toolbar or no button)
    Node* toolBarMore(Node& bar) noexcept;

    // Добавить в конец панели кнопку «ещё» с меню из пунктов-зеркал всех детей панели (построитель разметки)
    // Appending to the toolbar end the "more" button with a menu of mirror items of all the toolbar children (the markup builder)
    void buildToolBarMore(Node& bar);

    // Видимость пунктов-зеркал — по детям панели, ушедшим в меню (после компоновки панели)
    // The mirror item visibility — by the toolbar children that went into the menu (after the toolbar layout)
    void syncOverflowMenu(Node& bar);

    // Вернуть всех детей из меню «ещё» и скрыть кнопку (замер полной длины панели перед новой раскладкой)
    // Returning all the children from the "more" menu and hiding the button (measuring the full toolbar length before a new layout)
    void unfoldToolBar(Node& bar) noexcept;

    // Скрыть узел компоновкой (флаг overflowed) или вернуть; скрытый приложением (visible="false") не трогается
    // Hiding a node by the layout (the overflowed flag) or returning it; one hidden by the application (visible="false") is not touched
    void setLayoutHidden(Node& node, bool hidden) noexcept;

    // ---- tabs_edit.cpp ----

    // Номер заголовка в полосе (= номер страницы среди детей Tab) / The header number in the strip (= the page number among the Tab children)
    // SIZE_MAX — заголовок отсутствует в списке детей родителя.
    // SIZE_MAX means the header is absent from its parent's child list.
    std::size_t headerNumber(const Node& header) noexcept;

    // Страница заголовка (nullptr — заголовок не из полосы Tabs) / The header page (nullptr — the header is not from a Tabs strip)
    Node* pageOf(Node& header) noexcept;

    // Заголовок страницы Tab (nullptr — нет) / The header of a Tab page (nullptr — none)
    Node* headerOfPage(Node& page) noexcept;

    // Сдвинуть вкладку from на место to: заголовок и страница вместе; true — сдвинулась / Moving the tab from to the place to: the header and the page together; true — it moved
    bool moveTab(Node& tabs, std::size_t from, std::size_t to);

    // Вкладки узла заголовка закрываемые (крестик рисуется и нажимается) / The header node tabs are closable (the cross is drawn and pressed)
    bool tabClosable(const Node& header) noexcept;

    // После удаления вкладки: нет выбранной — выбрать соседнюю (по месту прежней) или первую / After removing a tab: no selected one — choose a neighbor (by the former place) or the first one
    void repairTabSelection(Node& tabs);

    // ---- dock_build.cpp, dock_query.cpp ----

    // Достроить DockHost: полосы заголовков краёв (в каждой — заголовок-зеркало каждой панели) и ручки краёв
    // Finishing a DockHost: the edge title strips (each has a mirror title of every panel) and the edge handles
    void buildDockParts(Node& host);

    // Выбрать панель на её крае: прочие панели того же края теряют active / Choosing a panel on its edge: the other panels of the same edge lose active
    void chooseDockPanel(Node& panel);

    // Вернуть раскладку из разметки: края, выбор, скрытость панелей и длины краёв хоста / Returning the layout from the markup: the edges, the choice, the hiddenness of the panels and the host edge lengths
    void resetDockLayout(Node& host);

    // Полоса заголовков края (nullptr — хост не достроен) / The edge title strip (nullptr — the host is not finished)
    Node* dockStrip(Node& host, DockSide side) noexcept;

    // Ручка края / The edge handle
    Node* dockHandle(Node& host, DockSide side) noexcept;

    // Панель заголовка или ручки: по номеру среди детей хоста (nullptr — нет) / The panel of a title: by the number among the host children (nullptr — none)
    Node* dockPanelOf(Node& title) noexcept;

    // Содержимое центра хоста: первый ребёнок разметки, не DockPanel (nullptr — нет) / The host center content: the first markup child that is not a DockPanel (nullptr — none)
    Node* dockCenter(Node& host) noexcept;

    // ---- splitter.cpp ----

    // Вставить ручку между двумя панелями разделителя (построитель разметки) / Inserting the handle between the two splitter panes (the markup builder)
    void buildSplitterHandle(Node& splitter);

    // Панель разделителя: 0 — первая, 1 — вторая (nullptr — разметка без двух панелей) / A splitter pane: 0 — the first, 1 — the second (nullptr — markup without two panes)
    Node* splitterPane(Node& splitter, std::size_t index) noexcept;

    // Ручка разделителя (средний ребёнок) или nullptr / The splitter handle (the middle child) or nullptr
    Node* splitterHandle(Node& splitter) noexcept;

    // Панели ручки стоят рядом (горизонтальный разделитель, ручка тянется вбок) / The handle panes stand side by side (a horizontal splitter, the handle moves sideways)
    bool splitterHorizontal(const Node& handle) noexcept;

    // ---- status_bar.cpp ----

    // Добавить в конец строки состояния ручку размера окна (windowRole="resize") / Appending the window size grip (windowRole="resize") to the status bar end
    void buildSizeGrip(Node& bar);

    // Текст секции строки состояния для дикторов: тексты видимых потомков через пробел / The status section text for screen readers: the visible descendant texts by spaces
    std::string statusText(const Node& section);

    // Секции строк состояния, чей текст сменился с прошлого вызова (первый вызов только запоминает)
    // The status bar sections whose text changed since the previous call (the first call only remembers)
    void collectStatusChanges(Node& root, std::vector<Node*>& changed);

    // ---- menu_shortcut.cpp ----

    // Зазор между подписью пункта меню и подписью сочетания — в кеглях / The gap between a menu item label and the shortcut label — in font sizes
    constexpr float SHORTCUT_GAP = 2.0f;

    /*
    ** Подпись сочетания пункта меню (content.shortcut) как отдельный текстовый узел вне дерева: тот же
    ** вычисленный стиль, что у пункта, поэтому компоновка меряет, а сцена рисует его общим текстовым движком.
    **
    ** The menu item shortcut label (content.shortcut) as a separate text node outside the tree: the same
    ** computed style as the item, so the layout measures and the scene paints it with the shared text engine.
    */
    Node shortcutLabel(const Node& item);

    // ---- node_tree.cpp ----

    // Узел поддерева по id, поиск в глубину (nullptr — нет такого) / A subtree node by id, depth-first (nullptr — no such node)
    Node* findNode(Node& subtree, const std::string& id) noexcept;

    /*
    ** Копия поддерева для вставки во время работы (шаблоны в разметке: скрытый образец →
    ** копия → appendChild). Копируются вид, id, стиль, объявления, содержимое, видимость, шаблон списка;
    ** вычисленный стиль, компоновка и состояния — нет: копия получает их заново при вставке.
    **
    ** A subtree copy for inserting at run time (templates in the markup: a hidden sample →
    ** a copy → appendChild). The kind, id, style, declarations, content, visibility, the list template are copied;
    ** the computed style, layout and states are not: the copy gets them anew on insertion.
    */
    std::unique_ptr<Node> cloneTree(const Node& node);

    /*
    ** Оформленный текст: дети Text вида SPAN — участки по порядку (у каждого свой стиль),
    ** текст Text — их склейка (по нему работают выделение, копирование, доступность).
    ** Есть ли у узла участки / Whether the node has runs.
    **
    ** Styled text: the SPAN children of a Text are the runs in order (each with its own style),
    ** the Text text is them joined (selection, copying, accessibility work on it).
    */
    bool hasSpans(const Node& node) noexcept;

    // Текст Text заново из участков (после их правки из кода) и перекомпоновка / The Text text anew from the runs (after editing them from code) and a relayout
    void joinSpans(Node& node);

    // ---- combo_box.cpp ----

    /*
    ** Выпадающий список <ComboBox>: пункты MenuItem (или items + <ItemTemplate>) при построении
    ** переносятся во внутренний слой Popup — последнего ребёнка ComboBox. Выбранное значение — content.option,
    ** подпись выбранного пункта — content.text (её показывает поле), выбранный пункт — в состоянии Checked.
    **
    ** A <ComboBox> drop-down list: the MenuItem items (or items + <ItemTemplate>) are moved at build time
    ** into an inner Popup layer — the last ComboBox child. The selected value is content.option,
    ** the selected item label is content.text (the field shows it), the selected item is in the Checked state.
    */

    // Внутренний слой списка (nullptr — не ComboBox) / The inner list layer (nullptr — not a ComboBox)
    Node* comboList(Node& combo) noexcept;

    // Значение пункта: value, а без него — текст / The item value: value, and without it — the text
    const std::string& optionValue(const Node& item) noexcept;

    // Пункт списка со значением value (nullptr — нет такого) / The list item with the value value (nullptr — none)
    Node* findOption(Node& combo, const std::string& value) noexcept;
    Node* comboSuggestion(Node& combo, const std::string& prefix) noexcept;
    void syncComboText(Node& combo);
    bool setComboValue(Node& combo, const std::string& value);

    // Выбрать пункт (nullptr — снять выбор): значение, подпись, Checked; true — значение изменилось
    // Selecting an item (nullptr — clearing the choice): the value, the label, Checked; true — the value changed
    bool selectOption(Node& combo, Node* item);

    // ---- choice_group.cpp ----

    // Отметка узла: content.checked, бит CHECKED и перерисовка (если изменилась) / The node mark: content.checked, the CHECKED bit and a repaint (if it changed)
    void setChecked(Node& node, bool checked);
    bool isExpanderHeader(const Node& node) noexcept;
    bool setExpanded(Node& expander, bool expanded);

    /*
    ** Группа выбора «один из»: RadioButton с именем group — все такие во всём дереве, без имени —
    ** соседи без имени; TabHeader — заголовки своей полосы. Не член группы — пустой список.
    **
    ** A "one of" choice group: a RadioButton with a group name — all such ones in the whole tree, without a name —
    ** the unnamed siblings; a TabHeader — the headers of its strip. Not a group member — an empty list.
    */
    std::vector<Node*> choiceGroup(Node& member);

    // Отметить member и снять отметку с остальных членов группы; true — выбор изменился
    // Marking member and unmarking the other group members; true — the choice changed
    bool selectInGroup(Node& member);

    // Остановка Tab-обхода: отмеченный член группы, а при пустом выборе — каждый (как в браузерах)
    // A Tab walk stop: the marked group member, and with an empty choice — each one (as in browsers)
    bool choiceTabStop(Node& member);

    // ---- tabs.cpp ----

    /*
    ** Вкладки <Tabs>: дети Tab — страницы, первый ребёнок — полоса заголовков (TabBar с TabHeader по
    ** заголовку на страницу), её строит syncTabs. Видна только выбранная страница; значение — content.option
    ** Tabs (value страницы, без него — её text).
    **
    ** The <Tabs> tabs: the Tab children are the pages, the first child is the header strip (a TabBar with a TabHeader
    ** per page), syncTabs builds it. Only the selected page is visible; the value is content.option of Tabs
    ** (the page value, without it — its text).
    */

    // Полоса заголовков заново по страницам и выбор по content.option (пусто или нет такой — первая)
    // The header strip anew by the pages and the choice by content.option (empty or no such one — the first)
    void syncTabs(Node& tabs);
    void buildWizard(Node& dialog);
    void refreshWizard(Node& dialog);
    bool selectWizardPage(Node& dialog, const std::string& id);
    Node* adjacentWizardPage(Node& dialog, bool forward) noexcept;

    // Выбрать страницу со значением value: заголовок, видимость страниц, перекомпоновка; true — выбор изменился
    // Selecting the page with the value value: the header, the page visibility, a relayout; true — the choice changed
    bool selectTab(Node& tabs, const std::string& value);

    // Вкладки заголовка (nullptr — узел не заголовок вкладок) / The tabs of a header (nullptr — the node is not a tab header)
    Node* tabsOf(Node& header) noexcept;

    // ---- layer_tree.cpp ----

    // Подменю пункта MenuItem (вложенный Popup) или nullptr / The submenu of a MenuItem (a nested Popup) or nullptr
    Node* submenuOf(const Node& item) noexcept;

    // Узел и все его предки видимы / The node and all its ancestors are visible
    bool isShown(const Node& node) noexcept;
    bool locallyVisible(const Node& node) noexcept;
    bool insideSuppressedWebFallback(const Node& node) noexcept;

    // Подписи всех ComboBox поддерева — по их значениям (после построения пунктов из данных)
    // The labels of all subtree ComboBoxes — by their values (after building the items from data)
    void syncComboBoxes(Node& subtree);

    // ---- scroll_bar.cpp ----

    /*
    ** Полоса прокрутки Scroll или TextArea по одной оси — общая геометрия для рисования и для мыши.
    ** Все прямоугольники — в координатах компоновки узла (как layout.frame).
    **
    ** The scroll bar of a Scroll or a TextArea along one axis — the shared geometry for painting and for the mouse.
    ** All rectangles are in the node layout coordinates (as layout.frame).
    */
    struct ScrollBar
    {
        // Полоса целиком (где ловится мышь) и бегунок / The whole bar (where the mouse is caught) and the thumb
        Rect track;
        Rect thumb;
        // Путь бегунка (длина полосы минус длина бегунка) / The thumb travel (the bar length minus the thumb length)
        float travel = 0.0f;
        // Предел прокрутки (содержимое минус видимая часть) и длина видимой части / The scroll limit (the content minus the visible part) and the visible part length
        float range = 0.0f;
        float view = 0.0f;
    };

    // Полоса по оси (vertical — вертикальная); false — её нет: узел не прокручивается или содержимое помещается
    // The bar along an axis (vertical — the vertical one); false — there is none: the node does not scroll or the content fits
    bool scrollBar(const Node& node, bool vertical, ScrollBar& bar) noexcept;

    // Смещение прокрутки, при котором бегунок стоит на месте place от начала полосы / The scroll offset at which the thumb stands at place from the bar start
    float scrollForThumb(const ScrollBar& bar, float place) noexcept;

    // ---- node_transform.cpp ----

    // CSS-преобразование узла вокруг transformOrigin (тождественное, если transform не задан)
    // The node CSS transform around transformOrigin (the identity if transform is not set)
    Affine2D nodeTransform(const Node& node) noexcept;

    // Из координат компоновки узла в координаты окна (преобразования всех предков и самого узла)
    // From the node layout coordinates into window coordinates (the transforms of all ancestors and the node itself)
    Affine2D nodeToWindow(const Node& node) noexcept;

    // Точка окна → координаты компоновки узла (для попадания, ползунка, текста) / A window point → the node layout coordinates (for hits, sliders, text)
    Vec2 windowToNode(const Node& node, Vec2 point) noexcept;
    float inheritedHitSize(const Node* node) noexcept;
    bool minimumHitPoint(const Node& node, const Affine2D& toWindow, float minimum,
        Vec2 windowPoint, Vec2& localPoint) noexcept;
    Vec2 pointerToNode(const Node& node, Vec2 point) noexcept;
}

#endif
