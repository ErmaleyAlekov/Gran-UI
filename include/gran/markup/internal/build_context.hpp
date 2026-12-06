#ifndef GRAN_MARKUP_INTERNAL_BUILD_CONTEXT_HPP
#define GRAN_MARKUP_INTERNAL_BUILD_CONTEXT_HPP

#include "gran/markup/live_document.hpp"
#include "gran/markup/markup_loader.hpp"
#include "gran/ui/data_grid.hpp"

#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace beresta
{
    class Element;
    class Document;
    struct Attribute;
}

namespace gran::generated
{
    // Встроенный текст схемы (gen/markup/gran_ui_schema.cpp) / The embedded schema text (gen/markup/gran_ui_schema.cpp)
    extern const unsigned char GRAN_UI_SCHEMA[];
    extern const std::size_t GRAN_UI_SCHEMA_SIZE;
}

namespace gran::markup::internal
{
    struct ComponentScope;

    // Состояние построения одного документа / The build state of one document
    struct BuildContext
    {
        const LoadOptions& options;
        UiDocument& document;
        TokenMap tokens;
        std::size_t nodeCount = 0;
        // Развёртка компонента, тело которой строится сейчас (nullptr — разметка окна) / The component expansion whose body is being built now (nullptr — the window markup)
        const ComponentScope* scope = nullptr;
        std::size_t expansionDepth = 0;
        std::size_t expansionCount = 0;
    };

    // ---- markup_parse.cpp ----

    // Разбор текста «Берёстой» со схемой; ошибки → MarkupException / Parsing a text by Beresta with the schema; errors → MarkupException
    beresta::Document parseMarkupText(std::string_view text,
        const std::shared_ptr<const beresta::xsd::Schema>& schema = markupSchema());

    // Разбор файла; ошибка чтения → GranException(IO) / Parsing a file; a read error → GranException(IO)
    beresta::Document parseMarkupFile(const std::string& path);

    // ---- document_builder.cpp ----

    // Дерево UI из проверенного схемой DOM; DOM остаётся в документе живым / The UI tree from a schema-checked DOM; the DOM stays live in the document
    UiDocument buildDocument(std::shared_ptr<beresta::Document> dom, const LoadOptions& options);

    // ---- style_resources.cpp ----

    // <Resources>: тема, шрифты, стили / <Resources>: the theme, fonts, styles
    void readResources(const beresta::Element& resources, BuildContext& context);

    // ---- keyframes_resources.cpp ----

    // <Keyframes name><Frame at …/>…</Keyframes> в набор стилей документа / <Keyframes name><Frame at …/>…</Keyframes> into the document style set
    void readKeyframes(const beresta::Element& keyframes, BuildContext& context);

    // Все имена анимаций значения animation объявлены в <Keyframes>; иначе GranException(RESOURCE)
    // All animation names of an animation value are declared in <Keyframes>; otherwise GranException(RESOURCE)
    void checkAnimationNames(const style::PropertyValue& value, const BuildContext& context);

    // ---- window_spec.cpp ----

    // <Window>: параметры окна и наследуемые свойства для корня / <Window>: the window parameters and inherited properties for the root
    void readWindow(const beresta::Element& element, BuildContext& context);

    // ---- declarations.cpp ----

    // Один атрибут-свойство в набор; false — это не свойство стиля
    // One property attribute into a set; false — it is not a style property
    bool readDeclaration(const beresta::Element& element, const beresta::Attribute& attribute,
        style::PropertySet& set, BuildContext& context);

    // Атрибуты-свойства элемента в набор (остальные пропускаются) / The property attributes of an element into a set (others are skipped)
    void readDeclarations(const beresta::Element& element, style::PropertySet& set, BuildContext& context);

    // Дочерние <Hover>, <Pressed>... в объявления состояний / The <Hover>, <Pressed>... children into state declarations
    void readStates(const beresta::Element& element, style::DeclarationBlock& block, BuildContext& context);

    // Текст атрибута с подставленными $значениями темы / The attribute text with $theme values substituted
    std::string substituteTokens(std::string_view value, const BuildContext& context);

    // Ошибка значения → MarkupException с позицией элемента / A value error → MarkupException with the element position
    [[noreturn]] void throwAttributeError(const beresta::Element& element, std::string_view attribute,
        const std::string& message);

    // ---- data_resources.cpp ----

    // <Data name><Item …/>…</Data>: записи модели списка; уникальность имён проверила схема; <Variable> — переменная привязок / <Data name><Item …/>…</Data>: the list model records; the schema has checked the name uniqueness; <Variable> is a binding variable
    std::size_t readCount(const beresta::Element& element, std::string_view attribute, const std::string& text);

