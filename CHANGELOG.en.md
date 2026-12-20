# Changelog

[Русский](CHANGELOG.md) · **English**

All notable changes to Gran UI. Format — [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
versions — by [semantic versioning](https://semver.org/), release branch rules and guarantees —
in [docs/versioning.en.md](docs/versioning.en.md), plans — in [docs/roadmap.md](docs/roadmap.en.md).

Version sections: "Added", "Changed", "Incompatible Changes", "Deprecated", "Removed", "Fixed", "Security".

## [Unreleased]

### Changed

- The release workflow now builds a Linux aarch64 archive and checks the C ABI library architecture.
- CI tests the Python, C# and Java bindings. GitHub Actions also builds on Astra 1.7 with GCC 8.
  Enable warnings as errors with `GRAN_WARNINGS_AS_ERRORS=1` in Make or `-DGRAN_WARNINGS_AS_ERRORS=ON` in CMake.
- Building Gran UI requires Beresta 2.4.0 or later. CI and release builds use v2.4.0.

### Added

- Added a CI check for the four Gran UI C.5 metrics. An unexplained median increase of more than 10% fails the check.
- Added the C.5 benchmark and results for a 960×620 form in Gran UI, Qt Widgets, Qt Quick, Electron and WPF, covering warm startup, memory, visible update interval and deployment size.

- The installable C and C++ SDK includes the static Beresta library, CMake targets and `gran-ui.pc`. Windows examples and the DLL now include an icon, a manifest and version information.
- Python, C# and Java bindings expose their Gran UI version and log a native library minor-version mismatch. Rebuild C# consumers when upgrading from the previous default `AssemblyVersion 1.0.0.0`.
- `RichTextEditor` supports editing text in styled `Span` runs. Undo restores run boundaries and the selection.
- Ctrl+B and Ctrl+I change the selected text or the typing style. Markdown and HTML export include these edits.
- HTML import creates editable paragraphs, lists and tables. Local images become Image nodes. Applications receive a click action for remote images.
- The gallery opens and saves HTML and Markdown documents. Win32 IMM and compatible X11 input methods receive the caret position for input windows.
- Added linear and radial industrial gauges with labeled color ranges and a status indicator with bindable text, color and UI Automation announcements.
- Model-backed line, area, bar and pie charts support axes, legends, tooltips and live updates.
- CodeEditor can fold blocks using brackets, indentation or versioned ranges from the application.
- `CodeEditor` uses a piece table to edit source text and supports undo and redo.
- CodeEditor supports find and replace through Ctrl+F/Ctrl+H and application commands.
- Added versioned text snapshots and application-provided token colors for CodeEditor in C++, C, Python, C# and Java.
- `CodeEditor` lays out logical lines on demand, wraps them to the viewport width and numbers the first visual row of each line.

- Drag selection and copying across `Text` paragraphs work in either direction. The clipboard separates paragraphs with line breaks.

- UI Automation clients can expand a ComboBox, query the selected tab and scroll a Scroll control along either axis by percentage, small increments or pages.

- The XML library `samples/components/navigation.xml` provides `Breadcrumbs`, `Crumb` and `CurrentCrumb`. [Sample](samples/breadcrumbs.xml).

- `<ProgressBar indeterminate="true"/>` displays a moving segment for work of unknown duration. The mode can be bound to a Boolean variable. `<BusyIndicator/>` displays a ring, and the `Switch` knob moves smoothly between states.
- `showToast` displays a transient message in the lower-right corner of a window. Markup can use `gran:showToast:id:message` without a C++ handler.
- `<Expander>` supports a button header, a two-way `expanded` binding and the UI Automation ExpandCollapse pattern.
- A `<Wizard>` opens as a modal dialog with navigation buttons. Finishing calls `onSubmit`, and cancelling restores focus without submitting.
- The inline `<InfoBar>` announces a message when it appears or changes through UI Automation. `<GroupBox>` exposes its children as a group that can be named. Both containers accept dynamically appended markup.

### Fixed

- Reopening a popup brings it above previously opened layers. UI Automation hit testing follows the same order as pointer input.
- When a binding hides an explicitly opened layer, showing it again through the binding restores its document order. When the focused button disappears, focus advances to the next available control.
- InfoBar omits selected ComboBox values from announcements. Built-in notification and dialog actions resolve their targets in the invoking window.
- Redo restores the selected autocomplete suffix. The CodeEditor search panel runs the stored query when it first opens.
- Short charts show one Y-axis label, and a numeric X axis without values omits the zero label. A short status indicator keeps the start of a multiline label visible.

## [0.4.0] — 2026-12-02

### Added

- `<NumberBox>` supports numeric entry, mouse and arrow-key stepping, two-way binding and UI Automation RangeValue.
- `<WebView>` displays its child elements when the browser is unavailable. The boolean `$webViewAvailable` is available before the first window loads.
- Editable combo boxes support free text and completion from the option list. Markup now supports search, password and masked inputs, calendars, date, time and color pickers, two-thumb ranges and tags.
- Forms bind fields to paths in an XML document and validate edits against its XSD. A message appears beside a field when validation fails. The application can read the accepted document. [Example](samples/forms.xml).

### Fixed

- WebView2 availability accounts for the current thread’s COM apartment. Hidden popups inside a WebView no longer intercept pointer input.
- Windows Narrator can traverse a window from the keyboard when focus returns to a window with no active field. Numeric fields expose their read-only state, and range sliders announce the active endpoint.
- Tabbing out of a numeric field commits it once. Changes to the bound value refresh the draft. Selecting the same date again preserves the full date.
- Form fields support XPath paths with predicates. Compatible fields preserve drafts, caret position, edit history and scroll position when restored.

## [0.3.0] — 2026-11-28

### Added
- User customization by stable element ID. Applications declare permissions, a palette, and editable style tokens in XML. The editor example supports edit mode, composite buttons, shortcuts, and named profiles. The exchange format is defined in `schemas/gran-overlay.xsd`. [Guide](docs/guide.en.md#user-customization).
- D3D11, D3D12 and Vulkan report the local memory budget and usage when available from the driver. The `gran_video_memory` example shows the texture counter changing after allocation. Applications with logging enabled record atlas, texture and buffer sizes after the first frame and once per minute while rendering.
- CI checks the public C ABI and validates samples, test documents and guide excerpts from the release tag against the current markup schema.
- The `<DataGrid>` table (step 2.2.2): `<GridColumn>` columns with a px, `auto`, `fr`, `minmax` width and the
  `minWidth`/`maxWidth` limits, a header row, cells — a record field (a long value — with an ellipsis) or an own
  `<CellTemplate>` cell, virtual rows of different heights, row selection by a `<Selection>` model, the current cell by the
  left/right arrows and Home/End (the new `<Current>` style state), sorting by a header click through a `<SortFilter>` proxy
  (a repeated click — the reverse order, a direction arrow), the `gran:sortColumn` built-in action, the theme styles
  `DataGrid`, `GridHeader`, `GridHeaderCell`, `GridRow`, `GridCell`. The sample is `samples/grid.xml`.
- `<DataGrid>`, step 2.2.3: the column width by the mouse (a header edge, the ↔ cursor; a double click — by the content)
  and by Shift+←/→, the column order by dragging a header and by Ctrl+←/→ (a click without a shift still sorts);
  the column layout is kept in the program settings by itself — the `columnLayout="key[:width] …"` attribute of a table
  with an `id` (the key is the new `id` attribute of `<GridColumn>` or `field`); the bans `resizable="false"` (the table
  and a column) and `reorderable="false"`. Horizontal table scrolling (columns wider than the table, Shift+wheel, the current
  column is scrolled into view), frozen columns `frozenColumns="N"`, pinned rows `pinnedTop`/`pinnedBottom` (models above
  and below the scroll — totals, favorites), column virtualization (the cells outside the visible part are not measured,
  placed or painted). Without share columns the last column gets the rest of the width (as `stretchLastSection` in Qt);
  pinned rows on a proxy are sorted by a header together with the table. `samples/grid.xml` shows a frozen "№" and the big
  orders at the top.
- `<DataGrid>`, step 2.2.4 — cell editing: `editable="true"` on the table (`editable="false"` on a column forbids it); the editor
  is opened by F2, Enter, a double click or typing a character (it replaces the value); Enter writes, Esc cancels,
  Tab/Shift+Tab write and edit the neighbor column, a click elsewhere writes too. The column type `type="text|number|date|boolean"`
  (by default the source `<Column type>`): a number and a date are checked and normalized (`-3,5` → `-3.5`, `5.3.2024` → `2024-03-05`),
  a boolean is a check box; a value with an error is not written, the editor gets the new `<Invalid>` style state.
  An own editor is `<EditTemplate>` (an input, a combo box, a check box, a switch, a slider). Every edit is an undo step
  (`undoStack`, `undo="false"`), a step remembers the storage record and survives the proxy sorting; while the editor is open
  the records may be added, removed and sorted; closing the window (the cross, Alt+F4) writes the open edit before `onClose`.
  The `GridEditor` theme style — an input right in a cell without an own frame.
- The `<TreeView>` tree (step 2.2.5) over a `<TreeList>` flat tree: an expander button shifted by `indent` per level
  (a right arrow — collapsed, a down one — expanded), the label is the `field` or an own `<ItemTemplate>`, virtual rows,
  expanding by a click on the button, a double click and the arrows, lazy branches are fetched on the first expansion; the
  `TreeView`, `TreeRow`, `TreeExpander` theme styles. A table tree column is `tree="true"` at `<GridColumn>` (an expander
  button in the cells, the left/right arrows in it go to the tree, a double click without editing expands the branch).
- `<DataGrid filterRow="true">` — a filter row under the headers: an input at every column with `field`
  (`filterable="false"` — no input), a case-insensitive substring, for numeric columns — the comparisons ">100", "<=5",
  "=0", "<>3"; the conditions are put on the `<SortFilter>` proxy or the `<TreeList>` on top of their `filter` expression
  (a tree shows the ancestors of the matching nodes). The `gran:filterColumn` built-in action, the `GridFilterRow` and
  `GridFilter` theme styles; in code — `data::ColumnFilter` (a decorator over the former filter), `SortFilterProxy::filter()`
  and `TreeList::filter()`.
- The scroll bar of `Scroll` and `TextArea` works with the mouse: the thumb is grabbed and dragged (also outside the window),
  a press on the bar beside the thumb pages by the visible part. Previously the bar only showed the position, and scrolling
  was possible only with the wheel and the keyboard (found by the manual check T-58).
- Table and tree accessibility (step 2.2.6, UI Automation): `DataGrid` is a DataGrid element with the Grid, Table
  and Selection patterns (the count of all records, a cell by the row and column, the column headers, the selected rows), the rows
  are DataItem with SelectionItem and the "row N of M" place, the cells are GridItem and TableItem (the screen reader reads the
  column header); `TreeView` is a Tree, its rows are TreeItem with the level and ExpandCollapse (a leaf is LeafNode). The focus for
  screen readers is the current tree row or the current table cell (the input focus stays at the list); selecting, Ctrl-selecting
  and expanding by a client go the same ways as the mouse. The sort direction is a header property (`AriaProperties: sort=…`, as aria-sort),
  empty texts and the sort arrow are not shown to screen readers. A row and cell element is bound to the record, not to the row copy:
  in a virtual table it does not vanish on scrolling but becomes "offscreen" with the VirtualizedItem pattern (`Realize`
  scrolls to the record); when the rows change, the clients get the StructureChanged event. In code — `a11y::ItemSource` (the list row facts, the application implements it).
- Checking a cell edit by the program code: the `cellEdit` event (the `onCellEdit` attribute, an `addEventListener` listener) —
  the record, the field, the former and the new values in `UiEvent::cell`; a handler may replace the value or refuse
  (`preventDefault()` or a `cell.error` text — it becomes the input tooltip, the editor stays with `<Invalid>`).
  C interface: the `cell_row`, `cell_field`, `cell_old`, `cell_value` fields of `gran_input_event` and `gran_event_set_cell`;
  the Python, C# and Java wrappers — the same. Sample — `samples/grid.xml` (the client is not empty, the sum is from 1 to 10,000,000).

### Changed
- Shift+mouse wheel scrolls a scroll with `direction="horizontal|both"` sideways (as in browsers and spreadsheets);
  for a vertical scroll Shift+wheel still pages up and down.
- A virtual list (`virtual="true"`) knows the size of every record: the measured records stand exactly in their places,
  the ones not seen yet take the average size of the measured ones (a size index on a Fenwick tree, O(log n) per measurement
  and per record lookup by coordinate). Previously all records were taken as one average height — rows of different heights
  gave a wrong scroll bar and a jump to a record missed its target. The scroll anchor keeps the visible rows in place when
  an estimate is replaced by a measurement (like `overflow-anchor` in browsers). The first step of 2.2 (DataGrid and TreeView).
- The tree row expander button gets the "has a branch" and "expanded" flags right from the list binding (the new
  `NodeContent::branch` field) rather than through the `{$hasChildren}`/`{$expanded}` expressions: the arrow is visible from
  the first frame, and the branch flag is no longer kept as a "true" text in an alien field.

### Fixed
- A clip (`overflow="hidden"`, `Scroll`) under a rotation or a scale is now intersected with the ancestor clip of the same
  transform: previously the content could leave a rotated box (found by the review T-66).
- A damaged `persist` attribute value in the settings file (for example `position="abc"` of a splitter) no longer prevents
  the start: the attribute is skipped with a warning to the log, the window opens with the markup. Previously the schema
  error left the window opening, and the program did not start (found while working on saving the columns, 2.2.3).
- Linux (X11): the keypad keys without NumLock — Home, End, PageUp, PageDown, the arrows, Insert, Delete — work
  as navigation, with NumLock they give digits. Previously they arrived as an unknown key (found by the manual check T-62).
- A vertical `Stack` no longer shrinks items below their content when a neighbor `Scroll` or `DataGrid`
  with `grow="1"` takes all the room (an automatic minimum, as `min-height: auto` of CSS flex items): previously
  the rows above a scroll were clipped, and the search field in `samples/models.xml` went past the panel top. Scrolled boxes
  (`Scroll`, `DataGrid`, `overflow="hidden"`) still shrink down to zero; horizontally the behavior is unchanged —
  a text shrinks and is cut by an ellipsis.
- Windows, UI Automation: running out of memory while reading an element property (`GetPropertyValue`) or selecting a row
  (`AddToSelection`) no longer lets a C++ exception out into UI Automation — the client gets `E_OUTOFMEMORY`. A C ABI
  callback that throws a C++ exception no longer leaves `gran_event_set_cell` a reference to a gone event
  (found by the review T-75).

## [0.2.0] — 2026-11-16

The second release: the frame of large programs' windows (2.1), the preparation for macOS (M1–M6 — the core, the shaders
and the Metal backend, the Cocoa window; checked only on the CI runners, macOS support is preliminary until a check on a
real Mac), CI on every push and the release build by tag with prebuilt archives for Windows (MinGW, MSVC `/MT` and `/MD`)
and Linux (GCC 8 and GCC 10+), UTF-8 paths on Windows (the own `gran::fs` layer). The incompatible change is the paths in
the `res::` resource API as UTF-8 strings (the section below). Requires Beresta 2.2.1 or later.

### Added
- The release build by tag (P.2): `.github/workflows/release.yml` checks the tag against `gran_version.h` and the
  CHANGELOG section, builds after the unit tests the Linux x86_64 archives for the program compiler —
  `…-linux-x86_64-gcc8.tar.gz` (GCC 8.3 in the Astra Linux SE 1.7 image) and `…-linux-x86_64-gcc10.tar.gz` (GCC 10.3 in
  the ALT p10 image, for GCC 10 and newer) — and the `…-windows-x86_64-mingw.zip`, `…-windows-x86_64-msvc.zip` (`/MT`) and
  `…-windows-x86_64-msvc-md.zip` (`/MD`, as in a new Visual Studio project; CMake — `-DGRAN_MSVC_DYNAMIC_RUNTIME=ON`) archives (the Gran
  and Beresta headers, `libgran`, `libberesta`, `gran_c`, `gran_rcc`, `gran_snapshot`, the schema, the samples, the
  documentation, `BUILD_INFO.txt`), `SHA256SUMS.txt` and the GitHub release with the notes from CHANGELOG; a manual run
  builds the archives without a release. `.gitverse/workflows/release.yml` repeats the release on Gitverse with the same
  files. Described in `docs/building.en.md`, "Prebuilt Release Archives".
- `gran::programArguments(argc, argv)` (`gran/utils/program_arguments.hpp`) — the command line arguments in UTF-8 on every
  OS (on Windows from `GetCommandLineW`); `gran_snapshot`, `gran_gallery`, `gran_editor` use it.
- The macOS window (step M6): the Cocoa platform `src/platform/cocoa/` (Objective-C++ with ARC) — a window with
  `CAMetalLayer`, Retina (`backingScaleFactor`, `DPI_CHANGED` on a monitor change), the mouse in points, Control+click is
  the right button, the wheel and precise trackpad scrolling, keys by the physical code with Cmd = `Mod`, text through the
  input method (`NSTextInputClient`, the IME minimum), Control+Tab is Mod+Tab, the `NSPasteboard` clipboard, `NSCursor`
  cursors, `NSOpenPanel` / `NSSavePanel` file dialogs, a custom frame under a transparent title, the window place; "Quit"
  (Cmd+Q) and the close button give the usual `CLOSE`. The Metal backend draws into the window (`nextDrawable`,
  `presentDrawable`, `displaySyncEnabled` = vsync). All the examples except `chat` are built on macOS. An in-process window
  test (`gran_macos_tests`): the window frames and pixels, input through `[NSApp postEvent:]`, resizing, the clipboard,
  `wake`, closing — on the `macos.yml` runner. Dragging files and the `NSAccessibility` bridge are not on macOS yet.
- An offscreen Metal backend (step M5): `BackendKind::METAL`, `src/rhi/metal/` (Objective-C++ with ARC) — 2 frames in
  flight, texture uploads as a copy in the same command buffer, the backdrop blur, frame readback; macOS `NATIVE=1` /
  `-DGRAN_NATIVE=ON` (needs the Metal compiler from Xcode), `gran_snapshot --metal`. The backend checks and the snapshots
  against the D3D12 baselines run in `macos.yml` with the Metal debug layer.
- Metal shaders (step M4): the same HLSL → SPIR-V → MSL 2.3 (`make shaders-metal`, needs dxc with SPIR-V and spirv-cross),
  the MSL texts are in `src/rhi/shaders_gen/msl/`; `make metal-check` on macOS builds a metallib with `-Werror` and checks
  the sizes and offsets of the GPU structs against C++ — a `macos.yml` step.
- CI on Gitverse: `.gitverse/workflows/ci.yml` — the Linux x86_64 checks from `linux.yml` as short jobs.
- macOS (step M3): building the core with clang — the Makefile (GNU make 4+, `gmake`) and CMake, including a universal
  x86_64 + arm64 build, macOS 11.0 or newer; all the unit tests on the windowless platform. `NATIVE=0` /
  `-DGRAN_NATIVE=OFF` — the core without an OS window and GPU (on macOS — without Xcode, on Linux — without X11 and Vulkan); an OS window, a file dialog and a GPU backend in such a build are the
  `PLATFORM_NOT_BUILT` exception. The crash report on macOS: the registers from the signal context and the dyld images
  instead of `/proc/self/maps`. A check on every push — `.github/workflows/macos.yml` (a macOS 15 runner: arm64 and x86_64
  through Rosetta). Description — `docs/building.en.md`, "macOS".
- CI on every push: `.github/workflows/linux.yml` (the Makefile with GCC on x86_64 and aarch64 with the GPU checks on
  lavapipe, CMake with Clang, the `NATIVE=0` core without the X11/Vulkan packages, ASan + UBSan, TSan) and `windows.yml`
  (the Makefile with MinGW-w64, CMake with MSVC with the D3D12/D3D11 GPU checks on WARP).
- UI tests without a window and a graphics card (step M2 of the macOS preparation): the window without an OS
  `platform::HeadlessWindow` (a test feeds the events, the clipboard is shared by the process, the scale, file drag and drop,
  the window state for checks), the empty backend `rhi::NullBackend` (`BackendKind::NONE`: a frame is accepted and checked
  but not drawn), `AppOptions::headless` and the test driver `gran::AppDriver` — a loop step, `click`, `hover`, `press`,
  `type`, answers to file dialogs, reading an offscreen frame. Described in `docs/development.en.md`, the "UI tests without
  a window" section.
- The `platform::` contract (step M1 of the macOS preparation): what the common code expects from an OS window — threads,
  the event loop, the scale, keys and modifiers, text and IME, the wheel, the clipboard, the window, drag and drop,
  accessibility, the GPU surface; translating the usual macOS chords into engine events and the result of the Win32/X11
  "leak" search — `docs/architecture.en.md`. `MODIFIER_META` (Win/Super, the physical Control on macOS),
  `WHEEL_NOTCH_PIXELS`, `platform::hostOs()`, shortcut labels by macOS signs: `ui::shortcutSymbols` and
  `ui::shortcutText(shortcut, ShortcutStyle)`.
- Linux: dragging files from file managers (the XDND protocol, version 5) into `onDrop` zones — as on Windows: the
  `DropTarget` state, the "not allowed" cursor outside the zones, local file paths in UTF-8 (`file://`, `%XX` decoded,
  network and other addresses skipped). The `text/uri-list` parser — `include/gran/utils/uri_list.hpp`. The session steps
  (the start with the source types, the drop, the data) are written to the log (INFO, category `x11`). A drop from Nautilus in
  GNOME on Wayland: the Mutter bridge sends XdndLeave right after XdndDrop — the window keeps the session until it gets the data.
- The `<MenuBar>` menu bar (plan 2.1): `MenuItem` items with menus under them; Alt (press and release) and F10 — the focus
  to the bar, the arrows — the neighbor item and its menu, Alt+letter — open a menu at once, a letter in an open menu —
  choose an item, hovering switches the open menu; clicking the bar does not take the focus. Access letters: `_` before
  a letter in the `text` of a menu item or a command (`__` is the sign itself), underlined while Alt is held or the menu is
  open from the keyboard. The `Open` style state (an item with an open menu or submenu, a `ComboBox` with an open list),
  the `MenuBar` and `MenuBarItem` theme styles. UI Automation: the MenuBar type, the AccessKey property, the ExpandCollapse
  pattern on items with submenus. The `Alt` key (`Key::ALT`, the name "Alt" in key events). Example — `samples/editor_frame.xml`.
- The `<ToolBar>` toolbar with `<ToolGroup>` groups and `<Separator>` separators (plan 2.1): flat buttons (the `ToolBarButton`
  theme style), when room is short the tail goes into the menu of the "more" button — items with the same commands, `onClick`
  and enabled state; the `overflowMode` attribute (`asNeeded`, `always`, `never`). `Separator` works in menus too.
  UI Automation: the ToolBar and Separator types, the "more" button named from the message catalog.
- The `<StatusBar>` status bar with `<StatusSection>` sections (plan 2.1): text and bindings in the sections, `sizeGrip="true"` —
  the window size grip at the bar end. The `windowRole="resize"` window role (drags the bottom-right corner; works in a window
  with the system frame too). UI Automation: the StatusBar type, a section is a "polite" live region: its text change is announced
  to screen readers (`Window::accessAnnounce`, the LiveRegionChanged event).
- The `<Splitter>` pane splitter (plan 2.1): two panes and a draggable handle; `position` in pixels or percents, `fixed`,
  the `minFirst`/`minSecond` limits, collapsing `collapse`/`collapsed` by a double click or Enter, the handle keys (the arrows,
  Shift, Home, End), the ↔/↕ cursor, `onChange` after a drag; `persist="position collapsed"` keeps the position (the live
  state is written into the markup before saving, `markup::writeLiveAttributes`). UI Automation: the handle is a Thumb with RangeValue.
- Document tabs (plan 2.1): the `Tabs` attributes `closable` (the cross, the middle button, Ctrl+W and Ctrl+F4 → `onClose`
  with the page), `reorderable` (reordering the headers by the mouse → `onReorder`), `overflowMenu` (the headers that do not
  fit go into a menu at the strip end), tabs from a model (`items` + `<ItemTemplate><Tab …/></ItemTemplate>`),
  Ctrl+Tab and Ctrl+Shift+Tab.
- Dockable panels `<DockHost>` / `<DockPanel>` (plan 2.1): panels at the edges around a center, the panels of one edge are
  tabs, dragging a title to another edge with the place highlighted, the edge length handles, the cross hides a panel;
  the actions `gran:dockShow`, `gran:dockHide`, `gran:dockToggle`, `gran:dockReset`, the `Application::showDockPanel` method;
  the layout is kept in the window settings by the panel ids without `persist`. UI Automation: a panel is a Pane.
- Tearing a dockable panel off into a tool window (plan 2.1, 7b): a title dropped into the middle of the host or outside it
  moves the panel content (the same nodes — the field state is kept) into a window above the main one; closing the window or
  `gran:dockShow` returns it to the edge. `Application::floatDockPanel`.

### Changed
- macOS: `NATIVE=1` / `-DGRAN_NATIVE=ON` (the Cocoa window and Metal) is now the default, as on Windows and Linux; Xcode
  is needed (the Metal compiler), without it the build suggests `NATIVE=0` / `-DGRAN_NATIVE=OFF` at once (the core without
  an OS window). The `GPU_NO_WINDOW` message now means "the window surface is not a CAMetalLayer".
- Input field: Ctrl+← / Ctrl+→ step by words, Ctrl+Backspace / Ctrl+Delete erase a word (on macOS — Option;
  Cmd+← / Cmd+→ — the line edges, Cmd+↑ / Cmd+↓ — the text edges, Cmd+Backspace — up to the line start). The meaning
  of the editing chords is chosen by the field by the OS (`input/internal/text_keys.hpp`) and only when it handles the key:
  the platform no longer translates Option+← into Mod+←, so outside a field such presses do not run `Mod+Left` commands.
  Alt+arrows in a field on Windows and Linux no longer move the caret (these are command chords, like "Back" in a browser).
  A line break stops a word step. macOS: Option+↑/↓ — a paragraph, Control+A/E/K — the paragraph edges and erasing to
  its end; Cmd+Y is a program command, not redo. Ctrl+Enter in a single-line field goes to the commands.
- The platform contract: the event order (`RESIZE` and `EXPOSE` are not ordered, the size comes from `pixelSize()`;
  `FOCUS_LOST` cancels the press without a click, the window releases the OS mouse capture).
- Wrappers and C ABI: the modifier bits by name — `Modifiers.MOD` (Ctrl, Cmd on macOS), `SHIFT`, `ALT`, `META`
  (Python, C#, Java) and `GRAN_MODIFIER_*` (C).
- The `Application::run()` loop is split into steps (`app::runLoopStep`): `AppDriver` runs the same step without sleeping.
  The input unit tests use `HeadlessWindow` instead of 14 identical window stubs.
- `MODIFIER_CONTROL` is "Mod": Ctrl on Windows and Linux, Cmd on macOS (as in Qt). `ui::shortcutText` picks the label
  look by the build OS. On macOS the settings are in `~/Library/Application Support/<program>`, the log is in
  `~/Library/Logs/<program>`.
- Windows: Alt+letter and a single Alt no longer go to the window system menu handling — no error beep and no
  "invisible" system menu mode where the next keys got lost; Alt+space still opens the system menu. Characters with
  Alt (`WM_SYSCHAR`, on X11 — characters with Alt held) come as a `CHARACTER` event with the Alt modifier and are not
  typed into inputs.
- `Renderer::render` takes the frame marks as one `render::FrameMarks` structure (the caret, the selection, the access
  letter underlines) instead of two pointers.
- In menu and menu bar item labels the `_` sign now means the access letter: the label `a_b` is shown as `ab` (for the
  sign — `a__b`). `ComboBox` item labels do not change.


### Incompatible Changes
- Resources: `res::readManifest`, `res::readFile`, `res::openStream` and `res::expandFolder` take the path as a UTF-8
  string (`const std::string&`) instead of `std::filesystem::path`; `ManifestFile::source` and `Manifest::location` are
  strings too. Was `readManifest(std::filesystem::u8path(p))` — now `readManifest(p)`.

### Fixed
- Windows: files with symbols outside the ANSI code page in the path (Cyrillic under an English locale, Chinese folder
  names) did not open — fonts (`MappedFile`, `CreateFileA`), images, component libraries, `openWindow` and `loadFile`
  markup. Paths in the engine are now always UTF-8: the own `gran::fs` layer (`gran/utils/file_system.hpp`) converts them
  to UTF-16 for the Windows wide APIs; POSIX on Linux and macOS. `std::filesystem` remains in the Gran code only at the
  Beresta boundary (`u8path`).
- Windows: the sample programs got `argv` in the ANSI code page — a path like `C:\Проба 日本\a.xml` did not open
  (`gran_snapshot`, `gran_gallery`, `gran_editor`); the arguments are UTF-8 now (`gran::programArguments`).
- The path layer (code review): on Windows a dangling symbolic link or junction looked like an existing file — now the
  information comes from the target, as `stat` on POSIX, and `removePath` deletes the link itself; paths longer than 260
  symbols work (the `\\?\` form); `joinPath("//server/share", "/sub")` keeps the network root.
- Settings: on saving the stream is closed before the check — a buffer flush error no longer replaces the working
  `settings.xml` with an incomplete file, and the incomplete `.tmp` is deleted; the same in `gran_rcc`.
- Makefile: with GNU make 4.2 (Astra Linux SE 1.7 and other old systems) every `make` call rebuilt the whole engine —
  the `obj/.flags` flags stamp was read with the final newline and did not match itself.
- macOS: the log and the crash reports — `~/Library/Logs/<program>/logs` and `…/crashes`; earlier the reports of all programs
  would have gone to the shared `~/Library/Logs/crashes` (found by the first CI run on macOS).
- An `AppDriver` declared before `Application` touched its state after the application was destroyed (use-after-free).
  Now the "run()" time is kept by the application itself, and driver calls after its destruction throw `GranException` (remark T-44).
- A repeated `AppDriver::start()` removed the wake target: `post` tasks from other threads did not wake the window.
- A focus loss in the middle of a press: the Windows and X11 window releases the OS mouse capture, and releasing the button
  after it gives no double click.
- A chord with `MODIFIER_META` (Win/Super, the physical Control on macOS) matched a command without the modifier.
- Windows: the horizontal wheel (wheel tilt, touchpad) scrolled the opposite way — the `WM_MOUSEHWHEEL` sign is now
  as in X11.
- Document tabs: reordering by the mouse changed the order in the tree, but the headers stayed at their old places (the strip
  took the previous placement from the layout cache), and a header hidden in the menu was drawn over the menu bar.
- Dockable panels: a panel moved to an edge that already has panels showed its content without its title in the strip —
  it looked like overlapping the neighbouring panel or disappearing.
- Linux: the `.stack` file of the crash report sometimes stayed empty — when the stack pointer was closer than 4 KB to the stack
  top (it depended on ASLR); now the stack is written by page boundaries, up to the very top.
- Rebuilding a node through the live markup (`setMarkupAttribute`, restoring the settings) duplicated the parts the engine
  builds: the toolbar "more" button, the status bar and splitter handles.
- `Application::remove` of a `Tab` page left its header in the tab strip — now the header is removed together with the
  page, the choice moves to a remaining tab.
- Gallery, `samples/platform.xml`: "Save as…" only showed the chosen path and wrote nothing — now it writes a text file
  and reports "Saved: path" (found by the T-8 manual check).
- Gallery: an unknown key (for example, `–vulkan` with an en dash instead of two hyphens) is no longer taken as the markup
  file name — an "unknown key" message with a hint is printed.

### Security
- Damaged PNG files and fonts (code review T-41): a Huffman code length above 15 and a request for more than 24 bits in
  `readBits` are a parse error, not a write past the array and an undefined shift; the unpacked PNG row size is computed
  in 64 bits (32-bit builds). A composite glyph: the whole component record is checked against the glyph end before
  reading, the nested glyph index against `numGlyphs`, and the number of visited glyphs per outline is limited (a glyph of
  hundreds of components referring to itself hung the parsing: k⁸ calls). A simple glyph: the instruction length and the
  contour ends are checked before reading.
- Numbers from the markup, styles and the settings file no longer cause undefined behaviour. Hundreds of digits (∞, and in the
  fractional part — NaN) and values outside the `float` range are now a parse error. Integer attributes and properties (`maxLength`,
  `rows`, the font weight, `steps(n)`, integer properties) are range-checked before the cast to an integer type: previously
  `maxLength="99999999999999999999"` passed the schema (`xs:positiveInteger` has no upper bound) and gave UB on the cast to
  `size_t`. The window size in the settings is `xs:int`; `inf` in settings numbers and `setVariableNumber(∞/NaN)` are rejected
  (in the C interface — `GRAN_INVALID_ARGUMENT`).
- The virtual list window bounds the row numbers in `double` before the cast to `size_t`.
- Static analysis: `.clang-tidy` (bugprone, cert, clang-analyzer with `EnumCastOutOfRange`, concurrency, performance), how to run —
  `docs/building.en.md`. The C interface argument checks are visible to the analyzer; `static_assert` on the style ↔ platform/text
  enumeration pairs and name tables; the keyword table size is deduced from the type.

## [0.1.0] — 2026-11-09

The first release with a version number. Includes everything done up to 2026-11-09: roadmap stage 1, "Program Foundation", and the fixes
found by manual checks, including those on the Intel + NVIDIA test stand (Windows and Linux).
Requires Beresta 2.2.1 or later.

### Added

- **Versions and compatibility guarantees:** `include/gran/gran_version.h` (the only place with the version number,
  `GRAN_VERSION_*`, `GRAN_VERSION_AT_LEAST`, `GRAN_ABI_VERSION`), `include/gran/gran_export.h` (`GRAN_API`,
  `GRAN_DEPRECATED`, `GRAN_EXPERIMENTAL` and short guarantees for `release/X.Y` branches); C interface functions
  `gran_version_number` and `gran_version_string`; CMake takes `project(VERSION)` from the header;
  [docs/versioning.en.md](docs/versioning.en.md) and the public [roadmap](docs/roadmap.en.md).
- **Quality checks:** sanitizer builds — `make DEBUG=1 SANITIZE=address,undefined` (Linux, GCC/Clang)
  and CMake `-DGRAN_SANITIZE=address` (MSVC); manual check tasks for a person — [tests/manual](tests/manual/README.md)
  (live window, RenderDoc frame capture, device loss, long sessions, accessibility).
- **Markup and schema:** XML markup with XSD 1.1 validation during parsing (value types, `xs:assert`,
  `xs:key`/`xs:keyref`), styles in CSS syntax, cascade with themes and states, transitions and keyframe animations.
- **Elements:** `Window`, `Stack`, `Grid`, `Canvas`, `Box`, `Scroll`, `Text`/`Span`, `Image`, `Icon`, `Button`, `Input`,
  `TextArea`, `CheckBox`, `Switch`, `RadioButton`, `Slider`, `ProgressBar`, `ComboBox`, `Tabs`, `Popup`, `MenuItem`,
  `Dialog`, `WebView` (Windows, WebView2); window with its own frame (`titleBar="custom"`).
- **Layout:** subset of flexbox, Grid (`fr`, `minmax`, cell merging), local reflow,
  virtual lists.
- **Text:** own TrueType/TTC parsing with `kern` and `GPOS` kerning, precise area rasterization, glyph atlas,
  line wrapping, justification, selection and clipboard.
- **Rendering:** Direct3D 12 and Direct3D 11 on Windows, Vulkan 1.0 on Linux (loaded via `dlopen`), software
  WARP and lavapipe devices, background blur, `gran_snapshot` — off-screen frame.
- **Stage 1 "Program Foundation":** event model with capturing and bubbling and node dragging (1.1);
  commands and hotkeys `<Command>` (1.2); undo and redo (1.3); live document and partial markup reloading
  (1.4); XPath 1.0 binding expressions (1.5); components and component libraries (1.6); models —
  lists, trees, sorting and filtering, selection, JSON and XML sources (1.7); modal windows and owner windows,
  task pool, log and crash report, resources inside exe (`gran_rcc`, `res:/`), settings in XML (1.8).
- **Platforms:** Windows 10/11 (Win32, UI Automation), Linux (X11/XWayland), tested on Astra Linux SE 1.7 and 1.8,
  Alt p10 and p11, Red OS 7.3 and 8.
- **Other languages:** shared `gran_c` library with C ABI 1, Python wrappers (`ctypes`), C# (P/Invoke), Java (FFM).
- **Build:** Makefile with auto-dependencies and CMake; MinGW-w64, MSVC, GCC, Clang.
- The `GRAN_ADAPTER` environment variable — an explicit choice of the video card by a part of its name (D3D12, D3D11, Vulkan);
  no such card — the `GPU_ADAPTER_NOT_FOUND` error rather than a silent switch to a software adapter.
- `gran_linux_tests --hardware [--window]` — Linux GPU tests on a real video card (previously lavapipe only).
- The Intel + NVIDIA, Windows + Linux [test stand](docs/test_stand.en.md): hardware, commands and run results.

### Fixed

- Undefined behaviour (found by UBSan): `saveState` dereferenced a null program pointer when a window was closed
  and the window state had been created without an `Application` (window layer unit tests).
- Found by manual testing (2026-11-06):
  - the selection in a tree (`TreeList`) was lost when a branch was collapsed and expanded; now the marks of the hidden
    descendants come back on expansion, and the current record moves to the parent on collapse
    (`ListSource::hasRowKeys`/`rowKey`);
  - the selection highlight slid to a neighbouring record after a tree branch collapse or a removal of a record above
    the selected one: the list binding recomputed it by the old copy positions — now it recomputes after its own changes;
  - Ctrl+Shift+arrow in a list only moved the current record — now it extends the range keeping the former marks;
  - `make DEBUG=1` after a release build did not rebuild the object files — the programs had no debug information;
    the Makefile keeps the flags line in `obj/.flags` and rebuilds everything when it changes;
  - log warnings in the Windows console were unreadable (UTF-8 in code page 866) — now through `WriteConsoleW`;
  - the GPU device loss record did not name the reason — now with the `GetDeviceRemovedReason` code
    (`DXGI_ERROR_DEVICE_HUNG (0x887A0006)` etc.).
- Windows: after quickly dragging the window edge the window froze for seconds (on Intel UHD 630 — up to 3 s for
  300 steps), black and white strips flashed at the edges. Every size change event accumulated in the modal loop
  recreated the swap chain for a size no longer needed; now the size is taken from the current window, and the extra
  recreations are skipped. The regression test is "live resize storm" in `gran_render_tests`.
- Windows: while the window edge was quickly dragged back and forth, white and black strips flashed at the growing edge
  (Intel — in a third of the monitor frames, NVIDIA — in every tenth). DWM shows the window of the new size before the
  GPU frame, and the grown strip showed the unpainted window surface. Now the window paints it with its solid
  background (`WindowDesc::background`, `WM_ERASEBKGND`), and the strip blends with the background. The measurement is
  `gran_render_tests --hardware --resize-artifacts`: a real mouse and monitor frames through Desktop Duplication (on the
  stand only).
- Windows, NVIDIA: while the edge was dragged the window sometimes turned completely black for 1–5 s — on the monitor
  only, a screen recording does not see it. The mouse gave several size changes per screen refresh, and for each the
  window recreated its buffers and sent a frame. Only every seventh frame reached the monitor, and the NVIDIA hardware
  planes (MPO) went dark from such a stream. Now while dragging the window waits for the DWM composition after every
  frame (`DwmFlush`): more than half of the frames reach the screen, and there is no black.
- Linux (X11/XWayland, Intel and NVIDIA): while the window edge was dragged with the mouse, the window flickered solid
  black, and on NVIDIA it could stay black after the mouse stopped. Three causes: the X11 window background was black,
  and on every resize the X server filled the whole window with it; a frame for which `vkAcquireNextImageKHR` returned
  `OUT_OF_DATE` was lost without a retry; every ConfigureNotify recreated the swap chain. Now the background is the
  `<Window background>` color, the old content is kept on resize (`NorthWestGravity`), the frame is retried right after
  the chain is recreated, and of the queued ConfigureNotify events only the last one is taken. Measured on the stand
  (240 fast resizes): black frames were 238 (NVIDIA) and 179 (Intel), now 0.
- Linux (X11/XWayland, GNOME): while the right window edge was dragged, a background strip flickered: Mutter showed the
  window of the new size before the GPU frame. The window now takes part in the `_NET_WM_SYNC_REQUEST` resize
  synchronization (an XSync counter, answered after a frame of the new size), and the manager waits for the frame.
  libXext is loaded at run time (`dlopen`), no new build dependencies. The answer goes when the frame is already in the
  window: Vulkan waits for it to be shown (`VK_KHR_present_wait`, a Vulkan 1.1 instance; at most 100 ms; no extension —
  as before); on Intel the worst answer to the manager is 145 ms instead of over 200. The remaining flicker at the right
  edge is the empty inside of the GNOME frame for X11 windows (`mutter-x11-frames`), the same for other X11 programs;
  windows with their own title bar (`titleBar="custom"`) do not have it.
- The CMake + MSVC build with `-DGRAN_SANITIZE=address` did not link (LNK2038 `annotate_string`): the sanitizer is now
  applied to Beresta as well.
- MSVC 14.44 (Visual Studio 2022): in release builds markup with a color like `#172033` was rejected by the schema — fixed
  in Beresta (a workaround for an optimizer bug when compiling the `a|b|c` choice of XSD regular expressions).
- Linux: on a failure of the card chosen by `GRAN_ADAPTER` the backend no longer replaces it with the software lavapipe.
- CMake: the `gran_crash_reports` crash probe is not built with a sanitizer (ASan intercepted the deliberate crash, the test hung).
