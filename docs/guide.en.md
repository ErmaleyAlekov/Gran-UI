# Gran UI — Guide


[Русский](guide.md) · **English**

← [Back to Description](../README.md)

## Table of Contents

1. [Quick Start](#quick-start)
2. [Window and Resources](#window-and-resources)
3. [Elements](#elements)
4. [Layout](#layout)
5. [Style Values](#style-values)
6. [Styles, Themes, and States](#styles-theme-and-states)
7. [Animations and Timers](#animations-and-timers)
8. [Text and Fonts](#text-and-fonts)
9. [Actions and API](#actions-and-api)
10. [Events](#events)
11. [Commands and shortcuts](#commands-and-shortcuts)
12. [Undo and redo](#undo-and-redo)
13. [Lists from data](#lists-from-data)
14. [Models: tables, trees, sorting, selection](#models-tables-trees-sorting-selection)
15. [DataGrid table](#datagrid-table)
16. [Binding expressions](#binding-expressions)
17. [Components](#components)
18. [Tabs, radio buttons, switches](#tabs-radio-buttons-switches)
19. [Pop-up Layers](#popup-layers)
20. [Window frame: menus, toolbars, status bar](#window-frame-menus-toolbars-status-bar)
21. [Embedded browser: WebView](#embedded-browser-webview)
22. [Accessibility](#accessibility)
23. [Platform: windows, files, icons](#platform-windows-files-icons)
24. [Windows and the program](#windows-and-the-program)
25. [Errors and Message Language](#errors-and-message-language)
26. [Custom window title bar](#custom-window-title-bar)

## Quick Start

`hello.xml`:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<Window title="Hello" width="420" height="220" background="#0f1117" color="#e6e8ee" fontSize="14">
  <Stack padding="24" spacing="12">
    <Text fontSize="20" fontWeight="600">Hello, Gran UI</Text>
    <Input id="name" placeholder="What is your name?"/>
    <Stack orientation="horizontal" spacing="12" align="center">
      <Button text="Greet" onClick="greet"/>
      <Text id="answer" color="#8b93a7"/>
    </Stack>
  </Stack>
</Window>
```

`main.cpp`:

```cpp
#include "gran/app/application.hpp"
#include <iostream>

// Button action: read the field and show the response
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
        answer->content.text = "Hello, " + name->content.text + "!";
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

How to build it — see [docs/building.en.md](building.en.md#integration-with-your-program). Ready-made markup for experiments
is in `samples/`, it is opened with `bin/gran_gallery <file.xml>`.

## Custom window title bar

The OS frame remains the default: `titleBar="system"`. For a custom title bar, set `titleBar="custom"`
on `<Window>` and draw the title and command buttons using ordinary elements:

```xml
<Window title="Example" titleBar="custom" width="800" height="500" minWidth="400" minHeight="240">
  <Stack>
    <Stack orientation="horizontal" windowRole="drag" height="40" align="center">
      <Text>My application</Text>
      <Box grow="1"/>
      <Button windowRole="minimize" text="−"/>
      <Button windowRole="maximize" text="□"/>
      <Button windowRole="close" text="×"/>
    </Stack>
    <Text>Window content</Text>
  </Stack>
</Window>
```

`drag` uses native moving, double click, Aero Snap and the title bar context menu. Alt+Space opens
the system menu. Inputs, buttons, WebViews and elements with `onClick` inside a drag region remain
interactive. Edges and corners resize with DPI awareness; maximized content stays within the monitor
work area. `resizable="false"` disables resizing and maximizing. On Windows 11, hovering over the
maximize role shows Snap Layouts when enabled in the OS. DWM supplies shadows and rounded corners;
Windows 10 may retain square corners. `windowRole="resize"` is a size grip: the element drags the bottom-right
window corner (it works in a window with the system frame too; the status bar `sizeGrip` is built this way).

Command roles work without `onClick` and support keyboard and screen reader input. An explicit
`accessibleName` overrides the localized command name. When maximized, the maximize role restores
the window. To change its icon, use `<Maximized opacity="…"/>` on child elements after other states.
The complete example with two icons and a search field is `samples/custom_window.xml`:
`bin/gran_gallery samples/custom_window.xml --d3d11 --debug`.

## Window and Resources

The document root is `<Window>`: `title`, `width`, `height` (default 800 × 600), `minWidth`, `minHeight`, `onClose`,
`kind`, `position` and `layout` (the "Windows and the program" section), as well as any styling attributes that children inherit
(`background`, `color`, `fontSize`, `fontFamily`).
Inside: an optional `<Resources>` and exactly one root interface element.

```xml
<Window title="Window" width="960" height="620">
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

Markup is validated by the built-in XSD 1.1 schema (`schemas/gran-ui.xsd`) directly during parsing. Unknown
attribute, incorrect color, reference to an undeclared style, duplicate `id`, `minWidth` greater than `maxWidth` or row number
in `Grid` outside the tracks — error with line number and path before the window creation.

## Elements

| Element | Purpose | Own attributes |
|---|---|---|
| `Stack` | Row or column of children (subset of flexbox) | `orientation`, `spacing`, `justify`, `align`, `wrap` |
| `Grid` | Grid of rows and columns | `rows`, `columns`, `rowSpacing`, `columnSpacing` |
| `Canvas` | Absolute positioning of children | children have `left`, `top`, `right`, `bottom` |
| `Box` | Empty rectangle (background, border, shadow) | — |
| `Scroll` | Scroll exactly one child | `direction="vertical\|horizontal\|both"` |
| `Text` | Text, can contain `Span` segments | `textWrap`, `textOverflow`, `maxLines`, `textAlign` |
| `Span` | Formatted text segment inside `Text` | font, `color`, `background`, `textDecoration`, `onClick` (link) |
| `Icon` | A vector icon: an SVG path or an `.svg` file, the color is `color` | `data`, `viewBox`, `fillRule`, `source` |
| `Image` | PNG or JPEG image | `source`, `fit="fill\|contain\|cover\|none"` |
| `Button` | Button with text or content | `text`, `onClick`, `popup` (the id of its menu or dialog) |
| `Input` | Single-line field | `value`, `placeholder`, `maxLength`, `password`, `readOnly`, `onChange`, `onSubmit` |
| `TextArea` | Multi-line field with wrapping and scrolling | `rows`, `submitKey="ctrlEnter\|enter"`, `maxHeight`, `onSubmit` |
| `CheckBox` | Checkbox | `text`, `checked`, `onChange` |
| `NumberBox` | Numeric field with step buttons | `min`, `max`, `value`, `step`, `onChange` |
| `Slider` | Slider | `min`, `max`, `value`, `step`, `onChange` |
| `RadioButton` | Radio button: one of a group is checked | `text`, `value`, `checked`, `group`, `onChange` |
| `Switch` | Switch (a check box with another look) | `text`, `checked`, `onChange` |
| `ProgressBar` | Progress bar | `min`, `max`, `value` |
| `Tabs` | Tabs: a header strip and the selected page | `value`, `onChange`, `Tab` pages (`text`, `value`) |
| `Popup` | Popup layer (hidden until shown) | — |
| `MenuItem` | Menu item in `Popup` or `MenuBar`; a nested `Popup` is a submenu | `text` (`_` before a letter is the access letter), `onClick`, `command`, `value` (for `ComboBox`) |
| `MenuBar` | The window menu bar: `MenuItem` items with submenus | Alt, F10, Alt+letter — [window frame](#window-frame-menus-toolbars-status-bar) |
| `ToolBar`, `ToolGroup` | A toolbar and a group in it; the tail goes into the "more" menu | `overflowMode` of the children |
| `Separator` | A separator in a toolbar (vertical) and in a menu (horizontal) | — |
| `StatusBar`, `StatusSection` | The status bar and its sections; announced to screen readers | `sizeGrip` |
| `Splitter` | Two panes and a draggable handle between them | `position`, `minFirst`, `minSecond`, `collapse`, `fixed`, `collapsed`, `onChange` |
| `Tabs` (documents) | Closable, reorderable tabs, the tab menu, tabs from a model | `closable`, `reorderable`, `overflowMenu`, `onClose`, `onReorder`, `items` |
| `DockHost`, `DockPanel` | Dockable panels at the edges around a center | `title`, `dock`, `size`, `active`, `hidden`, `onChange` |
| `Dialog` | Modal dialog in the window center | `closable` |
| `ComboBox` | Drop-down list with the selected value | `value`, `placeholder`, `onChange`, `MenuItem` items or `items` |
| `WebView` | A system browser page (optional, see [below](#embedded-browser-webview)) | `source` or HTML in the tag, `onMessage` |
| `ItemTemplate` | The look of one list record inside a container with `items` | exactly one element |

In a `NumberBox`, type a number with a decimal point and press Enter or move focus away. The field accepts numbers between `min` and `max`. Invalid input restores the last committed value. The ↑/↓ keys and the buttons on the right change the number by `step` and stop at the bounds. The default range is 0–100 and the default step is 1. Two-way `value` bindings and the `onChange` action receive committed changes.

Containers (`Stack`, `Box`, `Grid`, `Canvas`, `Button`, `Popup`, `Dialog`) and `ComboBox` accept `items="model"`
together with `<ItemTemplate>` — see [Lists from data](#lists-from-data).

Common attributes of all elements: `id`, `style`, `visible`, `enabled`, `tooltip`, `accessibleName`, `labeledBy` (see [Accessibility](#accessibility)), size, margin, and styling attributes. Attribute names are camelCase and identical for all elements.

### Input fields and forms

In `ComboBox editable="true"`, typing at the end completes the first matching item and selects the suffix. The next character replaces the selection. An exact label yields its associated option value and free text supplies its own value. Down opens the list. Escape clears a `SearchBox`. A `PasswordBox` masks its contents. In `Input mask="###-??"`, `#` accepts one ASCII digit, `?` one Unicode character, and a backslash escapes the following character. Type separators as part of the value.

`DatePicker` opens a calendar. `Calendar` displays the month inline. Use ‹ and › to change month and select a day for a YYYY-MM-DD value. In `TimePicker`, choose an hour followed by a minute. In `ColorPicker`, choose a swatch or type a `#rrggbb` color. In `RangeSlider`, `value` and `upper` hold the two endpoints. Drag the nearest thumb or use the arrows for the lower endpoint and Shift+arrow for the upper one. In `TagBox`, Enter adds a tag and its × button removes it. The `option` property holds the comma-separated tags.

`Form` loads an XML document and its XSD relative to the markup file. The `path` of a `Field` selects one leaf element or existing attribute such as `/profile/name` or `/profile/@age`. The initial document must satisfy the schema. Edits are validated against its facets and assertions. A message beside the field explains a rejection while the draft remains editable. The `required`, `readonly` and `relevant` attributes accept booleans and binding expressions. Read the form's string property `document` for the accepted XML and save it from the application. [Form and input controls example](../samples/forms.xml).

## Layout

Block model: `margin` (no collapsing) → `borderWidth` → `padding` → content. `width` and `height` are `auto`, pixels, or percentages; `minWidth`, `maxWidth`, `minHeight`, `maxHeight` are always respected. Spacing is written as in CSS: `padding="8"`, `"8 16"`, `"4 8 12 16"`.

**Stack.** `orientation="vertical\|horizontal"`, `spacing` — gap between children. `justify` distributes children along the main axis (`start`, `center`, `end`, `space-between`, `space-around`, `space-evenly`), `align` along the cross axis (`start`, `center`, `end`, `stretch`). Children have `grow`, `shrink`, `alignSelf`. `wrap="true"` wraps children to a new line. When shrinking vertically, a child does not become lower than its content (as `min-height: auto` in CSS): the room is given away by scrolls — `Scroll`, `DataGrid` and boxes with `overflow="hidden"` (this is also how to opt out of the minimum). Horizontally a child shrinks down to zero — a text wraps or is cut by an ellipsis.

**Grid.** Tracks are listed with commas: number (pixels), `auto`, `1fr`, `minmax(100, 1fr)`.

```xml
<Grid rows="auto, 1fr" columns="1fr, 1fr, 1fr" rowSpacing="20" columnSpacing="20">
  <Text gridColumnSpan="3">Full-width header</Text>
  <Box gridRow="1" gridColumn="0"/>
  <Box gridRow="1" gridColumn="1" gridColumnSpan="2"/>
</Grid>
```

Row and column numbers start from zero.

**Canvas.** Children are placed by `left`/`top`/`right`/`bottom`; `zIndex` changes the stacking order.

**Scroll.** Child larger than `Scroll` — scrollbars appear, the mouse wheel and thumb dragging work.

## Style Values

| What | Examples |
|---|---|
| Color | `#rgb`, `#rrggbb`, `#rrggbbaa`, `rgb(…)`, `rgba(…)`, `hsl(…)`, `transparent`, CSS names, `$token` |
| Background | color; `linear-gradient(135deg, #6d5dfc, #b05cff)`; `radial-gradient(…)`; `conic-gradient(…)` |
| Border Radius | `borderRadius="12"` or per corner `"12 12 0 0"` |
| Shadow | `boxShadow="0 10 30 rgba(0, 0, 0, 0.45)"`, multiple separated by commas, `inset` — inner |
| Transform | `transform="rotate(12deg) scale(1.05) translate(4, 0)"`, `transformOrigin` |
| Opacity and Blur | `opacity="0.8"`, `backdropBlur="24"` — blurring what is behind the element |
| Transition | `transition="background 0.15s ease, transform 0.1s cubic-bezier(0.2, 0, 0, 1)"` |
| Animation | `animation="pulse 0.8s ease-in-out infinite alternate"` — by `<Keyframes>` keyframes |
| Cursor | `cursor="pointer\|text\|default"` |

Lengths are in logical pixels: the engine automatically multiplies them by 1.5 on a screen with a 150% scale.
Colors and blending are in sRGB with premultiplied alpha, as in browsers.

## Styles, Theme, and States

Cascade, from weakest to strongest: engine defaults ← built-in theme (`schemas/default_theme.xml`) ← style
`style="name"` ← element attributes ← active states.

```xml
<Style name="primary" background="linear-gradient(135deg, #6d5dfc, #b05cff)" color="#ffffff">
  <Hover boxShadow="0 6 18 rgba(109, 93, 252, 0.45)"/>
  <Pressed transform="scale(0.98)"/>
  <Disabled opacity="0.5"/>
</Style>
<Style name="ghost" basedOn="primary" background="transparent" borderWidth="1"/>
```

- States: `Hover`, `Pressed`, `Focused`, `Checked`, `Disabled`, `DropTarget` (files are carried over an `onDrop` zone), `Open` (the layer of a menu item or a `ComboBox` is open), `Selected` (the record is marked by a selection model), `Current` (the current `DataGrid` cell). State change is smooth if the property
  has a `transition`; a state can also start an animation: `<Hover animation="wiggle 0.4s"/>`.
- `basedOn` inherits another style. The default theme sets styles with element names (`Button`, `Input`,
  `TextArea`, `CheckBox`, `NumberBox`, `Slider`, `RadioButton`, `Switch`, `ProgressBar`, `Tabs`, `TabBar`, `TabHeader`, `Tab`,
  `Scroll`, `Popup`, `MenuItem`, `Dialog`, `ComboBox`, `Tooltip`, `DataGrid`, `GridHeader`, `GridHeaderCell`, `GridRow`,
  `GridCell`) — a `Style` with the same name replaces them.
- Theme tokens (`<Token name="accent" value="#6d5dfc"/>`) are substituted into any value as `$accent`.
- `color`, `accentColor`, the font and the font size are inherited by children, as in CSS.

## Animations and Timers

**Transitions** (`transition`) smoothly change a property from its old value to a new one when the state or style changes. **Keyframe animations** play on their own — on load, when a state appears, infinitely, — like `@keyframes` in CSS.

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

- `<Keyframes name>` are declared in `<Resources>` before styles. A `<Frame at="0%…100%">` frame holds only animatable properties: `background` (color), `borderColor`, `color`, `accentColor`, `opacity`, `transform`, `boxShadow`, `borderRadius`. A property that is not in the 0% or 100% frame takes its usual value there (so `appear` above sets only the start). `easing` on a frame is the curve of the segment up to the next frame.
- `animation="name duration [curve] [delay] [repeats|infinite] [direction] [fill]"`, multiple — separated by commas, `none` — no animation. Direction: `normal`, `reverse`, `alternate`, `alternate-reverse`; fill: `none`, `forwards` (hold the last frame), `backwards` (first frame during the delay), `both`. Unlike CSS, the name always comes first.
- Animation starts when the name appears in the node's style (load, `setStyle`, state like `Hover`), and is removed when it disappears. A finished one does not repeat while the name stays in the style; to play it again, change the node's style to one without it, and then back in the next frame.
- Properties driven by an animation are not animated by transitions. Animations of hidden nodes (`visible="false"` on the node or ancestor: closed layer, another tab) do not trigger redraws and are at their proper place at once when shown.
- An undeclared name in `animation` is a load error with a line number. Gradients and transformations of different forms (`rotate` → `scale`) are not mixed: the value changes abruptly.

**Timers** — functions that the event loop calls in the UI thread:

```cpp
gran::TimerId tick = app.setInterval(0.05, ProgressTick{&app});   // every 50 ms
app.setTimeout(2.0, ShowHint{&app});                              // once after 2 seconds
app.clearTimer(tick);
```

- After triggering, the frame is redrawn; in idle, the thread sleeps until the deadline of the nearest timer. Accuracy — frame (around 16 ms with vsync) or event loop wake-up; period no less than 1 ms.
- A periodic timer calls the same function-object: its fields (e.g., counter) are saved between triggers. Missed triggers (thread was busy) are not caught up in a burst.
- A timer can be removed from its own handler; a timer set by a handler will not trigger until the next loop pass. Timers can only be set and cleared in the UI thread — a background thread does this through `post`.

Sample — `samples/animations.xml` (`gran_gallery samples/animations.xml`): rotation, pulse, color change, indeterminate progress, card appearance, hover animation; the progress bar and the seconds counter are driven by gallery timers.

## Text and Fonts

- Font: `fontFamily`, `fontSize`, `fontWeight` (100–900), `fontStyle="italic"`, `letterSpacing`, `lineHeight`.
  Windows system fonts are found by family name; a custom font file is added in the resources
  `<Font family="…" source="path.ttf" weight="…" italic="…"/>`. If there are no glyphs in the font (Chinese, Japanese) —
  the engine takes a fallback system font by itself.
- `textWrap="wrap|nowrap"`, `textAlign="start|center|end|justify"`, `textOverflow="ellipsis"`, `maxLines`.
- Styled text — `Span` segments inside `Text`; spaces collapse across segment boundaries, line breaks go through them:

```xml
<Text lineHeight="1.6">Normal, <Span fontWeight="700">bold</Span>,
  <Span fontStyle="italic">italic</Span> and <Span style="link" onClick="open">link</Span>.</Text>
```

- `Text` text and fields are selected by mouse (double-click — word) and keyboard (Shift+arrows, Ctrl+A),
  copied by Ctrl+C and through the context menu by right-click. The `password="true"` field shows dots and does not allow copying.

## Actions and API

Attributes `onClick`, `onChange`, `onSubmit` contain the name of the action. The application associates the name with a function:

```cpp
app.onAction("save", SaveAction{&app});   // the function receives the node that triggered the action
```

`onClick` — click or Enter/Space on a button, menu item, link. `onChange` — change in a field, checkbox,
switch, slider, choosing a radio button (the action of the checked one) or a tab (the action of `Tabs`). `onSubmit` — Enter in `Input`, `submitKey` key in `TextArea`.

Class `gran::Application` (`gran/app/application.hpp`):

| Method | What it does |
|---|---|
| `Application(AppOptions)` | `debugLayer` — D3D12 debug layer, `vsync`, `exitAfter` — exit after N seconds |
| `loadFile(path)` / `loadString(markup)` | Load and validate markup, build the window |
| `onAction(name, function)` | Bind an action name from the markup to a C++ function |
| `onEvent(name, function)` | A markup event handler (`onPointerDown="name"`…), the function gets the node and the `UiEvent` |
| `addEventListener(node, type, function, capture)` / `removeEventListener` | A node event listener from code |
| `dispatchEvent(node, type, string)` | A custom event: capture → target → bubbling; `false` — cancelled |
| `capturePointer(node)` / `releasePointer(node)` | The pointer capture until the button release |
| `find(id)` | Find a node by `id` (or `nullptr`) |
| `setStyle(node, name)` | Change the named style of a node |
| `append(parent, node)` / `remove(node)` | Insert a node (e.g., a copy of the template `ui::cloneTree`) / remove |
| `appendMarkup(parent, "<Stack>…</Stack>")` | Insert a markup fragment (the same schema, the document styles and theme) |
| `markupAttribute(node, name)` / `setMarkupAttribute(node, name, value)` / `removeMarkupAttribute` | A node attribute in the live markup: read / write with the schema check and a node rebuild / remove |
| `saveMarkup()` / `saveMarkupFile(path)` | The live window markup as XML (with the edits, insertions and removals) |
| `model(name)` / `itemOf(node)` | The list model of `items="name"` / the record a node belongs to |
| `onWebMessage`, `postWebMessage`, `navigate`, `loadHtml` | The embedded `<WebView>` browser |
| `focus(node)` | Pass keyboard focus |
| `showPopup(layer, anchor)` / `showPopupAt(layer, point)` / `hidePopup(layer)` | Popup layers |
| `showToast(owner, message, milliseconds = 4000)` | A passive notification in the owner’s window. A new message replaces the previous one. In XML use `onClick="gran:showToast:id:Message"`. |
| `showDialog(dialog)` / `hideDialog(dialog)` | Modal dialog |
| `selectOption(comboBox, value)` | Select a `ComboBox` item from code (without `onChange`) |
| `selectTab(tabs, value)` | Select a `Tabs` page from code (without `onChange`) |
| `setValue(node, number)` / `setChecked(node, yes/no)` | The number of a `ProgressBar`/`Slider`/`NumberBox`, the mark of a `CheckBox`/`Switch`/`RadioButton` (without `onChange`) |
| `post(task)` | Execute a function in the UI thread (safely from any thread) |
| `runTask(work, done, progress)` / `cancelTask(id)` | A background task in the thread pool, the outcome and the progress — on the UI thread |
| `setTimeout(seconds, function)` / `setInterval(seconds, function)` / `clearTimer(id)` | Timers on the UI thread |
| `openWindow(path[, options])` / `openWindowString(markup[, options])` / `closeWindow(node[, result])` | One more window (an owner, modality, `onClosed`) / close the node window |
| `openFileDialog(options, multiple)` / `saveFileDialog` / `folderDialog` | The system file dialogs |
| `onFileDrop(name, function)` | Files dropped onto an element with `onDrop="name"` (nodes — the `drop` event, see «Events») |
| `run()` | Event loop until the main window is closed; returns the exit code |

Node `gran::ui::Node` (`gran/ui/node.hpp`) stores the element kind, `id`, the content `content` (`text`, `value`,
`checked`, `placeholder`…) and computed style. After changing the content from code, the node is marked
`ui::markDirty(node, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT)`: the engine re-lays out and repaints only what is needed.

**Templates.** A repeated block of the same look is better described as a list from data (the section below).
If a block is assembled in a more complex way (like a Markdown answer in `examples/chat/`), it can be inserted as a markup
fragment with `appendMarkup`, or a hidden sample can be copied with `ui::cloneTree` and inserted with `append`.

**Background threads.** Access to nodes can only be made from the UI thread. A network or computation thread
passes the result through `app.post(task)` — the task will be executed in the event loop, and the window will
wake up itself.

## Events

In addition to actions (`onClick`, `onChange`), any element has events, similar to those in a browser's DOM. The handler receives the node and the `ui::UiEvent` (`gran/ui/ui_event.hpp`) and can stop it or prevent the default engine action.

```xml
<Stack id="board" onKeyDownCapture="hotKeys">
  <Box id="pad" onPointerDown="padDown" onPointerMove="padMove" onWheel="padWheel" onContextMenu="padMenu"/>
</Stack>
```

```cpp
app.onEvent("padMove", [](gran::ui::Node& pad, gran::UiEvent& event) {
    // event.local — point in the pad's coordinate system (with its transform), event.position — window point
});
app.onEvent("padMenu", [&](gran::ui::Node&, gran::UiEvent& event) {
    event.preventDefault();                                   // no built-in "Copy / Paste" menu
    app.showPopupAt(*app.find("myMenu"), event.position);
});
```

**Propagation.** The event travels from the root to the target (capture phase, attributes with the `Capture` suffix), then at the target itself and back to the root (bubble phase). `event.stopPropagation()` stops the path (current node handlers are still called), `stopImmediatePropagation()` — immediately. `event.target` — the node to which the event is addressed, `event.current` — the node whose handler is called, `event.phase` — phase. The path is collected before delivery; if the handler removes nodes (`remove`, list model editing), delivery and the default action are stopped.

| Event | Attribute | Target | Cancellation (`preventDefault`) |
|---|---|---|---|
| `keyDown` / `keyUp` | `onKeyDown` / `onKeyUp` | focused node, if none — top layer or root | `keyDown`: Tab, field editing, Enter/Space, arrows and **characters** of this key |
| `pointerDown` / `pointerUp` | `onPointerDown` / `onPointerUp` | node under the mouse or capturing the pointer | press: focus, selection, slider, context menu; release: `onClick` and `doubleClick` |
| `pointerMove` | `onPointerMove` | the same | mouse selection, slider, sub-menu |
| `pointerEnter` / `pointerLeave` | `onPointerEnter` / `onPointerLeave` | each node entering the mouse chain or leaving it | — (do not bubble) |
| `doubleClick` | `onDoubleClick` | node under the mouse (after the second release) | — |
| `wheel` | `onWheel` | node under the mouse | scrolling |
| `focus` / `blur` | `onFocus` / `onBlur` | receiving / losing focus | — (do not bubble; `related` — second node) |
| `contextMenu` | `onContextMenu` | right-click, menu key, Shift+F10 | built-in text and field menu |
| `cellEdit` | `onCellEdit` | the `DataGrid` cell whose edit is being written (`event.cell`) | writing the value: the editor stays with `<Invalid>` ([cell editing](#cell-editing)) |
| custom | `on="name:action …"` | `Application::dispatchEvent` | by application agreement |

Non-cancelable events (`pointerEnter/Leave`, `focus/blur`, `dragEnter/Leave`, `dragEnd`) ignore `preventDefault`. Notifications `focus`, `blur`, `pointerEnter`, `pointerLeave` arrive after the built-in window event handling (order as in the browser: `pointerDown`, `blur`, `focus`, `pointerUp`, `onClick`). Keys — `event.key` (`platform::Key`: letters A–Z by physical key, digits, F1–F12, arrows…), name — `platform::keyName(key)` («A», «Enter», «ArrowLeft», «F5»), modifiers — `event.modifiers`.

**Handlers.** The name from the attribute is first searched among `onEvent`, then among `onAction` (the function receives only the node) and built-in commands: `onDoubleClick="gran:maximize"`, `onPointerDown="gran:capturePointer"` work without code. From the code — node listeners:

```cpp
gran::ListenerId id = app.addEventListener(*app.find("list"), "keyDown", handler, /*capture*/ true);
app.removeEventListener(*app.find("list"), id);   // listener goes away with the node
```

**Custom events.** `app.dispatchEvent(node, "itemChosen", "string")` follows the same path; markup catches it with the attribute `on="itemChosen:pickItem"`. The result is `false` if the handler called `preventDefault`. Thus, the element reports "upwards", not knowing who is listening to it (example: the "Reset Board" button in `samples/events.xml`).

**Pointer capture.** `app.capturePointer(node)` (or `gran:capturePointer` in markup) directs mouse events to the node, wherever the mouse is, until the button is released or `releasePointer(node)` — this is how custom sliders, size change handles, and drawing are written.

### Dragging nodes

```xml
<Stack items="todo" acceptDrop="task" onDrop="moveTask">
  <ItemTemplate>
    <Box style="card" draggable="true" dragFormat="task" dragData="{title}" onDoubleClick="flipTask">…</Box>
  </ItemTemplate>
</Stack>
```

A node with `draggable="true"` starts dragging when the mouse, with a button pressed, moves more than 4 pixels. Data — format `dragFormat` (default `node`) and string `dragData` (default `id`, in templates — substitutions `{field}`); `event.drag` in `dragStart` can change them, `preventDefault` — cancel dragging. Zone — the nearest node to the mouse with `acceptDrop`, in which the format exists (`*` — any); the source subtree is not a zone. The zone receives `dragEnter`, `dragOver` (cancellation — "not here"), `dragLeave` and `drop` (`event.related` — the dragged node), the source — `dragStart` and `dragEnd` (`event.dropped`). While dragging, the source is in the `<Dragging>` state, the agreeing zone — in `<DropTarget>`, the cursor is "move" or "not allowed"; Esc and window focus loss cancel it. `onDrop` in the same zone also accepts files from the Explorer (`onFileDrop`). A typical `drop` handler transfers the list model record:

```cpp
app.onEvent("moveTask", [&](gran::ui::Node& column, gran::UiEvent& event) {
    gran::ItemRef item = app.itemOf(*event.related);
    gran::data::Record record = item.model->at(item.index);
    item.model->remove(item.index);                    // the card node is deleted by binding
    app.model(column.content.items).append(record);
});
```

Complete example — `gran_gallery samples/events.xml` (handlers — `examples/gallery/gallery_board.cpp`).

## Commands and shortcuts

A `<Command>` (similar to `QAction` in Qt) is a single action for a button, menu item, and key combination.
Elements reference it via the `command` attribute; a disabled command disables all of them and stops responding to the keyboard.

```xml
<Resources>
  <Command id="saveDoc" text="Save" key="Mod+S" action="save"/>
  <Command id="refresh" text="Refresh" key="F5 Mod+R"/>
  <Command id="deleteNote" text="Delete" key="Del" scope="focus" within="notes" action="deleteNote"/>
  <Command id="quit" text="Exit" key="Mod+Q" action="gran:close"/>
</Resources>
…
<Button command="saveDoc"/>                          <!-- the "Save" label comes from the command -->
<Popup id="fileMenu">
  <MenuItem command="saveDoc"/>                      <!-- "Ctrl+S" on the right -->
  <MenuItem command="quit"/>
</Popup>
```

| Attribute | Value |
|---|---|
| `id` | command name (unique together with `id` of window elements) |
| `action` | action (`onAction`, `gran:…`); without it — action with the name `id` |
| `text` | label for buttons and menu items that do not have their own |
| `key` | combinations separated by spaces: modifiers `Mod` and `Ctrl` (Ctrl on Windows and Linux, Cmd on macOS), `Shift`, `Alt`, `Meta` joined with `+` and a key such as `S`, `F5`, `Enter`, `Del`, `Esc`, `Left`, `PgUp`, or `Insert` (case-insensitive). `Meta` means the Windows key, Super on X11, or physical Control on macOS. System-reserved combinations might not reach the application. |
| `scope` | `window` (by default) — in its own window; `focus` — while focus is inside the element `within`; `global` — in all program windows |
| `enabled` | `false` — command and its elements are disabled |

**Who receives the key.** First `keyDown` goes to the handlers (one cancelled with `preventDefault` never reaches the commands), then a command is looked up: the `focus` scope commands whose `within` contains the focus (the deepest one first), then the `window` and `global` ones of its window, then the `global` ones of the other windows. Commands do not intercept what the focused element does itself: in an input field — typing and editing (everything without Ctrl and Alt, except F1–F12; Ctrl+A/C/X/V/Z/Y, Ctrl+arrows, Home/End, Backspace/Delete; Ctrl+Alt — this is AltGr), on buttons, checkboxes, and sliders — arrows, space, and Enter, on selected text — Ctrl+A/C; Tab always transfers focus. When a menu or list is open, commands do not trigger, when a modal dialog is open — only `focus` commands inside it. Shortcuts work within the program, not system-wide. The triggered command consumes the key (its characters do not appear in the field).

**Execution.** The action receives the node: for a button and menu item — themselves, for a combination — the node in focus (without focus — the root of the window). Command labels are received only by elements without their own `text` and without children (an icon button remains without a label); the label of the first combination is visible on the right in the menu item and is available to screen readers (UIA AcceleratorKey property). The schema forbids `command` and `enabled` on one element: the command sets whether it is enabled.

```cpp
app.onAction("save", [&](gran::ui::Node& from) { /* … */ });
app.setCommandEnabled("saveDoc", false);   // button, menu item, and Ctrl+S are disabled
app.commandEnabled("saveDoc");             // false
app.runCommand("refresh");                 // execute from code; false — no such command or disabled
```

`setCommandEnabled` acts on all windows, survives a markup reload and applies to the windows opened later (can be called before `loadFile`). In the markup, the same operations — `gran:runCommand:id`, `gran:enableCommand:id`, `gran:disableCommand:id`. A button from another window can reference a command `scope="global"` from the main window.
Complete example — `gran_gallery samples/commands.xml` (actions — `examples/gallery/gallery_commands.cpp`).

## Undo and redo

**In fields.** Every `Input` and `TextArea` has its own edit history: Ctrl+Z undoes, Ctrl+Y and Ctrl+Shift+Z
redo; the same "Undo" and "Redo" items are in the field context menu (disabled when there are no steps).
Typing in a row is one step (as in browsers and Qt), so are Backspace in a row and Delete in a row. A new step
starts after a caret move (the mouse, arrows, Home/End, Ctrl+A), a typing pause longer than a second, pasting,
cutting, erasing a selection and a new line. Undo restores the text and the selection as they were before the edit
and calls `onChange` like an ordinary edit. A field history holds 100 steps; a text set from code (`gran_app_apply`,
a list record, a reload, assigning `content.text`) resets it. `undo="false"` on a field — the edits are not
recorded at all (a field whose text the code drives).

**In the program.** For your own actions (delete a note, move a shape) there are application undo stacks
(as `QUndoStack`): a step is pushed already done, undo and redo call its handlers.

```cpp
std::string removed = notes.take(index);              // the action is done
app.pushUndo([&, index, removed] { notes.insert(index, removed); },   // undo
             [&, index] { notes.take(index); });                     // redo
app.undo();                     // or <Command action="gran:undo"/>; false — nothing to undo
app.undoStack().setClean();     // the document is saved
app.onUndoChanged([&](const std::string& stack, const gran::UndoStack& state) {
    showTitle(state.isClean() ? name : "* " + name);  // an own function: "*" — unsaved changes
});
```

```xml
<Command id="undo" text="Undo" key="Mod+Z" action="gran:undo"/>
<Command id="redo" text="Redo" key="Mod+Y Mod+Shift+Z" action="gran:redo"/>
<Command id="undoLayer" key="Mod+Alt+Z" action="gran:undo:layers"/>   <!-- an own stack "layers" -->
```

Commands with the `gran:undo`, `gran:redo` action (`:name` — an own stack) are enabled and disabled by the stack
themselves — they need no `setCommandEnabled`. Stacks are created on the first access, `""` is the main one.

**The field and the program together.** `gran:undo` and `gran:redo` without a stack name work with the edited field
of the window first — as Ctrl+Z in it: "Edit → Undo" with the focus in a field undoes the typing, and when the field has
nothing to undo — a program step. The edited field is the focused field or the field the menu was opened from. Buttons
with `command` or `popup` (a toolbar, a menu button) do not take the focus from the field on a click, as in desktop
programs; Tab moves the focus to them as usual. The enabled state of these commands takes the field into account too.
Named stacks (`gran:undo:name`), as well as `app.undo()` and `gran_app_command("undo")` from code, work with the
program stack only.

| Operation | Meaning |
|---|---|
| `undoStack(name)` | The stack (`gran::UndoStack`): `push`, `undo`, `redo`, `canUndo`, `canRedo`, `isClean`, `setClean`, `clear`, `count`, `index`, `setLimit` (0 — no limit) |
| `pushUndo(undo, redo, name)` | Record a done action as a pair of handlers |
| `undo(name)`, `redo(name)` | The same as `gran:undo[:name]`, `gran:redo[:name]` |
| `onUndoChanged(handler)` | Called after every change of any stack (a step, undo, redo, `setClean`, `clear`) |
| `gran:clearUndo[:name]`, `gran:setUndoClean[:name]`, `gran:setUndoLimit:name:N` | The same operations from markup and the C ABI |

An own merging step is a `gran::UndoStep` descendant (`gran/undo/undo_stack.hpp`): `mergeId()` ≥ 0 and
`mergeWith(next)` absorbs the next step of the same kind until merging is interrupted (`breakMerge`, undo, redo,
`setClean`; steps do not merge on the clean position). The limit drops the oldest steps; if the clean position
went away with them, `isClean()` will not come back to it. A step handler does not call `undo`/`redo` of its own stack,
and the steps recorded during undo are ignored (the change is a consequence of undo, not a new edit).
The stacks survive a markup reload — steps find nodes by id (`app.find`) instead of keeping pointers.
Example — `gran_gallery samples/commands.xml` (notes: deleting and adding are undoable, "*" in the title).

## Lists from data

The markup describes the appearance of one record, the data lives inside the engine's model — the code does not need to build nodes:

```xml
<Resources>
  <Data name="contacts">                       <!-- initial data (can also be from code) -->
    <Item name="Anna" mail="anna@example.org"/>
    <Item name="Boris" mail="boris@example.org"/>
  </Data>
</Resources>
...
<Stack items="contacts" spacing="8">
  <Text>Contacts</Text>                       <!-- own children remain first -->
  <ItemTemplate>
    <Stack style="row" tooltip="{mail}" onClick="openContact">
      <Text fontWeight="600">{name}</Text>
      <Text>Email: <Span color="#2563eb">{mail}</Span></Text>
    </Stack>
  </ItemTemplate>
</Stack>
```

```cpp
gran::data::ListModel& contacts = app.model("contacts");
contacts.append({{"name", "Vera"}, {"mail", "vera@example.org"}});   // + copy of the template
contacts.set(0, "name", "Anna S.");                                  // only this text changes
contacts.remove(1);                                                  // one copy is removed

// in the openContact action handler:
gran::ItemRef item = app.itemOf(node);              // item.model == &contacts, item.index — record number
```

- Substitutions `{field}` work in `text`, `placeholder`, `source`, `tooltip`, `accessibleName`, and in tag text (including
  in `Span`). `{{` and `}}` — the braces themselves; if the field does not exist in the record, it gives an empty string.
- Model editing changes only the affected copies: insertion and deletion — their own nodes, field change — only texts
  with substitutions. Focus, selection, and scrolling of other records are preserved.
- Record — strings (`gran::data::Record`: field name → text); the format of values is determined by the application.
- `<Data>` replaces the model's contents on loading; the model can be populated before loading the markup.
- Lists can be nested (template inside template), but the nested list is linked to the model by name — common
  for all records.
- The model changes only in the UI thread; the background thread passes data through `app.post`.
- **A long list** — `virtual="true"` on a `Stack` with `items` inside a `Scroll`: copies are built only for the records near
  the visible area (plus 8 on each side), two spacers replace the rest. A list of 100,000 records is built in a fraction
  of a millisecond and scrolls at ~1 ms per frame. Records may have different heights: the size of every record that has
  been on screen is remembered, and the ones not seen yet take the average size of the measured ones — the scroll bar
  gets more precise while scrolling, and the visible rows do not jump meanwhile (the scroll anchor).
  Copies outside the window do not exist: `app.find` and `itemOf` see only the records in the window, and the state inside
  a copy (selection, focus) is lost when its record leaves the window.
- `gran_snapshot` builds lists from `<Data>` without a window — the list frame is checked without the program
  (example — `samples/lists.xml`).

Markup fragment during operation — `app.appendMarkup(parent, "<Stack>…</Stack>")`: one root element,
validation by the same schema, styles `style="…"` and theme values `$name` — from the document. Error — `MarkupException`
with position inside the fragment; the tree does not change.

**Live document.** The markup is not thrown away after loading: its DOM stays in the window, and the nodes know their elements.
So an attribute can be changed "in the file" right at run time — `app.setMarkupAttribute(*app.find("sidebar"),
"width", "320")`: the edit is checked by the schema (an error is `MarkupException`, everything stays as it was), the node is rebuilt,
and the field texts, check marks, selected tabs and scrolling inside it are kept. `app.saveMarkup()` returns the window markup
with the edits, `appendMarkup` insertions and `remove` removals — it can be saved and loaded on the next
launch. Reloading the file (`reload`, `--watch`) became partial too: only the changed branches are rebuilt,
and the typed text and the focus are not lost. Details are in the [API](api.en.md#live-document).

## Models: tables, trees, sorting, selection

A list from `<Data>` is just one type of model. In addition, in `<Resources>` (after styles, before `<Variable>`), tables, trees, and views on top of them are declared; all of them live in the core, are visible to expressions `{…}` and code by name. All model names are in one namespace: `orders` cannot be both a list and a tree at the same time.

```xml
<Data name="orders" source="data/orders.json" select="orders" fetch="20">  <!-- JSON: custom parser, portions of 20 -->
  <Column name="sum" title="Sum" type="number"/>                           <!-- table: column descriptions -->
  <Field name="client" path="client.name"/>                                  <!-- field from nested object -->
  <Field name="sum" path="sum"/>
</Data>
<SortFilter name="visible" source="orders" sort="sum:number desc, client"
            filter="contains(@client, $query)"/>                             <!-- proxy: order and filter -->
<Selection name="sel" model="visible" mode="extended"/>                      <!-- row selection of proxy -->
<Tree name="org" source="data/org.xml" select="/org/dept" children="dept"/>  <!-- XML streamed (SAX) -->
<TreeList name="orgRows" tree="org" expanded="1" sort="name"/>               <!-- tree as rows for lists -->
<Variable name="query"/>
...
<Scroll grow="1">
  <Stack items="visible" selection="sel" virtual="true">
    <ItemTemplate>
      <Stack style="row"><Text>{client}</Text><Text>{sum}</Text></Stack>
    </ItemTemplate>
  </Stack>
</Scroll>
<Text>Selected {$sel.count} for a total of {sum(sel/Item/@sum)}</Text>
```

- **`<Data>`** — list; with `<Column name title type>` it is a table (type `text|number|date|boolean` — hint for future DataGrid, records are still rows). Records are `<Item>` or file `source` (path from the markup file).
- **XML source** is parsed by Beresta SAX without a DOM of the whole file: `select` — steps `/name`, `//name` and `*` (without `/` at the beginning — like `//`), the found element is built into a small DOM of the record, and paths `<Field path>` — already full XPath 1.0 relative to it (`@price`, `title`, `sum(line/@qty)`). Without `<Field>` fields — record attributes and simple child elements. **JSON** — custom parser (RFC 8259, `\uXXXX`, surrogate pairs): `select` — dot separated names to the array of records, nested objects are expanded into fields `client.name`, arrays inside the record are skipped. A file error is a markup loading error with the place in the file (`DataException`: file, line, column).
- **Lazy loading** — `fetch="N"`: immediately N records, subsequent portions — when the virtual list window reaches the end (or `model.fetchMore()` from the code). JSON continues to read the file from the stopping point; XML is parsed in a worker thread, which waits for the next request after each portion — no more than a portion in memory, and the result does not depend on the scheduler. From the code — own `data::ListFetcher` (`model.setFetcher`).
- **`<SortFilter source sort filter>`** — proxy over any list (and over another proxy): keys «field[:text|number|natural] [asc|desc]» comma separated (text — case-insensitive, `natural` — «file2» before «file10»), filter — XPath expression by record with variables `$name`; changing a variable recalculates the filter itself. The proxy handles source edits point by point: a new record is inserted in its place, a field edit rearranges the row (its copy in the list moves, not rebuilt). A write through the proxy (two-way binding in the template) goes to the source.
- **`<Tree>`** — tree: nested `<Item>` or file (`children` — name of the XML element or JSON member with children).
  **`<TreeList tree expanded sort filter>`** shows expanded nodes in a row — this is a regular list for `items="…"`.
  In the template — `$depth`, `$expanded`, `$hasChildren`; `onClick="gran:toggle"` (`gran:expand`, `gran:collapse`)
  on an element of the row expands it. Sorting — among siblings; filter leaves matching nodes and all their ancestors
  (ancestors are expanded when the filter changes).
- **`<Selection model mode>`** — selection (`none|single|multi|extended`). Container with `selection="…"` accepts focus:
  click selects (Ctrl — add, Shift — range), arrows, Home/End, PageUp/PageDown move the current record
  (Shift — range, Ctrl — without changing marks, Ctrl+Shift — a range keeping the former marks), space marks, Ctrl+A — all; for a flat tree, arrows
  right/left expand and collapse. The copy of a marked record gets the style state `<Selected>`;
  in the template — `$selected` and `$current`; in expressions — `$sel.current` (number, -1 — none), `$sel.count` and element
  `sel/Item` with copies of selected records. Marks follow records when inserting, deleting, and sorting;
  in a tree the marks of a collapsed branch are kept and come back on expansion (the hidden ones are not in `$sel.count`),
  the current record moves to the parent on collapse; a click without Ctrl and `clear` drop the hidden marks too.
- Expressions see a tree as nested `Item`s (`count(org//Item)` — all nodes), proxy and `TreeList` — as lists.

From code:

```cpp
gran::data::TreeModel& org = app.tree("org");
gran::data::NodeId sales = org.append(org.root(), {{"name", "Sales"}});  // node number is stable
org.setLazy(sales, true);                         // children will load on first expansion (setFetcher)
app.createProxy("cheap", "orders").setSort(gran::data::parseSortKeys("sum:number"));
app.setFilterExpression("cheap", "number(@sum) < 1000");
gran::data::SelectionModel& sel = app.createSelection("pick", "cheap");
sel.activate(0, false, false);                    // like a click
gran::data::SourceSpec spec;                      // file loading from code
spec.path = "export.xml"; spec.select = "/rows/row"; spec.fetch = 500;
app.loadData("rows", spec);
```

`ItemRef` (`app.itemOf(node)`) now points to `data::ListSource` — the common interface of a storage, a proxy and a
flat tree, plus the list selection model. Code that removed a record through `item.model->remove(…)` casts the
pointer to `data::ListModel*` (`dynamic_cast`) or works with `app.model(name)`. Example — `samples/models.xml`.

![Models: a tree from XML, a table from JSON with sorting and selection](images/models.png)

## DataGrid table

`<DataGrid>` shows a list of records as a table: the header row, the rows are the records of the `items` model (a storage,
a `<SortFilter>` proxy or a flat tree), the columns are `<GridColumn>`. The engine builds the table parts: the header row,
the scroll and the row list. The rows are virtual (as `virtual="true"` of a list, 2.2.1): only the visible records have
copies, the rows may differ in height; `virtual="false"` — all rows at once.

```xml
<SortFilter name="visibleOrders" source="orders" sort="number:number"/>
<Selection name="orderSel" model="visibleOrders" mode="extended"/>
...
<DataGrid items="visibleOrders" selection="orderSel" grow="1">
  <GridColumn field="number" title="No." width="64" textAlign="end"/>
  <GridColumn field="client" title="Client" width="1fr" minWidth="160"/>
  <GridColumn field="city" title="City" width="auto" maxWidth="180"/>
  <GridColumn field="status" title="Status" width="130">
    <CellTemplate><Text style="badge">{status}</Text></CellTemplate>
  </GridColumn>
</DataGrid>
```

- **Column:** `field` is the record field (the cell text and the sort key), `title` is the header. `width` is a grid track:
  a number (px), `auto` — by the widest content of the header and the shown rows (it does not narrow while scrolling, so that
  the rows do not "jump"), `1fr` — a share of the rest (the default), `minmax(…, …)`; `minWidth` and `maxWidth` bound
  the result. A share is not widened by the content: a long value is cut by an ellipsis. The text properties on `<GridColumn>`
  (`textAlign`, `color`, `fontWeight`…) apply to the field cell text; `textAlign` aligns the header too.
- **Own cell** — `<CellTemplate>` with one element, `{field}` placeholders and `{…}` expressions, as `<ItemTemplate>`.
- **Selection** — `selection="…"` (a model of the same list): a click and the up/down arrows, PageUp/PageDown,
  Ctrl+Home/Ctrl+End move the current row by the `<Selection>` rules; the left/right arrows, Home/End — the **current
  cell** in the current row (the `<Current>` style state, an accent color frame in the theme). A click on a cell makes
  its column current too.
- **Sorting** — a click on a header (or Enter and space on a focused header) when `items` is a `<SortFilter>` proxy:
  ascending, a repeated one — descending; the proxy keys are replaced by one key of the column. The comparison is `sortType`
  (`text|number|natural`), by default by the source `<Column type>`; `sortable="false"` — the column is not sortable.
  The sorted column has an arrow and the `<Checked>` header state; the initial proxy sort is marked by an arrow too.
  The selection follows the records. Without a proxy a header click does nothing.
- **Style** — the theme styles `DataGrid`, `GridHeader`, `GridHeaderCell` (`Hover`, `Pressed`, `Focused`, `Checked`),
  `GridRow` (`Hover`, `Selected`), `GridCell` (`Current`); an own `<Style>` with such a name replaces the theme style.
- A table is a box scrolled both ways: its size is not above the room the parent gives (usually
  `grow="1"`); columns wider than the table scroll sideways (the scroll bar, Shift+wheel, a touchpad). The current column
  chosen by the arrows, Home or End is scrolled into the visible part.

### Column width, order and freezing

```xml
<DataGrid id="orders" items="visibleOrders" selection="orderSel" grow="1"
          frozenColumns="1" pinnedTop="bigOrders" pinnedBottom="totals">
  <GridColumn field="number" title="№" width="64" resizable="false"/>
  <GridColumn id="who" field="client" title="Client" width="1fr"/>
  ...
</DataGrid>
```

- **Width by mouse:** the edge of the header (cursor ↔) drags the column width — it becomes pixel-based, within `minWidth`/`maxWidth` and not less than 24 px; a double-click on the edge — width by content (`auto`). From the keyboard: on the header in focus, Shift+←/→ — by 10 px. `resizable="false"` on the column or the table disables it.
- **Order:** the header is dragged to another place (over the middle of the neighbor); from the keyboard — Ctrl+←/→ on the header in focus. Headers, cells of all rows, and templates are rearranged; the current and sorted columns follow their own. Dragging does not sort: only a click without a shift sorts. `reorderable="false"` on the table disables it.
- **Saving:** in a table with `id` in a window with `layout`, the column layout is saved in the program settings itself (like the position of panels) — the `columnLayout="key[:width] …"` attribute: the order of columns and widths, changed by the user (`number client:180 sum:auto`). The column key is `id`, without it `field`. The layout is written only if the user changed it: otherwise the saved order would override a new markup order in the next program version. Unknown keys (column removed) are skipped, new columns follow in the markup order; a corrupted value in the settings file is skipped with a warning in the log, the program starts with the markup.
- **Frozen columns:** `frozenColumns="N"` — the first N columns do not move when scrolled horizontally; the others go under them. A column dragged into the first N also becomes frozen.
- **Pinned rows:** `pinnedTop` and `pinnedBottom` — models (storage or proxy) of rows above and below the scroll: totals, favorite or "big" records. The cells are the same columns and templates, the widths and the sideways shift are shared with the table; pinned rows are not virtual and cannot be selected; on a `<SortFilter>` proxy they are sorted by a header click
  together with the table.
- **The rest of the width:** if there are no share (`fr`) columns — for example, the user made the only such column
  pixel-sized — the rest goes to the last column (within its `maxWidth`), and no empty strip stays on the right.
- **Column virtualization:** cells of columns outside the visible part are not measured, not placed, and not drawn — a table with hundreds of columns scrolls as fast as one with ten. The row height — by visible cells; the column width `auto` is calculated by all cells of the window rows, not just the visible ones.

### Cell editing

```xml
<DataGrid items="visibleOrders" selection="orderSel" editable="true" grow="1">
  <GridColumn field="number" title="No." width="64" editable="false"/>
  <GridColumn field="client" title="Client" width="1fr"/>
  <GridColumn field="sum" title="Sum" width="110" type="number"/>
  <GridColumn field="date" title="Date" width="110" type="date"/>
  <GridColumn field="paid" title="Paid" width="90" type="boolean"/>
  <GridColumn field="status" title="Status" width="130">
    <EditTemplate>
      <ComboBox>
        <MenuItem value="new" text="New"/>
        <MenuItem value="done" text="Done"/>
      </ComboBox>
    </EditTemplate>
  </GridColumn>
</DataGrid>
```

- **Enabling:** `editable="true"` on the table (by default a table only shows the data); `editable="false"` on a column
  forbids editing it. A column without `field` is not editable. A `selection` model is needed — the current cell of the
  current row is edited.
- **Opening the editor:** F2 or Enter on the focused table, a double click on a cell or typing a character — then the
  value is replaced by the typed one (as in spreadsheets). Space still marks the row.
- **Finishing:** Enter writes the value, Esc cancels, Tab and Shift+Tab write and open the editor of the next (previous)
  editable column of the same row. A click elsewhere (the focus left) and closing the window write too — the `onClose`
  handler sees the typed value already. After Enter and Esc the focus returns
  to the table — the arrows walk the cells again.
- **Type and check** — the column `type` (`text`, `number`, `date`, `boolean`), by default the source `<Column type>`.
  A number: digits with a dot or a comma and an exponent (`-3,5` is written as `-3.5`); a date: `YYYY-MM-DD` or
  `DD.MM.YYYY` (written as `YYYY-MM-DD`, the date must exist); a boolean — a check box (`true`/`false`). An empty value
  fits any type. A value with an error is not written: the editor stays open with the `<Invalid>` style state (a red
  underline in the theme), Esc cancels. If the focus left while the value has an error, the edit is cancelled.
- **Own editor** — `<EditTemplate>` with one element and `{field}` placeholders, as `<CellTemplate>`. The value is edited
  by the first element inside it: an input, a multi-line input, a `NumberBox`, a `ComboBox` (the value is the item `value`), a check box,
  a switch or a slider. In a multi-line input Enter is a new line, writing is Ctrl+Enter (or Enter with
  `submitKey="enter"`).
- **Undo:** every written edit is a step of the undo stack (`gran:undo`, `Application::undo`); `undoStack="name"` — an own
  table stack, `undo="false"` — no steps. A step remembers the record in the storage, not the row on the screen: undo
  works after sorting or filtering the proxy too.
- **What the model sees:** the value is written through the source `set` (a proxy writes into its storage) — the model
  subscribers and the binding expressions get the usual `changed` notification. While the editor is open, the records may
  be added, removed and sorted: the value goes into the same record; a removed record gets nothing. If the row with the
  editor was removed by the virtual list scrolling, the typed value is written at once.
- **Style** — an input or a combo box right in a cell gets the `GridEditor` theme style (without an own frame and paddings:
  the text stands where the cell text stood, the frame is the current cell one). An own `<Style name="GridEditor">` replaces it.
- **A check by the program code** (2.2.6) — the `cellEdit` event: it comes when the value has passed the column type check
  but is not written yet. The target is the cell and the event bubbles to the table, so the handler is set at the table
  (`onCellEdit="action"` or `addEventListener(table, "cellEdit", …)`). `event.cell` holds `row` (the record index
  in the table source), `field`, `oldValue`, `value`. A handler may replace `value` (the new value is checked by the type
  again) or refuse: `preventDefault()` or a `cell.error` text — it becomes the input tooltip, the editor stays open
  with `<Invalid>`. If the edit ends by the focus leaving, a refusal cancels it.

```cpp
app.onEvent("checkOrder", [](gran::ui::Node&, gran::ui::UiEvent& event) {
    if (event.cell.field == "sum" && std::stod(event.cell.value) > 10000000)
        event.cell.error = "The sum is at most 10,000,000";
});
```

C interface: `gran_input_event` has the `cell_row`, `cell_field`, `cell_old`, `cell_value` fields; the answer inside the handler is
`gran_event_set_cell(event, value, error)`. In the wrappers: Python — `event.cell_value = …` or `event.refuse("…")`,
C# — `e.CellValue = …` / `e.Refuse("…")`, Java — `event.cellValue = …` / `event.refuse("…")`. Sample — `samples/grid.xml`
(the `checkOrder` handler is in `gran_gallery`).

### TreeView and the tree table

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
  <GridColumn field="name" title="Department" tree="true" width="1fr"/>
  <GridColumn field="staff" title="Staff" width="110" textAlign="end"/>
</DataGrid>
```

- **TreeView** shows a `<TreeList>` flat tree: the rows are the nodes of the expanded branches. The engine builds the parts:
  the scroll and the virtual row list (`virtual="false"` — all rows at once). A row has an expander button shifted by `indent`
  per level (16 by default) and a label: the `field` or an own `<ItemTemplate>` content with `{field}` and the `$depth`,
  `$expanded`, `$hasChildren` row expressions.
- **Expanding:** a click on the button (a right arrow — the branch is collapsed, a down one — expanded; a leaf has no arrow),
  a double click on the row, the arrows: right — expand or go to the first child, left — collapse or go to the parent.
  The selection survives collapsing a branch: the row key is its node.
- **Lazy branches:** a node with `setLazy(node, true)` shows an expander button, and the fetcher (`TreeModel::setFetcher`)
  loads its children on the first expansion — this is how folder trees and big reference books are built.
- **The tree table:** `tree="true"` at a column of a table over a `<TreeList>` — the cells of this column get an expander button
  shifted by the depth (`indent` of the column), the left/right arrows in it work with the tree, a double click on a row
  without editing expands the branch. Without `tree` the first column still drives the tree. Editing a tree column cell
  keeps the button in place — the editor takes the place of the text.
- **Style** — the `TreeView`, `TreeRow` (`Hover`, `Selected`) and `TreeExpander` theme styles (`Hover`; the button size is
  `width`/`height`, the arrow color is `color`).

### Filter row

```xml
<DataGrid items="visibleOrders" selection="orderSel" filterRow="true" grow="1">
  <GridColumn field="number" title="No." width="64" filterable="false"/>
  <GridColumn field="client" title="Client" width="1fr"/>
  <GridColumn field="sum" title="Sum" width="110" type="number"/>
</DataGrid>
```

- `filterRow="true"` — a row under the headers with a filter input at every column with `field`; `filterable="false"`
  at a column — no input. The typed text is a case-insensitive substring (Latin, Cyrillic, Greek). For a numeric column
  (`sortType`/`type` or the source `<Column type="number">`) the text ">100", ">=10", "<5", "<=5", "=0", "<>3" compares
  numbers; a cell that is not a number does not pass a comparison.
- The conditions of all the columns are combined (AND) and set as the filter of the `<SortFilter>` proxy or the `<TreeList>`
  flat tree the table looks at — **on top of** their `filter` expression: a record is shown if both pass it. A tree shows
  the matching nodes and their ancestors (the ancestors expand). Erased conditions bring the former filter back. A table
  over a storage without a proxy is not filtered.
- The filter input moves together with its column on reordering; the style is `GridFilterRow` (the row) and `GridFilter` (the input).

Tables and trees are available to screen readers — see "[Accessibility](#accessibility)". The samples are `samples/grid.xml`
(the filter row) and `samples/models.xml` (TreeView, the tree table).

![DataGrid table: px, auto and fr columns, an own cell, sorting, a frozen column and rows pinned at the top](images/grid.png)

## Binding expressions

The value of an attribute in curly braces is an XPath 1.0 expression: the engine evaluates it itself and recalculates it when what it depends on changes. The interface in the example `samples/bindings.xml` — search with a count — works without a single line of application code:

```xml
<Resources>
  <Data name="tasks">
    <Item title="Check email" done="true"/>
    <Item title="Check print" done="false"/>
  </Data>
  <Variable name="query"/>                                  <!-- variable $query, string -->
  <Variable name="details" type="boolean" value="true"/>
  <Variable name="panel" type="number" value="220"/>
</Resources>
...
<Input placeholder="Search" value="{$query}"/>               <!-- two-way: input writes to $query -->
<Text>Found {count(tasks/Item[contains(@title, $query)])} of {count(tasks/Item)}</Text>
<Stack items="tasks">
  <ItemTemplate>
    <Stack visible="{contains(@title, $query)}"
           background="{substring('#ffffff#eef2f6', 1 + 7 * ($index mod 2), 7)}">
      <CheckBox checked="{done}"/>                          <!-- two-way: writes the done field of the record -->
      <Text>{title}</Text>
    </Stack>
  </ItemTemplate>
</Stack>
<Button onClick="gran:toggleVariable:details">Details</Button>
<Stack id="side" width="{$panel}" visible="{$details}">
  <Slider min="160" max="300" value="{$panel}"/>
  <Text>Width: {$side.width} px</Text>
</Stack>
```

What the expression sees:

| Notation | Value |
|---|---|
| `$name` | application variable: `<Variable name type value>` in `<Resources>` (`type` — `string`, `number`, `boolean`) or `app.setVariable` |
| `$id.property`, `$self.…`, `$parent.…` | node property: `width`, `height` (after layout, logical pixels), `text`, `checked`, `value` (number for NumberBox/Slider/ProgressBar, selection for ComboBox/Tabs), `visible`, `enabled` |
| `model/Item` | list model records as XML: `count(files/Item)`, `files/Item[@done = 'true']` |
| `@field`, `{field}` | own record field in list template; `{title}` is the same as `{@title}` |
| `$index` | record number in the list (starting from 0; outside the list — 0) |

- **Where.** Entirely in `visible`, `enabled`, `checked`, `value`, and any style property (`width`, `opacity`, `background`, `color`…); mixed with text — in `text`, `placeholder`, `tooltip`, `source`, `accessibleName`, `dragData`, and tag text. In `<Style>`, states, keyframes, and `<Window>` attributes, there are no expressions (they are checked by the schema): the style is common for many nodes, but the expression belongs to one.
- **The language is the Beresta XPath 1.0**: division — `div`, remainder — `mod`, comparison — `=`, `!=`, `<` (in XML — `&lt;`), strings — `contains`, `concat`, `substring`, `string-length`, numbers — `round`, `floor`, `sum`. Spaces are needed around the minus sign: `$a.width - 10` (without a space `width-10` is part of the name). A syntax error is a `MarkupException` at load time with the line and column of the element.
- **Boolean attributes.** Text `"false"`, `"0"`, and empty — false; the record field is taken by text (`checked="{done}"` when `done="false"` — not checked), and a set of elements — by presence (`visible="{tasks/Item}"` — are there any records). Inside the expression, fields are strings: `@done = 'true'`. The `type="boolean"` variable inside the expression is a real boolean value: `not($details)`.
- **Two-way binding.** If the expression is simply `$name` or a record field, and the user changes the attribute (`value` for Input/TextArea/NumberBox/Slider/ComboBox/Tabs, `checked` for CheckBox/Switch/RadioButton), the user's edit is written back: to the variable or to the model record field. Everything else that depends on the same source is recalculated in the same frame.
- **Only what changed is recomputed.** Expression dependencies are collected at load; before the frame, the engine compares them with the previous ones (strings and version numbers, without evaluating XPath) and recalculates only those expressions where something has changed, and touches the node only if the result has changed. Expressions from sizes (`$side.width`) are recalculated after layout in the same frame; an expression of its own size may not converge — the number of passes is limited.
- **Converters.** `{expression ; name}` passes the value through an application function:

  ```cpp
  app.setConverter("bytes", {formatBytes, parseBytes});   // toView, toSource (empty — only one way)
  ```

  ```xml
  <Text>Size: {$size ; bytes}</Text>
  ```

- **Variables from code and markup.** `app.setVariable("query", "abc")` keeps the variable type (a new one is a string), `setVariableNumber` and `setVariableBoolean` set the type explicitly, `app.variable(name)` reads the value as text. Built-in commands `gran:setVariable:name:value` and `gran:toggleVariable:name` change the variable without code (button, menu item, `<Command action>`). Reloading the markup returns values from `<Variable>`, as `<Data>` returns records.
- Expressions are recalculated before each frame; code that needs the values right after editing models and variables calls `app.refreshBindings()`.
- Curly braces as text are written doubled: `{{` and `}}`.

## Components

A component is your own markup element made of other elements: `<w:Card title="Search">` instead of ten lines of Stack and Text.
Components are declared in a library file, the window includes it with `<xi:include>` and writes the instances in the library namespace. Example — `samples/components.xml` and the library `samples/components/widgets.xml`:

![Components: cards with slots, a field, metrics](images/components.png)

```xml
<!-- samples/components/widgets.xml -->
<Library namespace="urn:gran:samples:widgets" xmlns:w="urn:gran:samples:widgets">
  <Style name="Title" fontSize="16" fontWeight="700"/>       <!-- library style: visible to its components -->
  <Component name="Card">
    <Param name="title" required="true"/>                    <!-- type="string" by default -->
    <Param name="subtitle"/>
    <Param name="accent" type="color" default="$accent"/>
    <Param name="compact" type="boolean" default="false"/>
    <Style name="Frame" orientation="horizontal" borderRadius="12" background="#ffffff"/>  <!-- only for Card -->
    <Stack id="frame" style="Frame">                         <!-- body: exactly one root element -->
      <Box width="4" background="{$accent}"/>
      <Stack padding="14 16" spacing="8" grow="1">
        <Stack orientation="horizontal" spacing="8">
          <Text id="heading" style="Title" grow="1">{$title}</Text>
          <Slot name="actions"/>                             <!-- named slot -->
        </Stack>
        <Text visible="{not($compact)}">{$subtitle}</Text>
        <Slot>                                               <!-- unnamed slot -->
          <Text>Empty for now</Text>                         <!-- fallback content -->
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
    <xi:include href="components/widgets.xml"/>              <!-- at the end of Resources, path is from the markup file -->
  </Resources>
  <Stack>
    <w:Card id="search" title="Search" subtitle="Field writes to $query" grow="1">
      <Button slot="actions" text="Reset" onClick="gran:setVariable:query:"/>
      <w:Field label="Task name" text="{$query}"/>     <!-- into unnamed slot -->
    </w:Card>
    <w:Card title="No content" accent="#d92d20"/>      <!-- shows "Empty for now" -->
  </Stack>
</Window>
```

- **Parameters** `<Param name type required default values>` — instance attributes. Types: `string` (by default),
  `number`, `boolean`, `color`, `paint`, `length`, `size`, `action`, `model` (a model name for `items` and
  `selection` in the body: `items="{$rows}"`); `values="small large"` — enumeration for a string.
  `required="true"` — the instance must set the parameter, `default` — value if not set.
- **Parameter in the body — `{$name}`.** The entire attribute `{$title}` gets the instance value as is: a literal, a theme `$token`
  or its own expression `{…}`. Inside the expression `$title` becomes an XPath value (string in quotes,
  number, `true()`/`false()` or an instance expression in brackets), the same in tag texts: `<Text>Hello, {$title}</Text>`.
  Therefore, the instance expression remains a live binding: `title="{$name}"` recalculates when `$name` changes,
  and `value="{$text}"` in the body together with `text="{$query}"` in the instance — a two-way field binding to `$query`.
  An unset parameter without `default`: an attribute of the form `{$name}` disappears completely (style applies), in text —
  an empty string, in an expression — `''`, `0` or `false()`. The parameter hides a window variable with the same name.
- **Where the parameter works:** in attributes accepting expressions (style properties, `visible`, `enabled`, `checked`,
  `value`, texts), in insets and radii (`padding="{$pad}"`) and in actions (`onClick="{$onOpen}"`, type `action`).
  In `style` and enumerations (`orientation`, `align`) there are no parameters — the schema will not pass them.
- **Instance attributes.** Besides parameters — `id`, `visible`, `enabled`, `slot` and layout (`width`, `height`,
  `margin`, `padding`, `grow`, `shrink`, `alignSelf`, `gridRow`…, `left`…, `zIndex`). The instance has no own node:
  the root of the body gets these attributes on top of its own and becomes the instance node.
- **Slots.** `<Slot/>` — unnamed, `<Slot name="x"/>` — named; slot children are fallback content.
  Instance children with `slot="x"` go into slot `x`, others — into unnamed. Slot content belongs to whoever wrote the instance:
  its expressions and `id` — from the window (or from the body of an outer component — this is how a slot is forwarded further:
  `<w:Card><Slot/></w:Card>` in another component's body).
- **Styles.** `style="X"` in the body is searched for in the component, then in the library, then in the window; similarly `basedOn`. The window does not see library styles.
- **`id` in the body is local.** The real node `id` — "instance id.id": `search.heading`, `$search.heading.text`,
  `app.find("search.heading")`. References inside the body (`$heading.text`, `labeledBy`, `popup`) are rewritten automatically,
  a RadioButton group — each instance's own. The root of the body `id` — the instance `id`. An instance without `id` has a prefix —
  "Component-line-column" (`Card-12-5.heading`).
- **Nested components.** The body can contain instances (of the same and other connected libraries), the root of the body — too. A component including itself — an error.
- **Schema validation.** For each library, the loader generates XSD (`targetNamespace` — library namespace):
  an element per component, the parameters — attributes with types `gran-ui.xsd`, `required` — `use="required"`, content —
  interface elements, if there are slots in the body. The window and libraries are validated by the schema "gran-ui.xsd + the generated ones"
  at load and with each live edit: missing required parameter, extra attribute, `compact="maybe"` on a boolean one — schema errors with path and line. Errors visible to the builder (no slot, no component,
  Slot outside component, recursion, occupied parameter name) — from the messages catalog, with the instance position and line inside the body. Schema text — `app.componentSchema("urn:…")`: save it next to `gran-ui.xsd`, and the XML editor will suggest instance parameters.
- **Live document.** In DOM, instances and `<xi:include>` remain: `saveMarkup` saves them, not the expansion.
  `app.setMarkupAttribute(*app.find("search"), "title", "Find")` reconstructs the expansion with schema validation;
  children in slots are real markup elements and are edited as usual; body nodes are read-only (edit the instance or library file). With `--watch` (`watchMarkup`) editing the library file also reloads the window.
- **XInclude** here is a way to include a library entirely: `<xi:include href="…"/>` only in `<Resources>`, root
  of the file — `<Library>`, without `xpointer` and `parse="text"`. Inclusion is done by Gran, not the parser, so `<xi:include>` remains in the DOM.
  One library — one namespace; declaring components directly in the window is not allowed.
- **Accessibility.** Expanded nodes are ordinary nodes: a screen reader sees Stack, Text, Button body elements and names from `labeledBy`.

## Tabs, radio buttons, switches

**Radio buttons** of one group are checked one at a time. Without `group` the group is the neighbor radio buttons
without a name; with `group` it is all the window radio buttons with this name, wherever they stand. The value is
`value` (without it — the label), `onChange` is called on the button that got checked. A **switch** `Switch` behaves
as a `CheckBox`.

```xml
<RadioButton text="Light" value="light" checked="true" onChange="theme"/>
<RadioButton text="Dark" value="dark" onChange="theme"/>
<Switch text="Sound" checked="true" onChange="sound"/>
<ProgressBar id="progress" value="65" width="320"/>
```

**Progress bar**: the track is the `ProgressBar` style background, the fill is `accentColor`; the height and the
rounding come from the style. The value from code — `app.setValue(*app.find("progress"), 80)`.

**Tabs**: `Tab` pages with a `text` label; the engine builds the header strip above them itself (the theme styles
`TabBar` and `TabHeader`, the selected header is in the `Checked` state). Only the selected page is visible; `value`
of `Tabs` is the selected page value (the page value is `value`, without it — `text`), without it the first one is selected.

```xml
<Tabs value="general" onChange="tabChanged">
  <Tab text="General" value="general"> … </Tab>
  <Tab text="Download" value="download"> … </Tab>
</Tabs>
```

The keyboard works as in browsers: Tab reaches only the checked radio button of a group and the selected tab, the arrows
move the choice inside the group (for tabs — left and right), space and Enter choose. A sample —
`gran_gallery samples/widgets.xml`.

## Popup Layers

```xml
<Button id="more" text="File ▾" onClick="more"/>
<Popup id="moreMenu">
  <MenuItem text="Open…" onClick="open"/>
  <MenuItem text="Export" enabled="false"/>
</Popup>
```

```cpp
// In the "more" action: show the menu under the button
app.showPopup(*app.find("moreMenu"), button);
```

`Popup` is taken out of the layout and drawn on top of everything. It appears under the anchor (above it if there is not enough space at the bottom), `showPopupAt` — at the point with reflection inside the window. Esc and clicking outside close the layer, arrows navigate through items, Enter selects. The `tooltip` attribute on any element shows a tooltip after 0.6 seconds.

**Menu without code.** A button with `popup="id"` opens its layer by itself: by a click, Enter, space, and the down arrow.
From the keyboard, focus immediately goes to the first item (the same applies to a menu opened by code in `onClick`).
Esc closes the menu and returns focus to the button.

**Submenu** — `Popup` inside `MenuItem`. It opens to the side of the item (to the right, and if there is not enough space — to the left), by hovering the mouse, the right arrow, or Enter; the left arrow and Esc close only it. The item with a submenu is marked with an arrow and does not execute the command itself; selecting an item in the submenu closes the entire chain.

```xml
<Button text="File ▾" popup="fileMenu"/>
<Popup id="fileMenu">
  <MenuItem text="Open…" onClick="open"/>
  <MenuItem text="Export">
    <Popup>
      <MenuItem text="PDF" onClick="exportPdf"/>
      <MenuItem text="PNG" onClick="exportPng"/>
    </Popup>
  </MenuItem>
</Popup>
```

**Dropdown list** `ComboBox` shows the label of the selected item (without selection — `placeholder`). Selecting another item changes the value and calls `onChange`; the value of the item is its `value`, and without it — the text.
Items are written directly in the tag or taken from the model — the same as [lists from data](#lists-from-data).
An open list is not narrower than the field, the focus in it is on the selected item, the selected item is marked with the `Checked` style.

```xml
<ComboBox id="theme" value="light" onChange="themeChanged">
  <MenuItem value="light" text="Light"/>
  <MenuItem value="dark" text="Dark"/>
</ComboBox>
<ComboBox id="size" placeholder="Choose…" items="sizes" onChange="sizeChanged">
  <ItemTemplate><MenuItem value="{key}" text="{name}"/></ItemTemplate>
</ComboBox>
```

```cpp
// In the themeChanged handler: the value is combo.content.option, the label is combo.content.text
app.selectOption(*app.find("size"), "m");   // select from code, onChange is not called
```

**Dialog** `Dialog` — modal layer: it appears in the center of the window, the window under it is dimmed (style property `scrim`, in the theme — semi-transparent dark), clicks and the wheel outside the dialog do not go anywhere, Tab and Shift+Tab move only through its elements. When opening, focus goes to the first element of the dialog, when closing, it returns where it was.
Esc closes the dialog if `closable="false"` is not set (then it can only be closed by code). Menus and lists inside the dialog work as usual and are drawn above it.

```xml
<Button text="Delete…" popup="confirm"/>
<Dialog id="confirm" closable="false">
  <Text fontWeight="700">Delete the file?</Text>
  <Stack orientation="horizontal" spacing="8" justify="end">
    <Button text="Cancel" onClick="cancel"/>
    <Button text="Delete" onClick="remove"/>
  </Stack>
</Dialog>
```

```cpp
app.showDialog(*app.find("confirm"));   // open from code
app.hideDialog(*app.find("confirm"));   // close (usually in a button handler)
```

Layers are drawn in the order of the tree: a nested layer (menu in a dialog, submenu) — above its own, so a dialog that opens from another dialog is conveniently declared inside it. Everything together — `samples/dialogs.xml` (`gran_gallery samples/dialogs.xml`).

## Window frame: menus, toolbars, status bar

**The menu bar** `MenuBar` is a row of `MenuItem` items, each with a `Popup` menu (or a command, then the item has no menu).
A bar item menu opens under it; while one menu is open, hovering a neighbor item switches the menu.
Clicking a bar item does not take the focus: the "Edit" menu commands work with the field where the cursor was.

```xml
<MenuBar>
  <MenuItem text="_File">
    <Popup>
      <MenuItem command="newDoc"/>                    <!-- <Command id="newDoc" text="_New" key="Mod+N" …/> -->
      <MenuItem text="_Open…" onClick="open"/>
      <MenuItem text="_Export">
        <Popup><MenuItem text="_PDF" onClick="exportPdf"/></Popup>
      </MenuItem>
    </Popup>
  </MenuItem>
  <MenuItem text="_Edit">…</MenuItem>
</MenuBar>
```

**Access letter.** The `_` sign before a label letter (the item `text` or the command `text`) makes it the access letter,
`__` is the `_` sign itself. It works only in menus and the menu bar: for `ComboBox` items the underscore stays text.
The letter is underlined while Alt is held or the menu is open from the keyboard (as in Windows).

**Keyboard.**

| Keys | What they do |
|---|---|
| Alt (press and release), F10 | the focus to the first menu bar item; once more — back where the focus was |
| ← / → in the bar | the neighbor item cyclically; in an open menu — the menu of the neighbor item |
| ↓, Enter, space in the bar | open the item menu (the focus to the first menu item) |
| Alt+letter | open the menu of the bar item with this letter at once (the letter is not typed into an input) |
| a letter in an open menu | choose the item with this letter (an item with a submenu — open it) |
| Esc | close the menu, then leave the bar |

AltGr (the right Alt in European layouts) and Shift+Alt (the layout switch) do not open the menu bar. On Windows
Alt+letter no longer gives the error beep: the engine handles the window keyboard menu itself (Alt+space
still opens the window system menu).

**The `Open` state.** While a menu is open, its owner item — a menu bar item or an item with a submenu — has
the `Open` state (a `ComboBox` with an open list too). In the theme a bar item takes the `MenuBarItem` style,
the bar itself — `MenuBar`.

Accessibility: the bar is a UI Automation element of the MenuBar type, the items have the AccessKey property ("Alt+F" in the bar,
"O" in a menu), the items with submenus have the ExpandCollapse pattern.

**The toolbar** `ToolBar` is a row of flat buttons (usually `Button command="…"` with an `Icon` or the command label),
`Separator` separators and `ToolGroup` groups. The toolbar buttons take the `ToolBarButton` theme style and, like
all command buttons, do not take the focus from an input. When room is short, the toolbar tail goes into the menu of the
"more" button (the engine builds it, a down arrow at the toolbar end): the menu items run the same commands and `onClick`, the label is
the button text, and for an icon button — its `tooltip` or `accessibleName`. A group goes into the menu as a whole. The child mode is
the `overflowMode` attribute: `asNeeded` (the default), `always` (always in the menu), `never` (always in the bar).

```xml
<ToolBar>
  <Button command="saveDoc" tooltip="Save"><Icon source="icons/save.svg"/></Button>
  <Separator/>
  <ToolGroup>
    <Button command="undo"/>
    <Button command="redo"/>
  </ToolGroup>
  <Button text="Help" onClick="help" overflowMode="always"/>
</ToolBar>
```

`Separator` fits a `Popup` menu too — there it is horizontal. Accessibility: the toolbar is a UI Automation element of the
ToolBar type, the separator — Separator, the "more" button — a Button named "More" from the message catalog.

**The status bar** `StatusBar` is a row of `StatusSection` sections (the width — `width` or `grow`) with any content,
usually text with [bindings](#binding-expressions); a `Separator` between the sections is handy. `sizeGrip="true"`
adds the window size grip at the end (dots in the bottom-right corner): it can be dragged like the window corner.

```xml
<StatusBar sizeGrip="true">
  <StatusSection grow="1"><Text text="{$status}"/></StatusSection>
  <Separator/>
  <StatusSection><Text text="Line {$line}, column {$column}"/></StatusSection>
</StatusBar>
```

For screen readers a status section is a text (the name is the texts of its descendants) and a "polite" UI Automation live region:
when its text changes (by a binding or the code), the screen reader reads the new text without moving the focus. Nothing is announced
on loading a window. The bar is an element of the StatusBar type.

**The splitter** `Splitter` is two panes and a draggable handle between them (the engine builds it). `orientation="horizontal"`
(the default) puts the panes side by side, `vertical` — one above the other. `position` is the pane length in pixels or a percent
of the room (`"240"`, `"30%"`); `fixed="second"` — `position` sets the second pane, and its length holds when the window
is resized. `minFirst` and `minSecond` are the limits. `collapse="first"` (or `second`) allows collapsing the pane by a double click
on the handle or Enter, `collapsed` — whether it is collapsed now.

```xml
<Splitter id="split" position="220" minFirst="120" minSecond="240" collapse="first"
          persist="position collapsed" onChange="splitChanged">
  <Stack>…a pane…</Stack>
  <TextArea/>
</Splitter>
```

The handle takes the focus (Tab): the arrows move it by 10 pixels (with Shift — by 50), Home and End — to the limits.
The cursor over the handle is a double arrow. `onChange` is called after a drag (once, on the release), a key step
and collapsing. `persist="position collapsed"` keeps the position and the collapsed state between runs
(the window needs `layout` and the splitter an `id`). For screen readers the handle is a Thumb element with the RangeValue pattern:
the number is the first pane length, the limits are `minFirst` and the room minus `minSecond`.

**Document tabs** are the same `Tabs` with editor attributes. `closable="true"` draws a cross on the headers: a click
on it, the middle mouse button and Ctrl+W (Ctrl+F4) with the focus inside the tabs call `onClose` with the `Tab` page.
The program closes the tab itself — for example, after asking about unsaved changes — by calling `app.remove(page)` (or
the `gran:remove` command): the header goes together with the page, the choice moves to the last remaining one.
`reorderable="true"` allows reordering the headers by the mouse, on the release — `onReorder` with the moved page
(the order changes in the live tree, not in the markup file). `overflowMenu="true"` moves the headers that do not fit
into the menu of a button at the strip end. Ctrl+Tab and Ctrl+Shift+Tab switch the tabs cyclically.

```xml
<Tabs id="docs" closable="true" reorderable="true" overflowMenu="true" onClose="closeTab" onReorder="tabMoved">
  <Tab text="Document 1.txt"><TextArea/></Tab>
  <Tab text="Notes.md"><TextArea/></Tab>
</Tabs>
<!-- Tabs from a model: a page per record -->
<Tabs items="openFiles" closable="true" onClose="closeFile">
  <ItemTemplate><Tab text="{name}" value="{path}"><TextArea text="{body}"/></Tab></ItemTemplate>
</Tabs>
```

```cpp
app.onAction("closeTab", CloseTab{&app});   // void(ui::Node& page): app.remove(page)
```

For tabs from a model closing is removing the record from the model: the page and its header go by themselves.

**Dockable panels** `DockHost` — `DockPanel` panels at the edges around one center content (usually document
tabs). The edges: `dock="left|right|top|bottom"`, the top and bottom ones take the full width. The panels of one edge are tabs with
a title strip: a click on a title chooses the panel, the cross hides it. A title can be dragged to another host
edge — the edge is highlighted, on the release the panel moves there. The handle between an edge and the center changes the edge length;
the initial length is the `size` of the first panel of the edge.

```xml
<DockHost id="dock" onChange="layoutChanged">
  <Tabs>…documents…</Tabs>
  <DockPanel id="props" title="Properties" dock="right" size="220">…</DockPanel>
  <DockPanel id="output" title="Output" dock="bottom" size="140">…</DockPanel>
  <DockPanel id="problems" title="Problems" dock="bottom" hidden="true">…</DockPanel>
</DockHost>
<MenuItem text="_Problems" onClick="gran:dockToggle:problems"/>   <!-- the "View" menu -->
```

The built-in actions: `gran:dockShow:id`, `gran:dockHide:id`, `gran:dockToggle:id` (a panel) and `gran:dockReset:id`
(a host: the layout from the markup). From code — `app.showDockPanel(panel, true)`, from the wrappers and C — the same command
(`app.command("dockShow", "props")`). The layout — the edge, the chosen panel, the hiddenness and the edge lengths — is kept in the
window settings by itself (the window needs `layout` and the host and panels an `id`); on the next run the panels take their places,
new panels — the places from the markup, and the saved records of panels that no longer exist are skipped. The host `onChange`
is called after each layout change. For screen readers a panel is a Pane named by its title, a title is a button.

**Tearing a panel off into a window.** A title dropped into the middle of the host or outside it tears the panel off into a tool window
above the main window (from code — `app.floatDockPanel(panel)`). The same nodes move into the window, not a copy: the field texts,
the scrolling and the selection are kept, the `{$…}` bindings and the main window commands keep working. Closing the window
(the cross, Alt+F4) or `gran:dockShow` returns the content to its former edge, the panel becomes the chosen one there.
The torn-off state is not kept between runs: after a restart the panel is at its edge.

Example of the whole frame — `samples/editor_frame.xml` (`gran_gallery samples/editor_frame.xml`).

## Embedded browser: WebView

Gran UI itself does not contain a browser and does not use it for the interface: the window, text, fields, and lists are drawn
by the engine. If the program needs a web page (help, report, login via a website, ready-made web widget), it is displayed
by the `<WebView>` element — **hybrid**: the entire window is drawn by the engine, and inside the `<WebView>` rectangle the page
is shown by the system browser.

```xml
<WebView id="page" source="https://example.org" height="320" onMessage="fromPage"/>
<WebView id="help" source="help/index.html" grow="1"/>          <!-- file next to the markup -->
<WebView id="card" height="200"><![CDATA[<h2>HTML directly in markup</h2>]]></WebView>
```

```cpp
app.onWebMessage("fromPage", FromPage{&app});   // void(ui::Node& webView, const std::string& text)
app.postWebMessage(*app.find("page"), R"({"theme":"dark"})");
app.navigate(*app.find("help"), "help/faq.html");
```

In the page:

```js
window.chrome.webview.postMessage("ready");                            // → onMessage handler
window.chrome.webview.addEventListener("message", e => show(e.data));  // ← postWebMessage
```

How it works:

- **Lazy creation.** The browser is created only when `<WebView>` first appears on the screen. A window without
  visible `WebView` does not spend any memory or time on the browser startup.
- **Separate process.** The page lives in the system browser processes, not in the program's process; its crash
  does not bring down the interface.
- **Only strings.** The bridge — string messages in both directions (format, for example JSON, is chosen by the program).
  C++ objects are not passed to the page script; developer tools (F12) are enabled only
  with `AppOptions::debugLayer`.
- **Size — from style.** The page does not have its own size: set `width`/`height` or `grow`.
  The frame and padding of the element are visible around the page; the part that goes beyond the `Scroll` edge or `overflow="hidden"`
  is clipped.
- **Limitations.** The page lies on top of what the engine draws: a popup layer (`Popup`, tooltip) over
  a `WebView` ends up under the page, and `borderRadius`, `opacity` and `transform` do not apply to the page itself.
  The composition mode through DirectComposition — the next step — removes these limitations.

**Platforms and build.** Windows — WebView2 (Edge, Chromium); macOS (WKWebView) and Linux (WebKitGTK) — in plans.
Support is enabled at build time: `make WEBVIEW2_SDK=<package>/build/native` or
`cmake -DGRAN_WEBVIEW2_SDK=<package>/build/native` (NuGet package `Microsoft.Web.WebView2`). Without this parameter
the engine is built as before, and `<WebView>` displays its child elements.

A program with `WebView` needs two things: `WebView2Loader.dll` next to the exe (the build places it next to the programs;
it is only searched for in the program directory and in System32) and the WebView2 Runtime environment (already present in Windows 11, installed separately in Windows 10). At startup the read-only boolean `$webViewAvailable` reports loader and runtime availability. It is `false` in headless mode. Each browser is created on first display. A creation failure reveals that element’s children and leaves the variable unchanged.
For example, `<WebView source="help.html"><Text>See help.html for assistance.</Text></WebView>`. Direct text and CDATA supply HTML. Child elements form the fallback interface. Browser data (cache, cookies) are stored in
`%LOCALAPPDATA%\GranUI\<program name>\WebView2`. Example — `samples/web_view.xml`.

## Accessibility

The window gives the element tree to screen readers (Narrator, NVDA, JAWS) and UI test tools through
Microsoft UI Automation. The element role comes from its kind, the name — in this order:

1. `accessibleName="…"` — an explicit name (as `aria-label`);
2. `labeledBy="id"` — the text of another element, for example a label next to a field (as `aria-labelledby`; the schema
   checks that such an `id` exists);
3. its own text; for `Input`, `TextArea` and `ComboBox` — `placeholder` (the field text is its value); for a button
   without text — the children texts;
4. `tooltip`.

```xml
<Text id="volumeLabel" text="Volume"/>
<Slider labeledBy="volumeLabel" min="0" max="100"/>
<Input accessibleName="Search contacts" placeholder="Find…"/>
```

Control patterns are what a client can do with the element by itself:

| Element | UI Automation pattern | What the client does |
|---|---|---|
| `Button`, `MenuItem`, any element with `onClick` | Invoke | press (as a click: onClick, a menu, choosing an item) |
| `MenuItem` with a submenu | ExpandCollapse | expand and collapse the submenu, find out whether it is open |
| `CheckBox`, `Switch` | Toggle | toggle (the mark and onChange) |
| `RadioButton`, a tab header | SelectionItem | select (the group neighbors are cleared, onChange) |
| `Input`, `TextArea`, `ComboBox` | Value | read the text; for a field — replace it (as "select all and paste", with `maxLength` and onChange) |
| `NumberBox` | RangeValue | Exposes the committed number, bounds and step. UI Automation respects the read-only state. |
| `RangeSlider` | RangeValue | Announces the active bound. Arrow keys change the lower bound, and Shift+arrow changes the upper bound. |
| `Slider`, `ProgressBar` | RangeValue | read the number, minimum, maximum and step; for a slider — set it (with the step and onChange) |
| `DataGrid` | Grid, Table, Selection | the row count (all the source records) and the column count, a cell by the row and column, the column headers, the selected rows, whether several can be selected |
| a `DataGrid` row, a `TreeView` row | SelectionItem, ExpandCollapse (in a tree) | select (as a click), add to the selection and drop (as Ctrl+click), expand and collapse the branch |
| a `DataGrid` cell | GridItem, TableItem | the row and column numbers, the owning table, the column header; a tree column cell also expands the branch |
| `TreeView` | Selection | the selected rows, whether several can be selected |

A `readOnly` field, `ComboBox` and `ProgressBar` answer "read-only". Client actions run in the application loop
through the same functions as human input: a disabled element (`enabled="false"`, including through an ancestor)
and the elements under an open dialog are not pressed. A client can move the focus to an element that takes it
with Tab. Changes of the mark, the text and the number of the focused element are reported to screen readers as
events — they read the new value at once. A password is not disclosed: the value of a `password="true"` field is empty.

**Tables and trees** (item 2.2.6). `DataGrid` is a DataGrid element: the header row (Header, the column headers are
HeaderItem, a sortable one is pressed by Invoke), the rows are DataItem, the cells are DataItem with the GridItem and
TableItem patterns; the table's own scroll and the filter row are not shown to screen readers (the filter inputs are named
by the column titles). `TreeView` is a Tree, its rows are TreeItem with the nesting level (the Level property, from 1); the
expander button is not a separate element — the row itself expands. A row without children is a "leaf" (ExpandCollapse
LeafNode) and cannot be expanded. A table row reports its place among all the records ("row 5 of 1000": PositionInSet and SizeOfSet).

The input focus stays at the row list (the keys go to it), while for screen readers the focus is the current tree row or
the current table cell: when the arrows move the current record or column, the screen reader reads the new row (cell)
with the column header. The expansion and the selection of the current row are reported by events. A virtual table builds
row copies only near the visible area: Grid gives the count of all records, and the cell of a record outside that area as
an empty answer (not an error); the selected rows (Selection) are among the built ones. The client actions go the same
ways as the mouse: selecting — as a click on the row, adding and dropping — as Ctrl+click, expanding — as the expander button.

The window thread enters a COM single-threaded apartment (as for `WebView`): this way UI Automation calls the provider
on the window thread, through its message queue, and the tree is never read in parallel with changes. If the program
moved the thread into a multithreaded apartment before creating the window, the accessibility tree is not given out.

## Platform: windows, files, icons

The sample for the whole section is `samples/platform.xml` (`gran_gallery samples/platform.xml`).

**Multiple windows.** The first loaded window (`loadFile`) is the main one, closing it ends `run()`. Another window is `openWindow("window.xml")`: it has its own theme, styles, data, and tree, but actions (`onAction`), list models, timers, and tasks are shared. The method returns the root of the window's content; the window appears on the next pass of the loop. `closeWindow(node)` closes the window to which the node belongs (after the current event pass). `find(id)` searches in all windows, starting from the main one.

```xml
<Window title="Settings" width="380" height="200" onClose="settingsClosing">…</Window>
```

`onClose` — action on attempting to close the window (cross, Alt+F4). If it is defined, the window does not close on its own: the handler decides — `app.closeWindow(node)` or nothing (for example, first ask about unsaved changes). Without a registered handler, the window closes as usual.

**File dialogs.** Windows system dialogs, modal over the window of the node `owner` (by default — over the main one).
On Linux the dialog is shown by the system `zenity` (GTK) or `kdialog` (KDE, Fly) program: the engine runs it as a separate
process, no new libraries are needed; if neither exists — a `PLATFORM` exception with a hint.
While the dialog is open, the Linux window is not repainted. Empty result — the user declined.

```cpp
gran::FileDialogOptions options;
options.title = "Open an image";
options.filters = {{"Images", "*.png;*.jpg"}, {"All files", "*.*"}};
std::vector<std::string> files = app.openFileDialog(options, true, &node);   // several files
std::string target = app.saveFileDialog(options);                           // asks about replacing the file
std::string folder = app.folderDialog(options);
```

Parameter fields: `title`, `folder` (initial folder), `fileName` (suggested name), `filters`, `defaultExtension` (without a dot; added at save if the user did not write it). Paths are in UTF-8.

**File dragging.** The `onDrop="name"` attribute makes the element a drop zone. While files are over it, it has the `DropTarget` state (highlighting in the style), the cursor over the rest of the window shows "not allowed". Files are accepted from the Windows Explorer and from Linux file managers (the XDND protocol: Nautilus, Dolphin, Fly and others): only local files (`file://`) arrive, the paths are in UTF-8; network and trash addresses (`smb:`, `trash:`) are skipped.

```xml
<Box onDrop="filesDropped" borderWidth="2" borderColor="#c3c8d2" transition="background 0.15s">
  <DropTarget borderColor="#2f6fed" background="#eaf1ff"/>
  <Text>Drop files here</Text>
</Box>
```

```cpp
app.onFileDrop("filesDropped", DropHandler{&app});   // void(ui::Node& zone, const std::vector<std::string>& paths)
```

**Icons.** `<Icon>` draws a vector figure in the color `color` (like text, with transitions and color animations). The default size is the size of `viewBox`; `width`/`height` stretch the icon, the raster is built under the final size in device pixels, so the icon is sharp at any scale and DPI.

```xml
<Icon data="M11 5h2v6h6v2h-6v6h-2v-6H5v-2h6z" color="$accent"/>      <!-- default viewBox 0 0 24 24 -->
<Icon data="M12 2a10 10 0 1 0 0 20a10 10 0 1 0 0-20zM12 6a6 6 0 1 0 0 12a6 6 0 1 0 0-12z" fillRule="evenodd"/>
<Icon source="icons/folder.svg" width="32" height="32"/>
```

- `data` — SVG path: all commands (`M L H V C S Q T A Z`, in both cases), incorrect path — error loading markup with position. `viewBox` and `fillRule` (`nonzero` or `evenodd`) — only together with `data`.
- `source` — `.svg` file: takes into account `viewBox` (or `width`/`height`) and filled `<path>`, `<rect>` (with rounding), `<circle>`, `<ellipse>`, `<polygon>`, `<polyline>` inside any `<g>`, `fill="none"` is skipped. Strokes, `transform` and CSS styles are not supported — for icons with strokes (Lucide, Feather) a filled version is needed.
- Corrupted or inaccessible file, like with `Image`, does not stop the window: the icon is simply not drawn.

**JPEG.** `Image` understands PNG and JPEG (format — by file content, not by extension): sequential and progressive JPEG, grayscale and colored, any color subsampling. CMYK, 12-bit and arithmetic coding are not supported.

## Windows and the program

The section sample is `samples/program.xml` (`gran_gallery samples/program.xml`).

**Owner windows.** `openWindow(path, options)` with `WindowOptions::owner` (any node of the owner window) opens
an owned window: it always stays above the owner, minimizes together with it and has no taskbar button of its own.
Closing the owner closes the owned windows first.

**Modal windows.** `modal = true` (only together with an owner) disables the owner and its whole owner chain
while the window is open: a click on them raises the modal window, their close button does nothing. The modality is
asynchronous: `openWindow` returns at once, there is no nested event loop (the tasks, timers and repainting of the other
windows go on as usual), and the result comes to `onClosed` after the window closes.

```cpp
gran::WindowOptions options;
options.owner = &node;                       // the pressed button node — its window is the owner
options.modal = true;
options.onClosed = SaveAnswer{&app};         // void(const std::string& result), on the UI thread
app.openWindow("ask_save.xml", options);
```

The result is set by `closeWindow(node, "ok")` or by the `gran:close:result` action right in the markup — the "OK" and
"Cancel" buttons need no code. The close button and closing together with the owner give an empty result; the plain
`gran:close` still goes through `onClose`, while `gran:close:result` closes the window at once. `onClosed` is called when
the window is already gone, and the next window may be opened from it.

```xml
<Window title="Confirmation" width="380" height="190" kind="dialog" resizable="false">
  <Resources>
    <Command id="accept" text="OK" key="Enter" action="gran:close:ok"/>
    <Command id="reject" text="Cancel" key="Escape" action="gran:close:cancel"/>
  </Resources>
  <Stack padding="20" spacing="16">
    <Text>Save the changes?</Text>
    <Stack orientation="horizontal" spacing="10" justify="end">
      <Button command="reject"/>
      <Button command="accept"/>
    </Stack>
  </Stack>
</Window>
```

| `<Window>` attribute | Values |
|---|---|
| `kind` | `normal` (default); `dialog` — without the minimize and maximize buttons and the title bar icon; `tool` — a narrow title bar (Windows), the UTILITY type (X11) |
| `position` | `default` — the OS chooses the place (a window with an owner — at the owner center); `center` — at the monitor center; `centerOwner` — at the owner center |

On Windows the owner is the Win32 owner window (`hWndParent`), the modality is `EnableWindow`. On Linux (X11) the window
gets `WM_TRANSIENT_FOR`, the `_NET_WM_WINDOW_TYPE_DIALOG` type and the `_NET_WM_STATE_MODAL`, `_NET_WM_STATE_SKIP_TASKBAR`
states; the engine itself drops the input of a blocked window, and a click on it activates the modal window (`_NET_ACTIVE_WINDOW`).

`<Dialog>` (the "Pop-up Layers" section) is different: it is a layer inside a window, not a separate OS window.

**Background tasks.** `runTask(work, done, progress)` runs the work in a thread pool and delivers the outcome and the progress
to the UI thread — their handlers change the tree like ordinary actions, without locks. The work does not touch the tree.
The default thread count is one less than the cores (from 1 to 8; `AppOptions::taskThreads`), they are created on the first task.

```cpp
struct LoadReport                       // the work: a pool thread
{
    std::string path;
    void operator()(gran::TaskContext& task) const
    {
        Report report;
        for (std::size_t line = 0; line < total && !task.cancelled(); ++line)
        {
            report.add(readLine(path, line));
            task.progress(double(line + 1) / total, "Lines: " + std::to_string(line + 1));
        }
        task.setResult(report);              // any copyable value (std::any)
    }
};

struct ShowReport                       // the outcome: the UI thread
{
    gran::Application* app;
    void operator()(gran::TaskOutcome& outcome) const
    {
        if (outcome.status == gran::TaskStatus::DONE)
            show(*app, std::any_cast<Report&>(outcome.result));
        else if (outcome.status == gran::TaskStatus::FAILED)
            showError(*app, outcome.error);  // a work exception → FAILED with a text
    }
};

gran::TaskId id = app.runTask(LoadReport{path}, ShowReport{&app}, ShowProgress{&app});
app.cancelTask(id);                     // the outcome comes with CANCELLED
```

- An exception in the work does not crash the program: the outcome is `FAILED`, the text is in `outcome.error`.
- The progress is merged: a thousand `progress` calls per frame give one handler call with the latest value;
  no progress comes after the outcome.
- `cancelTask` only asks: the work checks `cancelled()` itself and finishes; the outcome comes with `CANCELLED`
  (the result is dropped), a task from the queue does not start at all.
- On the program exit the tasks are cancelled and the application waits for the pool threads; undelivered outcomes are lost.
- `post(task)` still fits your own threads (network, a device); `activeTasks()` is the number of unfinished tasks.

**The log and the crash report.** A windowed program has no visible stderr, so the engine keeps a log file — it is enough
to give the program a name:

```cpp
gran::AppOptions options;
options.appName = "Warehouse";             // the log and the crash reports are enabled by the name
gran::Application app(options);
if (!app.previousCrash().empty())          // the previous run report (once)
    offerToSend(app.previousCrash());
gran::log::write(gran::log::Level::INFO, "orders", "orders loaded: 120");
```

- The file is `%LOCALAPPDATA%\<program>\logs\<program>.log` (Windows) or `~/.local/state/<program>/logs/` (Linux,
  `$XDG_STATE_HOME`); a custom directory is `AppOptions::logDirectory`. Over 1 MB the file is renamed into `.1.log`,
  5 files are kept. A line: `time | level | thread | category | text`; the levels are `SEVERE`, `WARNING`, `INFO`, `VERBOSE`.
- The engine itself writes: the start (the OS version), the video card, the API and the driver, a GPU device loss, the debug layer
  messages, markup errors, unknown commands, an unavailable WebView. Errors and warnings are duplicated to stderr.
- The crash report (`crashReports = true` by default) goes into the `crashes` directory beside the log. Windows: an unhandled
  exception, `std::terminate`, `abort`, a CRT invalid parameter → a `.dmp` minidump (opens in Visual Studio and WinDbg)
  and a `.txt` text: the exception code, the uncaught exception text, the "module+offset" stack, the latest log records.
  Linux: `SIGSEGV`, `SIGBUS`, `SIGILL`, `SIGFPE`, `SIGABRT` → `.txt` (the signal, the address, the registers, backtrace, a copy of
  `/proc/self/maps` for `addr2line`, the log tail) and `.stack` (64 KB of the stack); then the process ends the same way
  as without the handler (the exit code, the core dump).
- `make test-crash` checks the reports: the program crashes in three ways and checks its files.

**Resources inside the program.** Markup, images, icons, fonts and data files can be embedded into the exe — the program
ships as one file, and the markup does not lie beside it as plain text. The manifest (`schemas/gran-resources.xsd`):

```xml
<Bundle name="store">
  <File path="ui/main.xml" alias="ui/main.xml"/>
  <Folder path="assets" alias="assets" include="*.png *.svg *.ttf"/>
</Bundle>
```

`gran_rcc resources.xml resources.cpp [--depfile resources.d] [--blob store.bin]` turns it into a `.cpp` with the
`granResources_store()` function; the program mounts the bundle before loading the markup and opens the files by `res:/` paths:

```cpp
const gran::res::Bundle& granResources_store();   // from the generated resources.cpp

gran::res::mount(granResources_store());
app.loadFile("res:/ui/main.xml");                 // relative paths inside go to res:/ too
```

- `res:/` is understood by `loadFile`, `openWindow`, `xi:include` of component libraries, `<Image>`, `<Icon source>`, `<Font>`,
  the `<Data source>` sources (JSON and XML). Fonts are read right from the program memory, without a copy. `<WebView source>`
  still needs a file or an address.
- `path` is relative to the manifest; `alias` is the path inside `res:/` (Latin letters, digits, `_ . / -`, without `..`), by default
  equal to `path`. `<Folder>` takes the files by the `include` patterns (`*` and `?`, space-separated), with subfolders (`recursive="false"`
  — without them). A repeated path is a `gran_rcc` error.
- Make: in `examples/<name>/resources.xml` the bundle is built and embedded into the example automatically (the `.d` file rebuilds
  it when any embedded file is edited). CMake: `gran_add_resources(target resources.xml)`.
- The language wrappers mount the bundle as one block: `gran_rcc … --blob store.bin`, then `mount_resources("store.bin")`.
- Sample: `gran_gallery res:/samples/program.xml` — the section sample without files beside the program.

**Precompiling a window.** Run `gran_compile window.xml window.granc` when building the application.
The compiler validates the XML and schema and builds the window tree. Load the result with
`app.loadFile("window.granc")` or `app.openWindow("window.granc")`. The source XML is optional at runtime.
Deploy component libraries, fonts and images at the same relative paths from the `.granc` file.
You can also include the file in a resource bundle and load it via `res:/`. To export edits,
call `saveMarkupFile("edited.xml")` and recompile the artifact.

The format is intended for trusted build artifacts. The loader checks the version, schema fingerprint,
record structure and CRC32, then restores the DOM and builds the window without parsing XML or
revalidating the embedded XSD. External component libraries are loaded and validated together with
the window at runtime. Recompile after a schema or format version change. Use the schema-validated XML
path for user-supplied input files.

**Settings and the window layout.** The settings file is XML with its own schema (`schemas/gran-settings.xsd`):
`%APPDATA%\<program>\settings.xml` (Windows) or `~/.config/<program>/settings.xml` (Linux, `$XDG_CONFIG_HOME`);
a custom path is `AppOptions::settingsFile`. It is loaded in the constructor by `appName` and saved at the end of `run()`.

```xml
<Window title="Warehouse" layout="main">                      <!-- the place, the size, the maximization -->
  <Resources>
    <Variable name="sideWidth" type="number" value="240" persist="true"/>
  </Resources>
  <Stack orientation="horizontal">
    <Stack width="{$sideWidth}">…</Stack>
    <Box id="details" width="300" persist="width visible"/>   <!-- the node attributes by id -->
  </Stack>
</Window>
```

- `layout` of `<Window>` is the record name in the settings: on the next opening the window takes its former place of the same size
  (and maximized if it was); a place outside all the monitors is not applied.
- `persist="names"` of an element with an `id` — these live markup attributes are saved and restored (the panels and splitters of
  stage 2.1 will keep them the same way). `persist="true"` of a `<Variable>` — the expression variable value.
- The program own values — `app.settings()`: `getString/getNumber/getBool/getList` with a fallback value,
  `setString/setNumber/setBool/setList`, `remove`, `save()` (save now).
- Writing is atomic (a temporary file and renaming). A damaged file is renamed into `.bad`, a warning goes to the log,
  the program starts with the default values.

```cpp
gran::settings::Settings& settings = app.settings();
std::vector<std::string> recent = settings.getList("recentFiles");
settings.setNumber("zoom", 1.25);
```

## Errors and Message Language

The [C++ API reference](api.en.md) documents node lifetimes, threading, D3D11/D3D12 selection and markup
reloading. Run `gran_gallery samples/showcase.xml --watch` for automatic XML updates.
See [rendering tests](render_testing.en.md) for baselines and checks of both APIs.

All engine errors are exceptions `gran::GranException` (`gran/core/gran_exception.hpp`) with the code `ErrorCode`:

- `MarkupException` — markup or schema error: `getLine()`, `getColumn()`, path to the element in the text;
- `GpuException` — GPU error with the original `HRESULT` code.

Message texts are stored in the message catalog (Russian and English). The language is changed by calling
`gran::i18n::setLanguage("en")` (`gran/core/i18n.hpp`).

## User customization

Press **Ctrl+Shift+F12** (**Cmd+Shift+F12** on macOS) or choose **View → Customize Layout**. A colored border marks the editing window. Drag a button or region to a sibling edge to reorder it, or into the center of a container that accepts inserts. Drag a corner to resize in four logical pixel increments. Delete hides the selection.

Right-click an element to open its properties inside the working window. With the keyboard, focus it using Tab and press Shift+F10 or the context menu key. Use the inspector to adjust dimensions, apply a style token locally or globally, and assign an action from the author’s palette. The `command` permission allows a `Rebind` operation to replace the button’s previous `onClick` and `popup`. Escape closes the inspector. Press Escape again to leave edit mode.

When the author exposes only global tokens, press Shift+F10 in the working window to edit them.

Press **Ctrl+F12** (**Cmd+F12** on macOS) or choose **View → Layout Profiles** to save or select a profile. This separate command, `gran:profiles`, also works outside edit mode.

The nearest explicit `customizable` list replaces the inherited permissions. An empty list disables editing. `move` permits moving the element, `insert` permits receiving elements, `hide` permits hiding it, and `style` permits local style and size changes. Reordering within the same parent requires `move` on the source. Give each addressable element a stable `id`.

On the Attributes tab, `style` permits edits to style properties. Authors can grant `customizable="attributes"` to allow general schema-validated edits, including actions. This permission follows the same inheritance rules. Setting or removing an attribute changes only the open document. Editing `id` or `customizable` closes the inspector.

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

A palette `<Template name="…">` can contain an instance of a component from an included library with its parameters. Exposed token types are `color`, `font`, `size`, `density`, and `radius`. Numeric values support `min` and `max`. Untyped theme tokens keep their original behavior. Set `minTargetSize`, `minTextContrast`, and `requireAccessibleName` on the window or a region. `minTargetSize` sets the minimum hit target size after applying `transform` to the element and its ancestors, including state transforms. During animation, the hit target expands around the current center of the element as needed. Drawing continues to follow the animation. In the style editor select a token and either a region or the entire window. Validation errors appear in the panel and preserve the active profile.

In the palette, add commands to a sequence in execution order, enter a caption and create the button. One undo covers the steps recorded by the handlers on the main and named application undo stacks. External effects such as sending a message occur when the button is pressed and persist after undo. The palette also accepts custom shortcuts.

Compound commands run in the specified order, including nested commands. Markup and profile validation reject cycles. One run can execute up to 1024 actions, including each repeated occurrence in nested sequences. Disabled and missing commands are skipped. The initial sequence is checked before its first action. If a handler makes a new branch available, the branch is checked against the remaining budget before running any of its actions. In Paste → Save, Save still runs when the clipboard is empty or the focused field is read-only. A handler exception stops the sequence. If a group redo throws, the reversible steps already replayed are automatically undone. If that undo also fails, the applied portion can still be undone and the remaining portion can be redone.

A profile stores operations by ID. Save profiles under distinct names, switch between them, export or import a file, or reset the entire profile or the selected region. An exported file can contain:

```xml
<Overlay version="1">
  <Insert id="extraSave" parent="tools" command="save"/>
  <Hide id="saveButton"/>
  <Token name="captionSize" value="18"/>
</Overlay>
```

Set `AppOptions::appName` or `settingsFile` to persist profiles between sessions. Hold Shift when opening the application or run `gran_editor --no-overlay` for safe startup. Run `gran_lint window.xml --previous old-window.xml` to validate a window and report missing stable IDs. C applications can use `gran_app_edit_mode`, `gran_profile_import/select/export/reset`, and `gran_app_on_layout_changed`. Release exported strings with `gran_string_free`. The Python, C#, and Java wrappers expose corresponding methods.

### Notifications, status, and navigation

In `<GroupBox labeledBy="title">`, a child `<Text id="title">` can provide the visible heading and accessible group
name. `InfoBar` announces when a message appears and when its accessible name changes through UI Automation.
For work of unknown duration, use `<ProgressBar indeterminate="true"/>` or `<BusyIndicator/>`. The progress bar mode
can be bound to a Boolean variable.

An `Expander` contains a `Button` header followed by a `Stack` body. The `expanded` attribute supports two-way binding.
A `Wizard` contains `WizardPage` elements with unique IDs. Optional `start` selects the initial page.
Open it with `gran:showDialog:connection`, where `connection` is the wizard ID in the same window.
Finish calls `onSubmit`, while Cancel closes the wizard. [Markup example](../samples/feedback.xml).

The [navigation.xml](../samples/components/navigation.xml) library provides a named `Breadcrumbs` group,
`Crumb` with a label and an action, and `CurrentCrumb` for the current page. [Usage example](../samples/breadcrumbs.xml).

### Code editor

In `<CodeEditor rows="8">`, `rows` sets the viewport height in lines unless an explicit height is given. Text wraps to the available width. Each logical line has a number on its first visual row. Mouse hit testing and vertical caret movement follow the wrapped rows. The scroll extent is refined as new lines enter the viewport.

Call `gran::ui::codeSnapshot` on the UI thread to obtain a copy of the text and its version. A background worker can tokenize this copy. Dispatch the result to the UI thread and call `setCodeTokens(node, version, tokens)`. Each `CodeToken` contains a half-open UTF-8 byte range and straight RGBA components between 0 and 1. In “ёж”, [2, 4) colors the second letter. Spans must have code point boundaries and must be disjoint. An empty list clears highlighting. A stale version returns false. An invalid batch for the current version leaves existing colors intact. The corresponding functions are `gran_code_editor_snapshot` and `gran_code_editor_set_tokens` in C, `code_snapshot` and `set_code_tokens` in Python, `CodeSnapshot` and `SetCodeTokens` in C#, and `codeSnapshot` and `setCodeTokens` in Java.

Ctrl+F opens the search bar above the document. Ctrl+H also opens the replacement field. Enter and Shift+Enter in the query field move to the next and previous case-sensitive literal match. F3 and Shift+F3 repeat the search, wrapping around at the document boundaries. Escape returns focus to the editor. Commands targeting the editor ID are `codeShowFind`, `codeShowReplace`, `codeCloseFind`, `codeSetQuery`, `codeSetReplacement`, `codeFindNext`, `codeFindPrevious`, `codeReplace` and `codeReplaceAll`. The two setters take a string argument. Replacing all non-overlapping matches creates a single undo step.

Click a gutter arrow to fold or expand a block. Automatic detection uses matched brackets and indentation. Tabs advance to the next multiple of four. The bracket scan skips quoted strings and //, # and /* … */ comments. An application can publish its own ranges with `setCodeFolds` using a version from `codeSnapshot`. Both endpoints are inclusive, zero-based logical line numbers. The header stays visible. Disjoint and nested ranges are supported. An empty list clears markers for the current version. The `codeAutoFolds` command restores automatic detection. `codeToggleFold` toggles the given logical line or the caret line. Search expands folded ranges intersecting a match.

### Model-backed charts

`Chart` reads records from its `items` model or view and follows inserts, edits, moves and filtering. Define each series with a `ChartSeries` child and a required `field`, optional `title` and optional `color`. Set `labelField` for category names. Line and area charts accept an optional numeric `xField`; otherwise categories have equal spacing. Bar charts group series side by side by default; `stacked="true"` accumulates positive and negative values separately. A pie chart uses positive values from a single series. Missing or nonnumeric data breaks a line. Hovering a point, bar or sector shows its category, series and value. Set `legend="false"` to hide the legend. [Four chart types](../samples/charts.xml).

### Industrial gauges and status indicators

`Gauge` displays `value` on a linear scale or a dial with `kind="radial"`. The endpoints are `min` and `max`; `unit` sets the measurement unit. Each `GaugeRange` has `from`, `to`, `color` and an optional `label`. Adjacent ranges share a boundary: the upper range owns it, and the scale maximum belongs to a range ending at that maximum. The active range label appears beside the reading.

Bind `value` to a variable or an expression over a model. Set it programmatically with `setValue` or the existing `gran_app_apply` property API. Updates clamp to the scale limits. The `min`, `max` and `value` properties can be read back. UI Automation exposes a read-only RangeValue.

`SignalIndicator` displays the state through both `text` and `accentColor`. Both accept bindings. UI Automation exposes the name and state text and announces changes as a polite live region. [Example with two gauges and a status indicator](../samples/hmi.xml).