    void readDataSet(const beresta::Element& data, BuildContext& context);

    // ---- data_sources.cpp ----

    // <Data>: столбцы, записи <Item> или файл source (первая порция; остальное — подгрузчик) / <Data>: the columns, the <Item> records or the source file (the first portion; the rest is the fetcher)
    void readListData(const beresta::Element& element, BuildContext& context, DataSet& set);

    // <Tree>: вложенные <Item> или файл source / <Tree>: nested <Item>s or the source file
    void readTreeData(const beresta::Element& element, BuildContext& context, DataSet& set);

    // ---- data_items.cpp ----

    // Запись из атрибутов <Item> / A record from the <Item> attributes
    data::Record readRecord(const beresta::Element& item);

    // Узлы дерева из дочерних <Item> (рекурсивно) / The tree nodes from the child <Item>s (recursively)
    std::vector<data::TreeItem> readNodes(const beresta::Element& parent);

    // Столбцы таблицы из дочерних <Column name title type> / The table columns from the child <Column name title type>
    data::ColumnSet readColumns(const beresta::Element& parent);

    // ---- command_resources.cpp ----

    // <Command id text action key scope within enabled>; неверное сочетание — MarkupException с позицией
    // <Command id text action key scope within enabled>; a wrong shortcut is MarkupException with the position
    void readCommand(const beresta::Element& command, BuildContext& context);

    // ---- dom_helpers.cpp ----

    // Первый дочерний элемент или nullptr / The first child element or nullptr
    const beresta::Element* firstElementChild(const beresta::Element& element) noexcept;

    // Следующий соседний элемент или nullptr / The next sibling element or nullptr
    const beresta::Element* nextElementSibling(const beresta::Element& element) noexcept;

    // Значение атрибута или пустая строка / The attribute value or an empty string
    const std::string* findAttribute(const beresta::Element& element, std::string_view name) noexcept;

    // Значение открытого токена проверяется и без потребителей / Validate exposed tokens even without consumers
    void validateEditableToken(const beresta::Element& token);

    // Ошибка элемента → MarkupException с его позицией / An element error → MarkupException with its position
    [[noreturn]] void throwElementError(const beresta::Element& element, const std::string& message);

    // ---- node_builder.cpp ----

    // Узел UI и его поддерево / A UI node and its subtree
    std::unique_ptr<ui::Node> buildNode(const beresta::Element& element, BuildContext& context);

    // ---- node_children.cpp ----

    // Вид элемента по имени тега; false — это не элемент интерфейса (а состояние или шаблон) / The element kind by the tag name; false — it is not a UI element (but a state or a template)
    bool elementKind(std::string_view name, ui::ElementKind& kind) noexcept;

    // Элемент строит узел: элемент интерфейса без пространства имён или экземпляр компонента / The element builds a node: a UI element without a namespace or a component instance
    bool isUiElement(const beresta::Element& element);

    // Экземпляр компонента — элемент с пространством имён (<c:Card>) / A component instance is an element with a namespace (<c:Card>)
    bool isComponentInstance(const beresta::Element& element);

    // <Slot> тела компонента (без пространства имён) / A component body <Slot> (without a namespace)
    bool isSlotElement(const beresta::Element& element);

    // Дети-элементы узла и шаблон записи списка (<ItemTemplate>) / The element children of a node and the list record template (<ItemTemplate>)
    void buildChildren(const beresta::Element& element, ui::Node& node, BuildContext& context);
    std::unique_ptr<ui::Node> buildUiChild(const beresta::Element& element, BuildContext& context);

    // ---- node_bindings.cpp ----

    // Атрибут-выражение {…} (visible, enabled, checked, value, стиль) — в привязки узла; false — не выражение / An {…} expression attribute (visible, enabled, checked, value, a style) goes into the node bindings; false — not an expression
    bool readBindingAttribute(const beresta::Element& element, const beresta::Attribute& attribute, ui::Node& node);

    // Текстовые поля с выражениями — в привязки (поле пустеет до первого вычисления) / The text fields with expressions go into the bindings (the field is empty until the first evaluation)
    void readTextBindings(const beresta::Element& element, ui::Node& node);

    // ---- node_content.cpp ----

    // Атрибут содержимого (text, source, onClick...); false — это не атрибут содержимого
    // A content attribute (text, source, onClick...); false — it is not a content attribute
    bool readContentAttribute(ui::Node& node, std::string_view name, const std::string& value);

    // ---- node_events.cpp ----

    /*
    ** Атрибут события: on<Событие> и on<Событие>Capture (onPointerDown, onKeyDownCapture), on="своё:действие …";
    ** onDrop — и событие сброса узла, и зона файлов (content.onDrop). false — это не атрибут события.
    **
    ** An event attribute: on<Event> and on<Event>Capture (onPointerDown, onKeyDownCapture), on="custom:action …";
    ** onDrop is both the node drop event and the file zone (content.onDrop). false — it is not an event attribute.
    */
    bool readEventAttribute(ui::Node& node, std::string_view name, const std::string& value);

    // ---- node_finish.cpp ----

    /*
    ** Достройка узла по виду после детей: буквы доступа пунктов меню, полоса вкладок, кнопка «ещё» панели
    ** инструментов, ручка размера строки состояния, ручка разделителя.
    **
    ** Finishing a node by its kind after the children: the menu item access letters, the tab strip, the toolbar "more" button,
    ** the status bar size grip, the splitter handle.
    */
    void finishNode(const beresta::Element& element, ui::Node& node);

    // ---- data_grid_read.cpp ----

    // <DataGrid>: столбцы <GridColumn> и шаблоны ячеек, затем части таблицы (ui::buildDataGrid) / <DataGrid>: the <GridColumn> columns and the cell templates, then the table parts (ui::buildDataGrid)
    void readDataGrid(const beresta::Element& element, ui::Node& node, BuildContext& context);
    void readChart(const beresta::Element& element, ui::Node& node, BuildContext& context);
    void readGauge(const beresta::Element& element, ui::Node& node, BuildContext& context);

    // ---- data_grid_types.cpp ----

    // Способ сравнения столбца и тип значений для правки по имени из схемы (неизвестное — AUTO) / The column comparison and the value type for editing by the schema name (unknown — AUTO)
    ui::GridSortType gridSortType(std::string_view name) noexcept;
    ui::GridEditType gridEditType(std::string_view name) noexcept;

    // ---- tree_view_read.cpp ----

    // Атрибуты дерева у столбца (tree, indent, filterable); false — не они / The tree attributes of a column (tree, indent, filterable); false — not them
    bool readTreeColumnAttribute(std::string_view name, const std::string& value, ui::GridColumn& column);

    // Настройки <TreeView> (field, indent) / The <TreeView> settings (field, indent)
    ui::TreeViewOptions readTreeViewOptions(const beresta::Element& element);

    // Атрибут вида у TreeView читает readTreeViewOptions: здесь он только признаётся своим / A view attribute of TreeView is read by readTreeViewOptions: here it is only recognized as known
    bool isTreeViewAttribute(const ui::Node& node, std::string_view name) noexcept;

    // <TreeView>: части дерева после построения детей (ui::buildTreeView) / <TreeView>: the tree parts after building the children (ui::buildTreeView)
    void readTreeView(const beresta::Element& element, ui::Node& node);

    // ---- data_grid_options.cpp ----

    // Атрибуты вида таблицы (frozenColumns, reorderable, resizable, columnLayout, pinnedTop, pinnedBottom, editable, undoStack) / The table view attributes
    ui::GridOptions readGridOptions(const beresta::Element& element);

    // Атрибут вида у DataGrid читает readGridOptions: здесь он только признаётся своим (не свойство стиля) / A view attribute of DataGrid is read by readGridOptions: here it is only recognized as known (not a style property)
    bool isGridAttribute(const ui::Node& node, std::string_view name) noexcept;

    // ---- dock_attributes.cpp ----

    // Атрибуты DockHost (sizes) и DockPanel (title, dock, size, active, hidden); false — не они
    // The DockHost (sizes) and DockPanel (title, dock, size, active, hidden) attributes; false — not them
    bool readDockAttribute(ui::Node& node, std::string_view name, const std::string& value);

    // Живая раскладка панели или хоста — в атрибуты его элемента DOM / The live panel or host layout into its DOM element attributes
    void writeDockLive(const ui::Node& node, beresta::Element& element);

    // Имена атрибутов, сохраняемых без persist (раскладка панелей), через пробел; пусто — нет
    // The attribute names kept without persist (the panel layout), by spaces; empty — none
    std::string dockPersistNames(const ui::Node& node);

    // ---- tabs_attributes.cpp ----

    // Атрибуты вкладок документов у Tabs (closable, reorderable, overflowMenu, onClose, onReorder); false — не они
    // The document tab attributes of Tabs (closable, reorderable, overflowMenu, onClose, onReorder); false — not them
    bool readTabsAttribute(ui::Node& node, std::string_view name, const std::string& value);

    // ---- splitter_attributes.cpp ----

    // Атрибуты Splitter (position, minFirst, minSecond, collapse, fixed, collapsed); false — не они
    // The Splitter attributes (position, minFirst, minSecond, collapse, fixed, collapsed); false — not them
    bool readSplitterAttribute(ui::Node& node, std::string_view name, const std::string& value);

    // ---- icon_shape.cpp ----

    // Фигура <Icon data viewBox fillRule>; ошибка пути или viewBox — MarkupException с позицией элемента
    // The <Icon data viewBox fillRule> shape; a path or viewBox error is MarkupException with the element position
    void readIconShape(const beresta::Element& element, ui::Node& node);

    // ---- node_text.cpp ----

    // Текст тега по виду элемента; true — Text построен участками (его дети уже есть) / The tag text by the element kind; true — the Text is built from runs (its children exist already)
    bool readTagText(const beresta::Element& element, ui::Node& node, BuildContext& context);

    // Текст тега TextArea как есть, без первого перевода строки после открывающего тега (как у <textarea>)
    // The TextArea tag text as is, without the first line break after the opening tag (as for <textarea>)
    std::string fieldText(const std::string& text);
    // Текст и CDATA непосредственно внутри тега / Text and CDATA directly inside the tag
    std::string directText(const beresta::Element& element);

    // ---- text_runs_builder.cpp ----

    // Есть ли среди детей элемента Span (тогда Text строится участками) / Whether there is a Span among the element children (then the Text is built from runs)
    bool hasSpanElements(const beresta::Element& element) noexcept;

    // Участки Text по порядку: текст между Span — анонимные участки; пробелы схлопываются через границы
    // The Text runs in order: the text between Spans is anonymous runs; spaces collapse across the boundaries
    void buildRuns(const beresta::Element& element, ui::Node& text, BuildContext& context);

    // ---- live_dom.cpp ----

    /*
    ** Элемент узла для правки. DOM принадлежит документу и не константен; построитель читает его
    ** через const, поэтому ссылка в узле константна, а право менять элемент даёт только эта функция.
    ** nullptr — узел не из разметки.
    **
    ** The node element for editing. The DOM belongs to the document and is not const; the builder reads it
    ** through const, so the link in the node is const, and only this function gives the right to change the element.
    ** nullptr — the node is not from the markup.
    */
    beresta::Element* editableElement(const ui::Node& node) noexcept;

    /*
    ** Корень фрагмента (уже построенный в node) переходит из временного документа fragment в DOM
    ** родителя parent — перед <ItemTemplate>, как велит схема. Родитель не из разметки — ссылки узлов
    ** фрагмента обнуляются (временный документ умрёт вместе с элементами).
    **
    ** The fragment root (already built into node) moves from the temporary document fragment into the DOM
    ** of the parent — before <ItemTemplate>, as the schema requires. A parent not from the markup — the fragment
    ** node links are cleared (the temporary document dies together with the elements).
    */
    void keepFragment(beresta::Document& fragment, const beresta::Element& root, ui::Node& node, const ui::Node* parent);

    // ---- live_compare.cpp ----

    // Дети-элементы интерфейса (Stack, Button…) по порядку, без состояний и шаблона / The UI element children (Stack, Button…) in order, without the states and the template
    std::vector<const beresta::Element*> uiElementChildren(const beresta::Element& element);

    /*
    ** «Оболочка» элементов одинакова: имя, атрибуты, собственный текст (пробельный текст между детьми
    ** не в счёт) и дети, которые не элементы интерфейса (состояния, <ItemTemplate>). Различие только
    ** в детях-элементах интерфейса позволяет оставить узел и сравнивать дальше.
    **
    ** The element "shells" are the same: the name, the attributes, the own text (the whitespace text between children
    ** does not count) and the children that are not UI elements (the states, <ItemTemplate>). A difference only
    ** in the UI element children lets the node stay and the comparison go deeper.
    */
    bool sameShell(const beresta::Element& left, const beresta::Element& right);

    // Атрибуты совпадают по порядку, именам и значениям / The attributes match by order, names and values
    bool sameAttributes(const beresta::Element& left, const beresta::Element& right) noexcept;

    // ---- live_relink.cpp ----

    // Равные поддеревья (isEqualNode): узлы остаются, их ссылки переходят на элементы нового DOM
    // Equal subtrees (isEqualNode): the nodes stay, their links move to the new DOM elements
    void relinkEqual(ui::Node& node, const beresta::Element& previous, const beresta::Element& next, PatchPlan& plan);
}

#endif
