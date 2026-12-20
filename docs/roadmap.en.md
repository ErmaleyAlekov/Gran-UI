# Gran UI Roadmap

[Русский](roadmap.md) · **English**

← [Back to the overview](../README.en.md)

> **This is a living document.** Here is only what has not been done yet and ideas for the future. The order of tasks, their composition
> and deadlines **will change** as the engine develops: based on user feedback, what is discovered during implementation, and as new tasks appear. Dates are guidelines, not promises. Done items are moved to the [CHANGELOG](../CHANGELOG.en.md), versioning rules are in [docs/versioning.en.md](versioning.en.md).
>
> Updated: 2026-11-20 (step 2.2.6 — table and tree accessibility, a check of edits by code — is done; earlier 2.2.3–2.2.5; 0.2.0 is released; macOS M1–M6 are done,
> the direction is paused until a real Mac. The customizable interface in section "C" shipped in 0.3.0 and was verified for 0.4.0.)

## Table of Contents

1. [Direction](#direction)
2. [First Priority: macOS without an Own Mac](#first-priority-macos-without-an-own-mac)
3. [Releases](#releases)
4. [Production Readiness](#production-readiness)
5. [Architectural Risks](#architectural-risks)
6. [Stage 2. Controls for Large Programs](#stage-2-controls-for-large-programs)
7. [C. User-Customizable Interface](#c-user-customizable-interface)
8. [Stage 3. Appearance, Printing, Networking](#stage-3-appearance-printing-networking)
9. [Stage 4. Russian OS](#stage-4-russian-os)
10. [Stage 5. Interface in Games](#stage-5-interface-in-games)
11. [Cross-cutting Tasks](#cross-cutting-tasks)
12. [Follow-ups to Completed Work](#follow-ups-to-completed-work)
13. [Postponed](#postponed)
14. [Future Ideas](#future-ideas)

## Direction

The main goal is **an own foundation for desktop programs of any complexity for any order**: Windows, Linux (including
the Russian OSes — Astra Linux, Alt, RED OS) and macOS; programs are written in C++ or through the Python, C#, Java wrappers. The second line is the interface inside games on the same core. There is no intention to repeat everything that exists in Qt: the engine grows from the tasks of real programs.

Rules for each item in the plan:

- works on Windows **and** Linux; new items are checked with unit tests and screenshots;
- new elements and attributes are immediately added to the `gran-ui.xsd` schema, accessibility (UI Automation) and C-interface with Python, C#, Java wrappers;
- RU and EN documentation is updated in the same change;
- the overarching idea is to use Beresta not only at load time: live DOM, XPath (bindings, queries, tests),
  XSD (markup validation, input field types, design rules through `xs:assert`), SAX (large data),
  XInclude (file assembly).

Stage 1 "Program Foundation" is complete (events, commands, undo, live document, binding expressions, components,
data models, windows, and program) — it is included in version 0.1.0.

## First Priority: macOS without an Own Mac

Decision of 2026-11-12: the macOS preparation is the **first priority**, ahead of the stage 2 items. There is no own Mac yet
(the purchase comes later), but most of the work can be done and checked right now: the repository is public, and for public
repositories the standard GitHub Actions runners, including macOS on Apple Silicon, are free. The former remark about expensive
macOS minutes (a multiplier for a private repository) no longer applies.

| Step | What | How it is checked without a Mac |
|---|---|---|
| **M1** ✓ | Done 2026-11-13 ([architecture](architecture.en.md#the-platform-contract-platform)): the `platform::` contract (window, event loop, keys with `Mod` = Ctrl/Cmd, IME, clipboard, cursors, fractional scale, precise scrolling) in the architecture docs; a search for Win32/X11 "leaks" in the shared code | code review, Windows/Linux builds |
| **M2** ✓ | Done 2026-11-13 ([tests without a window](development.en.md#ui-tests-without-a-window-appdriver)): a windowless platform for tests (events from the test, the frame from memory), R.1 and C.2 | `make test` on Windows and Linux |
| **M3** ✓ | Done 2026-11-14 ([building on macOS](building.en.md#macos)): the core without an OS window is built with clang (the Makefile — `gmake`, CMake — including a universal x86_64 + arm64 build), all the unit tests and the crash report pass on a macOS 15 runner (x86_64 — through Rosetta); the `macos.yml` workflow, as well as `linux.yml` and `windows.yml` — on every push | a macOS runner in CI |
| **M4** ✓ | Done 2026-11-15 ([MSL shaders](../src/rhi/shaders_gen/msl/README.md)): the same HLSL → dxc → SPIR-V → MSL 2.3 (spirv-cross is a tool like dxc, not an engine dependency), `make shaders-metal`; `make metal-check` builds a metallib with `-Werror` and checks the GPU struct layout against C++ | compiling the shaders on a macOS runner |
| **M5** ✓ | Done 2026-11-15 ([offscreen Metal](building.en.md#offscreen-metal)): the `src/rhi/metal/` backend — the device, the frames-in-flight buffers, textures, passes, the backdrop blur, frame readback; the runner has a Metal device (Apple Paravirtual device) — the snapshots are compared with the D3D12 baselines with a tolerance on the shape edges | a macOS runner: the Metal debug layer and shader validation, snapshots |
| **M6** ✓ | Done 2026-11-15 ([the Cocoa window](building.en.md#the-cocoa-window)): the `src/platform/cocoa/*.mm` platform — a window with CAMetalLayer, Retina, the mouse, the wheel and precise scrolling, the keyboard with `Mod` = Cmd, text through the input method (the IME minimum), clipboard, cursors, file dialogs; Metal draws into the window; `NATIVE=1` is the default on macOS, the windowed examples are built. Next on macOS: dragging files and the NSAccessibility bridge — **the direction is paused** until a check on a live Mac (the trackpad, IME, Retina, VoiceOver) | a macOS runner: the in-process window — the window frames and pixels, input through `[NSApp postEvent:]`, resizing, clipboard, `wake`, closing |

What cannot be checked without a Mac waits for buying a Mac or renting a cloud Mac at checkpoints: the trackpad and inertia,
IME (CJK, dead keys), VoiceOver, the font look on Retina, signing and notarizing the `.app`. MoltenVK is not used: it is a
third-party library (the "no dependencies" rule), and on a runner without a GPU it would not give a live frame either.

## Releases

How branches are structured and what is guaranteed on a release branch — in [docs/versioning.en.md](versioning.en.md).
A minor version is released when its main plan item is ready; patch versions as fixes land
(a serious bug is fixed within a week). The dates were recalculated on 2026-11-16 from the actual pace: stage 1
(eight items) took about two weeks, 2.1 together with macOS M1–M6 — a week; a large stage 2 item takes about a week,
the code editor (2.5) and the stabilization take longer. The manual checks set the pace too: a release waits for the
"blocks the release" tasks.

| Version | Target | Main Content |
|---|---|---|
| **0.1.0** | released 2026-11-09 | First release with a tag: stage 1 completely, semantic versions, `gran_export.h`, sanitizer builds, the first manual check tasks (P.16), `release/0.1` branch |
| **0.2.0** | released 2026-11-16 | 2.1 Window frame; macOS without a Mac — M1–M6 (the Cocoa window is preliminary, checked only in CI); CI on every push (P.1) with sanitizers and GPU debug layers (P.16); the release build by tag with Windows and Linux archives (P.2); `release/0.2` branch |
| **0.3.0** | released 2026-11-28 | 2.2 TreeView and DataGrid, ABI checks on release branches (P.3, P.4), video memory accounting and a device loss test (R.2), and the customizable interface (C.1–C.7) |
| **0.4.0** | December 2, 2026 | 2.3 Input controls and forms, `<WebView>` fallback content (R.5), and verification of the customizable interface (C.1–C.7) |
| **0.5.0** | late December 2026 | Scope to be confirmed after moving 2.3 and R.5 into 0.4.0 |
| **0.6.0** | early January 2027 | 2.4 Feedback (notifications, indicators, wizard) |
| **0.7.0** | January 2027 | 2.5 Text for editing (formatted text editor, code editor, IME) |
| **0.8.0** | late January 2027 | 2.6 Charts for dashboards |
| **0.9.0** | February 2027 | Stabilization: integration package (P.5), fuzzing and sanitizers (P.7), analyzers (P.8), wrapper versions (P.6) |
| **1.0.0-rc.N** | February–March 2027 | Candidates: API, schema and overlay format freeze, only fixes, testing on AMD/NVIDIA/Intel (P.12) |
| **1.0.0** | March 2027 | First stable version: from here on, incompatible changes only in 2.0 |
| **1.x** | from spring 2027 | One minor version per item of stages 3–5, roughly every 2–4 weeks |

The condition for 1.0 release is not a date, but readiness: stage 2 and section C are complete, items P.1–P.8 and P.16 are done, the architectural risk work marked "before 1.0" (R.1–R.3) is done,
manual check tasks marked "blocks the release" are closed, C-ABI and markup schema
are reviewed for "what is shameful to freeze" (if necessary, ABI is increased to 2 **before** 1.0), and at least one
minor version has lived without incompatible changes.

## Production Readiness

The December 8, 2026 pre-RC checks verified compatibility of the C ABI and UI markup
with `v0.4.0` on Windows and Linux, as well as structural compatibility of the overlay XSD.
The current Windows 11 build rendered hardware D3D11 and D3D12 frames on an AMD RX 9070.
The November 8 stand build also rendered frames on an NVIDIA RTX 3060 and Intel UHD 630.
Candidate acceptance still requires P.12 hardware runs on the candidate build, visual CJK IME
verification, the R.2 long-session check and R.3 work on text clusters and glyph atlas pages.

Recommendations without which it is hard to use the engine in serious programs. P.N numbers are used in the release table.

**P.1. Continuous Integration (CI).** GitHub Actions and Gitverse run checks on pushes and pull requests.
GitHub covers Windows (MinGW and MSVC, WARP), Linux (GCC and Clang, lavapipe) and Astra 1.7 (GCC 8).
Gitverse covers Linux x86_64. The main builds treat compiler warnings as errors.
Python, C# and Java tests run after the C ABI build. Confirm the runs on hosted runners and verify that
failed required checks block merges into `main` and `release/*`.

**P.2. Release Build by Tag.** *Done 2026-11-15* ([release archives](building.en.md#prebuilt-release-archives)): the `vX.Y.Z` tag builds the Windows x64 (MinGW and MSVC) and Linux x86_64 (GCC 8 in the Astra 1.7 image and GCC 10 in the ALT p10 image) archives with the headers, the libraries, `gran_c`, `gran_rcc`, `gran_snapshot`, SHA-256 and the notes from CHANGELOG — on GitHub and Gitverse.
The Linux aarch64 build on Ubuntu 24.04 checks the ELF architecture. The archive still needs verification on ARM.
The macOS universal archive awaits testing on a Mac. Archive signing is tracked in P.9.

**P.3. Binary interface verification.** Implemented 2026-11-27. Windows and Linux builds check the size and field offsets of public C structures. CI checks the exported functions, signatures, callback types and constants against the release tag. Pull requests targeting `release/X.Y` use the strict `vX.Y.0` baseline.

**P.4. Markup compatibility.** Implemented 2026-11-27. CI compares the UI schemas and runs Beresta on samples, test XML and documentation examples from the baseline. Minor releases can extend the schema with compatible elements and optional attributes. Changes to existing constraints require an explicitly reviewed correction.

**P.5. Integration Package.** `cmake --install` distributes headers, libraries, and `GranUIConfig.cmake` with `GranUIConfigVersion.cmake` (compatibility `SameMinorVersion` up to 1.0, `SameMajorVersion` after), so the program writes `find_package(GranUI 0.3 CONFIG REQUIRED)`; file `gran-ui.pc` for pkg-config; correct soname for the Linux library `libgran_c.so.<ABI>`; VERSIONINFO resource with the number from `gran_version.h`, icon, and manifest for `gran_c.dll` and example programs. The build requires Beresta 2.4.0 or later. External C and C++ programs verified installation and relocation on Windows and Linux.

**P.6. Version in Wrappers.** Python `granui.__version__`, C# `AssemblyVersion`, Java `Implementation-Version` take the number from `gran_version.h`; on loading, the wrapper compares `gran_abi_version()` (already exists) and logs a warning if the minor version of the DLL differs from its own. The checks are implemented. See the [bindings guide](bindings.en.md) for the AssemblyVersion transition.

**P.7. Sanitizers and Fuzzing** (cross-cutting task C.4). Before 1.0, mandatory: nightly test runs with ASan and UBSan, TSan on a task pool, `post` and data source streams; fuzzers for markup, styles, PNG, JPEG, SVG, TrueType fonts, and JSON; found inputs — into the test suite. A nightly schedule and reproducible tests generating valid inputs for all seven formats are in place.
Under ASan and UBSan in WSL Debug, `gran_tests --parsers` passed 105/105 tests with `GRAN_TEST_SEED=4294967295`.
Both new groups passed: rejection of incomplete XML, SVG and JSON and invalid padding, and rejection of truncated PNG, JPEG and TrueType. Exit code 0. With leak checking enabled, ASan, LSan and UBSan reported no issues.

**P.8. Static Analysis.** *Started 2026-11-12:* `.clang-tidy` in the repository, the first run triaged (bugs fixed,
clang-analyzer findings — 0; the rest is noise and deliberate places). Windows and Linux CI now checks changed files in pull requests and all translation units of the main build and tests nightly. The first hosted run is pending.
clang-tidy (groups bugprone, cert, performance, concurrency), MSVC `/analyze`, cppcheck — in CI, no accumulated "debt": new warning — failure.

**P.9. Supply Chain Security.** Signed tags (`git tag -s`), SHA-256 and archive release signatures, SBOM in CycloneDX format (engine, Beresta, system libraries), Authenticode signature for exe and dll on Windows, table of supported versions and response times for vulnerability reports in [SECURITY.md](../SECURITY.en.md).

**P.10. Upgrade Documentation.** In each minor version — a "How to Upgrade from 0.X to 0.Y" section with before/after examples; API reference, generated by its own generator from bilingual header comments; website documentation with version switcher.

**P.11. Performance as Regression** (cross-cutting task C.5). Measurements of startup, memory, frame time, and program size on standard markups in CI; more than 10% degradation without explanation — failure.
**Completed.** The [Gran UI workflow](../.github/workflows/performance.yml) checks the four medians for the C.5 form using an interactive runner on the reference Windows machine. The reference machine uses the RX 9070. All four checks passed in the [first run from main](https://github.com/ErmaleyAlekov/Gran-UI/actions/runs/50478258979).

**P.12. Hardware and OS Testing.** Before each minor version — AMD, NVIDIA, and integrated Intel GPUs; OS — Windows 10 22H2, Windows 11, Astra Linux SE 1.7 and 1.8, Alt p10 and p11, RED OS 7.3 and 8, Ubuntu LTS. Result — table in the release description.
On 2026-12-19, the clean `41b2a478` build passed all four D3D11/D3D12 hardware runs on Windows 11 with NVIDIA RTX 3060 and Intel UHD 630 (36/36 checks). ALT p11 passed the Vulkan backend and device-recovery checks and 31 snapshots per device. Initially, the Intel live window suite passed on the first run and the NVIDIA suite passed on retry after an XDND failure. Both live window suites passed on the first attempt after fixing the XDND test peer coordinate race. [Stand results](test_stand.en.md). The remaining P.12 operating-system combinations still need testing.

**P.13. Thread Contracts and Lifetime.** Each public class and function in the header specifies: which thread to call from, who owns the object, what makes references invalid. Thread checks already in the C interface are propagated to `gran::Application` in debug builds.

**P.14. Observability.** Log level from environment variable and settings; at the start of the log — engine version, ABI, Beresta, OS, GPU, and selected backend (part already written), so a crash report immediately indicates where it occurred.

**P.15. Markup Schema Version.** Each minor version schema is published at a constant address, and markup can specify the required version (attribute or namespace) — then the editor checks it with the schema of the engine version it was written for, and the engine warns about markup from a newer version.

**P.16. Quality loop for code written with AI.** Most of the engine's code is written by language models under human control, and errors in shaders, GPU buffers, and manual memory management do not immediately cause crashes—they corrupt frames or memory after a few minutes. Therefore, each major enhancement has three levels of verification:
1. **Automated:** unit tests and frame snapshots; builds with sanitizers—`make DEBUG=1 SANITIZE=address,undefined test` on Linux (GCC/Clang), CMake `-DGRAN_SANITIZE=address` with MSVC on Windows (implemented in 0.1.0); TSan for thread code; Valgrind memcheck for own parsers; debug layers of D3D12 (with GPU-Based Validation) and Vulkan (with synchronization validation) when running snapshots—any message from the layer is considered an error.
2. **Shader and GPU structure rules:** dxc with `-Wall -WX`, SPIR-V `spirv-val` check, `static_assert` on the size and offset of each structure, common to C++ and HLSL, index restrictions in shaders in debug builds.
3. **Human in the loop:** after each major enhancement, detailed manual verification tasks are prepared ([tests/manual](../tests/manual/README.md)): live window, how the frame looks, frame capture in RenderDoc or PIX, debugging check, long sessions, real GPUs, and Linux desktops. In the analysis of each task, it is noted what the person found and what the automation missed—this becomes a new automated check.

In CI (P.1), this set is run on every commit: sanitizers—on Linux, debug layers—on WARP and lavapipe.

## Architectural Risks

Areas where the engine may "hit a wall" as it grows, and what we do in advance to avoid rewriting later.
The section is compiled according to the recommendations of the project's lead developer (2026-11-04).

### R.1 Platform portability (preparing for macOS in advance)

**Currently:** Windows 10/11 (Win32) and Linux (X11/XWayland). **Risk:** porting to macOS will require a new window, input, and keyboard abstraction; if the `platform::` interface inadvertently mimics Win32 or X11, the port will become a redesign.
**What we do:**
- describe the `platform::` contract (window, event loop, keys, text input, clipboard, cursors, DPI) in the architecture documentation and check it for "leaks" specific to the OS: physical and logical key codes, `Mod` modifier (Ctrl on Windows/Linux, Cmd on macOS), IME protocol (composition string, candidate window position), precise trackpad scrolling, fractional scaling;
- create a third implementation—a "headless" platform for tests (events are provided from the test, the frame is read from memory): it speeds up interface tests (C.2) and immediately shows where the abstraction holds onto Win32/X11;
- **when:** the contract and the windowless platform are the first priority (steps M1–M2 of the "First Priority" section); the port — steps M3–M6 there.

### R.2 Video memory and long sessions

**Currently:** D3D12, D3D11, Vulkan, software WARP and lavapipe. **Risk:** transitioning between backends (backup path D3D12 → D3D11, device loss, GPU change) requires consistently recreating pipelines, texture caches, and atlases; during sessions in hours and days, video memory can grow and fragment (glyph atlas, texture table, image buffers).

**Implemented for 0.3.0.** RHI memory queries, logging and the `gran_video_memory` example. A regression test compares pixels across the normal graphics recovery path after a synthetic `DEVICE_LOST`. Displaying counters in the inspector is tracked under C.1.

**What we do:**

- video memory accounting: budget and usage through `IDXGIAdapter3::QueryVideoMemoryInfo` and `VK_EXT_memory_budget`, engine counters (atlas, textures, upload buffers)—in logs and in the inspector (C.1);
- large block allocation with suballocation (instead of separate allocation for each resource), reuse of freed areas, compaction of the glyph atlas when fragmentation exceeds a threshold;
- recreation check: a test that forcibly "loses" the device (D3D12 `RemoveDevice`, backend switch on the fly) and compares frames before and after—the scene is stored on the CPU, so the frames must match;
- "long run": a window with animations, scrolling, and image changes for 8–24 hours with process memory and video memory recording every minute; growth beyond the defined threshold—error; manual task on real GPUs;
- **when:** memory accounting and device loss test—0.3–0.5; suballocation and compaction—before 1.0.

### R.3 Text: CJK, OpenType capabilities, right-to-left writing

**Currently:** own TrueType parsing, GPU atlas, kerning, font replacement for CJK. **Risk:** CJK texts (thousands of different glyphs), OpenType capabilities (ligatures, variable fonts), and right-to-left writing will require extending the text shaping engine; if the text model is designed for "one character—one glyph from left to right," this will require a rewrite.
**What we do:**
- already keep the text model ready for growth: clusters (multiple characters ↔ multiple glyphs), separate logical and visual order, cursor and selection—by clusters; tests for this without complex writing systems (Latin ligatures, combining diacritics);
- atlas from multiple pages with eviction of rarely used glyphs— for CJK (together with R.2);
- GSUB (ligatures), variable fonts, colored emojis—item 3.1;
- Unicode bidirectional text algorithm (UAX #9) and mirrored layout—remain in "Postponed", but text shaping interfaces are designed to add them without changing the public API;
- **when:** cluster model and multi-page atlas—before 1.0; the rest—3.1 and on request.

### R.4 Code generated by language models

**Currently:** human review, unit tests, frame snapshots. **Risk:** shaders and GPU buffer work written by the model may look correct and pass tests but read beyond buffer boundaries, race on data between CPU and GPU, or leak. **What we do:** quality loop P.16—sanitizers, Valgrind, GPU debug layers, RenderDoc and PIX, shader rules, and manual verification tasks; code rules for models (`gpu_rules`) are updated with each found error. **When:** builds with sanitizers and manual tasks—since 0.1.0; everything in CI—since 0.2.0.

**Verified for 1.0-rc.** Windows and Linux sanitizer runs, Valgrind, strict D3D11/D3D12 and Vulkan checks, shader validation and a RenderDoc frame inspection passed. [T-299 results](../tests/manual/tasks/2026-12-08.md#t-299).

### R.5 Embedded browser on Linux

**Currently:** `<WebView>` works only on Windows (WebView2); on Linux it displays its fallback children. **Risk:** programs that need web content on Linux receive a hole in the interface. **Options:**
1. **WebKitGTK via `dlopen`** (as already done with Vulkan): no dependency at build time, available in repositories of Astra, Alt, and RED OS, separate web process. Complexity—embedding a GTK window in an X11 engine window and synchronizing event loops.
2. **Embedded Chromium (CEF):** consistent behavior everywhere, but +100–200 MB to the package and its own security update.
3. **Leave WebView only for Windows:** honestly document it, and on other OSes show fallback content.
**Recommendation:** option 3 is implemented: child content of `<WebView>` is displayed when the browser is not available, and the `$webViewAvailable` variable for markup; then—option 1 for Linux, if a program needs it. CEF—only by direct request. **When:** fallback content—0.4; WebKitGTK—stage 3 or 4.

## Stage 2. Controls for Large Programs

After this stage: accounting systems, admin panels, catalogs, forms.

### 2.1 Window Frame — went into 0.2.0

The menu bar with access letters, toolbars with the "more" menu, the status bar, the pane splitter, document tabs,
dockable panels with tearing off into a window, file dragging on Linux — in detail in the [CHANGELOG](../CHANGELOG.en.md),
the "0.2.0" section, and in the [guide](guide.en.md#window-frame-menus-toolbars-status-bar).

### 2.2 TreeView and DataGrid

- Column sorting, filter, cell editing (any control element as a cell editor), column width and order change, pinned columns and rows.
- Virtualization of rows **and** columns, rows of different heights (done in 2.2.1).
- Models already exist (`ListModel`, `TreeModel`, `TreeList`, `SortFilterProxy`, `SelectionModel`) — this item adds their views.
- Accessibility: UI Automation Grid, Table, Tree, ExpandCollapse, Selection patterns.

Steps (split on 2026-11-16; every step brings tests, snapshots, XSD, UIA, the C interface and RU/EN documentation in the same change):

| Step | What |
|---|---|
| **2.2.1** ✓ | Done 2026-11-16: a virtual list with rows of different heights — a record size index (a Fenwick tree: measured ones exactly, unmeasured ones by the average) instead of the average size, a scroll anchor (the visible rows do not jump when an estimate is replaced by a measurement), going to a record by the index |
| **2.2.2** ✓ | Done 2026-11-17: `<DataGrid>` — columns `<GridColumn field title width>` (px, `auto`, `fr`, `minmax`, `minWidth`/`maxWidth`; the table layout computes the widths, `auto` does not narrow while scrolling), a header row, cells — a field with an ellipsis or `<CellTemplate>`, virtual rows (2.2.1), row selection and the current cell (the arrows, Home/End, the `Current` state), sorting by a header click through a proxy with a direction arrow |
| **2.2.3** ✓ | Done 2026-11-18: column width by the mouse (a header edge, a double click — by the content) and Shift+←/→, the order by dragging a header and Ctrl+←/→, the `columnLayout` layout is kept in the settings by itself, horizontal scrolling, frozen columns `frozenColumns`, pinned rows `pinnedTop`/`pinnedBottom` (own models above and below the scroll), column virtualization |
| **2.2.4** ✓ | Done 2026-11-18 ([guide](guide.en.md#cell-editing)): cell editing — F2, Enter, double click, typing; the editor — `<EditTemplate>` or by the column type (`text`, `number`, `date`, `boolean`) with a check and the `<Invalid>` state; Enter, Esc, Tab; an undo step per edit, the record is tracked through sorting and model edits. The edit events for a check by code and the C interface — in 2.2.6 |
| **2.2.5** ✓ | Done 2026-11-19 ([guide](guide.en.md#treeview-and-the-tree-table)): `<TreeView>` over `TreeList` — an expander button shifted per level, a label by a field or `<ItemTemplate>`, expanding by a click, a double click and the arrows, lazy branches; a tree column `tree="true"` in `DataGrid` (TreeGrid); the `filterRow` filter row — a substring and number comparisons on top of the proxy or tree filter |
| **2.2.6** ✓ | Done 2026-11-20 ([guide](guide.en.md#accessibility)): UI Automation — DataGrid (Grid, Table, Selection), the rows and cells (SelectionItem, GridItem, TableItem, the "row N of M" place), Tree and TreeItem (the level, ExpandCollapse, a leaf); the screen reader focus is the current row or cell; the `cellEdit` event — checking and replacing an edit value by the program code, the C interface and the Python, C#, Java wrappers; the `samples/grid.xml` sample |

### 2.3 Input Fields and Forms

- [x] `NumberBox` with text entry and step buttons.
- [x] ComboBox with editing and autocomplete, search field, password, input mask, DatePicker and calendar, TimePicker, ColorPicker, RangeSlider, tag field.
- [x] **Forms in the spirit of XForms:** a form specifies the XML document schema and each field specifies the path to its value in the document. The XSD supplies field types and constraints (length, pattern, range, enumeration); `required`, `readonly`, `relevant` are binding expressions. Validation messages from the message catalog appear next to the field.

See the [working example](../samples/forms.xml) and the [Windows screen reader check](../tests/manual/tasks/2026-12-01-forms-narrator.md).

### 2.4 Feedback

- Implemented `InfoBar` and `GroupBox`. Use `labeledBy` to name a group from its heading.
- Implemented indeterminate `ProgressBar`, `BusyIndicator`, and animated `Switch` knob travel.
- Transient notifications are available through `showToast` and the `gran:showToast` action. [Sample](../samples/feedback.xml).
- `Expander` toggles a section through its header button and supports UI Automation ExpandCollapse.
- The `Wizard` dialog supports step navigation, finish and cancel.
- An XML library provides breadcrumbs with actionable ancestors and a text label for the current page. [Navigation sample](../samples/breadcrumbs.xml).
- Popup and Dialog layers paint in opening order. UI Automation hit testing follows the same stack.
- UI Automation supports ExpandCollapse on ComboBox, Selection on Tabs and two-axis Scroll on Scroll. A selected tab remains accessible in the overflow menu.

### 2.5 Editable Text

- **Formatted Text Editor:** `Span` sections, lists, tables, images, undo, input and output of Markdown and HTML.
  `RichTextEditor` supports editing and selecting text, Ctrl+B and Ctrl+I, undo and redo. `richTextHtml` and `richTextMarkdown` export the current formatting. Markdown uses embedded HTML for colors and complex style combinations. [Example](../samples/rich_editor.xml).
  HTML import creates editable paragraphs, nested lists, tables and image nodes without an external parser. Clicking a remote image invokes the action supplied by the application.
  Markdown import supports emphasis, code, lists, tables, images and embedded HTML. Open a Markdown or HTML file in `gran_gallery`, edit it and save in either format. [Markdown sample](../samples/rich_editor.md).
- Drag to select several `Text` paragraphs within one scroll area or layer. Ctrl+C and the context menu copy them in document order.
- **Code Editor:** piece table, rendering only visible lines, line numbers, syntax highlighting by program tokens, search and replace, block folding.
  Implemented the piece table, on-demand soft wrapping and logical line numbers (T-284–T-287).
  Application-provided tokens support version-checked syntax highlighting (T-288).
  Find and replace are available through the search bar and application commands (T-289).
  Nested folding supports automatic bracket and indentation ranges and application-supplied ranges (T-290).
- IME with a candidate window at the caret (Chinese, Japanese, Korean input).
  Win32 IMM and X11 XIM now receive the caret position. Automated tests cover caret layout, and WSLg exercised the fallback input style. Visual verification with an active CJK input method is open in T-297.

### 2.6 Charts for Dashboards

- Line, bar, pie, area charts; real-time updates; axes, legend, tooltips.
- Scales and indicators for industrial interfaces (HMI).

Section 2.6 is implemented. Model-backed charts support categorical and numeric X and grouped or stacked bars. Industrial controls include linear and radial gauges and a status indicator. [Chart review T-291](../tests/manual/tasks/2026-12-03.md#t-291), [HMI review T-292](../tests/manual/tasks/2026-12-03.md#t-292).

## C. User-Customizable Interface

See the [guide](guide.en.md#user-customization) for the implementation of C.1–C.7 and the editor example. [T-253](../tests/manual/tasks/2026-11-27-customization.md) covers the live window, screen reader, and profiles across upgrades.

Moved from "Future Ideas" into the plan on 2026-11-16. It shipped alongside DataGrid in 0.3.0, and verification of C.1–C.7 finished for 0.4.0.
This is the showcase of the engine: every user of a program changes the interface to suit themselves — the placement,
the functions and the styles — without touching XML and without breaking the program. Qt, WPF and Electron have nothing
like it out of the box; for Gran UI it continues the fact that the interface is data checked by a schema.

How the user sees it: a button or a key combination turns the edit mode on; right in the window they drag panels,
buttons and tabs, hide what they do not need, add from the palette what the program can do, build compound buttons
("save + format + send" in one click and one undo step), assign their own shortcuts, change colors, fonts, sizes and
density — for the whole program or for one panel; keep several profiles ("work", "presentation", "large for eyesight")
and pass a profile to a colleague as one file.

Principles:

- **The developer sets the limits instead of writing customization code.** What can be moved and hidden, what is in
  the palette and which style tokens are open and within which bounds is declared in the markup; the engine does the rest.
- **The schema protects the user from themselves.** The user's edits pass the same XSD 1.1 as the developer's markup,
  including the `xs:assert` design rules (text contrast, the smallest touch size, labels for the screen reader): an edit
  breaking a rule is shown with the reason and not applied.
- **A program update does not wipe the customization.** What is stored is not a copy of the interface but an overlay patch
  on top of the base markup by stable `id`s; a new version of the program adds its parts, the user's overlay stays;
  a vanished `id` is skipped with a warning in the log.
- **Data only, no code.** An overlay and a profile hold the layout, parameters, token values and references to registered
  commands and templates. Someone else's profile executes nothing.
- **It cannot be broken.** "Reset" — entirely and for one area; a safe start without the overlay (a key at startup and
  a command line option); layout edits are undone by the same undo stack as the rest of the program.

Ready building blocks: the live DOM with schema checking and rollback (1.4), commands and shortcuts (1.2), undo with
macro steps (1.3), components as templates (1.6), settings in XML with an own schema (1.8), node dragging and drop
zones (1.1), dockable panels with moving and floating (2.1).

| Step | What |
|---|---|
| **C.1** | Limits from the developer: the `customizable` attribute (move, hide, restyle) inherited down the tree, `<Palette>` — commands and component templates with parameters, `<Token name type min max>` — open style tokens bounded by XSD facets; the schema, `gran_lint` checks of the limits |
| **C.2** | The overlay: the `gran-overlay.xsd` format (move, hide, insert from the palette, set an attribute or a token — by `id`), applying to the live DOM at load and on the fly, schema checking with rollback, skipping unknown `id`s with a warning, storage in the OS settings folder, reset entirely and per area, safe start |
| **C.3** | The edit mode: a layer over the window — frames, handles, insertion zones, snapping and minimum sizes; dragging panels, buttons, tabs, hiding; undo and redo of layout edits; editing from the keyboard and in UI Automation (the mode is available to the screen reader) |
| **C.4** | The palette and compound commands: adding commands and templates from the palette, a compound button — a list of commands with one undo step, ordered execution of nested commands and cycle validation (no scripts). A run allows up to 1024 actions, including nested and repeated occurrences. The initial sequence is checked before its first action, and new branches are checked against the remaining budget before entry. A failed group redo rolls back the completed steps. A paste that leaves the document unchanged still allows the subsequent save. Custom shortcuts with conflict checking |
| **C.5** | User styles: an editor of the open tokens (color, font, size, density, radii) for the whole program or an area; the `xs:assert` rules check the edits, minimum hit target size is checked after transforms, including state transforms, and maintained during animations; a violation is shown with the reason; live preview |
| **C.6** | Profiles: several overlay sets, switching on the fly, export and import as a file with schema checking on import |
| **C.7** | The C interface and wrappers (turning the edit mode on, profiles, reset, layout change events), the RU/EN guide, an example — an editor with the edit mode, manual check tasks (live window, screen reader, a program update over an overlay) |

Risks to think about in advance: the support load (so reset and safe start are in C.2, not at the end), the number of
"markup × overlay" combinations in tests (an overlay is data, so it is checked by the schema and by snapshots over a corpus
of overlays), the stability of `id`s as the program evolves (a `gran_lint` warning about a removed or renamed `id` that
overlays might use).

## Stage 3. Appearance, Printing, Networking

After this stage: programs that can be confidently handed over to government and large organizations.

- **3.1 Fonts:** OpenType CFF (`.otf`), variable fonts, WOFF and WOFF2; colored emojis (COLR/CPAL, CBDT);
  system font selection based on Unicode ranges; Latin and Cyrillic ligatures (basic GSUB). Complex
  writing systems are postponed.
- **3.2 Vector Graphics:** paths, strokes, fills, clipping by path (`<Path>`, API `onPaint`); SVG in full —
  strokes, transform, clip, mask, use/defs, text — including embedded fragments in the markup.
- **3.3 Printing and PDF:** own PDF writer (vector, font subsets), printing through OS, preview.
  Business applications constantly print documents.
- **3.4 Node Effects:** shadow and blur for any node, masks, blending modes; GIF, WebP, BMP, ICO images;
  EXIF orientation for JPEG.
- **3.5 Translations:** XLIFF 2.0 catalogs, `text="@msg:id"`, language switching on the fly, plural forms for Russian
  and English, number and date formats.
- **3.6 Networking:** HTTP/1.1 and WebSocket; Windows — WinHTTP (TLS from the operating system); Linux — system OpenSSL
  via `dlopen` (as already done with Vulkan), the same way — GOST-TLS through cryptoproviders; without TLS — own
  client for localhost.
- **3.7 Integration with OS:** system theme (light/dark, accent color, high contrast, text scaling),
  notification area icon and system notifications, single instance of the program with argument passing,
  file associations, multiple monitors.

## Stage 4. Russian OS

After this stage: delivery of programs to the government sector.

- **4.1 .deb packages (Astra) and .rpm packages (RED OS, Alt):** building in the oldest target environment (Docker
  stands are already used for checks).
- **4.2 Astra Linux SE:** signing executable files `bsign` for a closed software environment, operation under mandatory
  integrity control and mandatory access control, checks on a stand with enabled modes.
- **4.3 Software rendering without a GPU** for virtual machines, VDI, terminal servers, and Elbrus without
  drivers; find out if lavapipe is available out of the box in Astra, Alt, and RED OS — currently the CPU path goes only through it and WARP.
- **4.4 Other architectures:** ARM64 (Baikal) and e2k (Elbrus, LCC compiler); live X11 window check on the Fly desktop (Astra) —
  file dialogs, own frame, clipboard.

## Stage 5. Interface in Games

A separate direction on the same core.

- **5.1 Rendering in the game frame:** command list and render target of the program (D3D11, D3D12, Vulkan), without its own window
  and swap chain; input and time come from the game; game textures can be displayed in the interface.
- **5.2 Partial rendering and layer cache:** frame is built only on changes; CPU frame budget less than 1 ms; measurements.
- **5.3 Gamepad and spatial navigation** (arrows between elements), animations from code, spring animations.
- **5.4 Plugins for Unity** (C# over C-interface) **and Unreal** (C++), example game.

## Cross-cutting Tasks

They run in parallel with the stages, not at the end.

- **C.1 Live interface inspector — complete.** Node tree, computed styles, layout frames, reasons for re-rendering,
  frame time, XPath queries to the live tree, attribute editing on the fly.
  The Computed styles tab shows the selected element's resolved size, layout, opacity and text properties.
  In edit mode, the Layout tab shows the position and size of the selected element's outer frame and content area
  in logical pixels at the time the inspector opens.
  The Redraw tab shows which parts of the selected node's last explicit update were requested: style, layout,
  paint, or a combination. The recorded value persists across frames.
  The same tab shows the last successful frame duration for the selected element's window in milliseconds.
  Timing starts before frame preparation and ends when rendering returns, including waits inside the backend.
  On the XPath tab, Run query takes a fresh snapshot of the same window's UI tree, including hidden, programmatically
  added and engine-generated elements. The inspector dialog is excluded. Tags use the element type, with optional
  `@id` and nonempty `@text` plus local `@visible`, `@enabled` and `@checked` flags (`true` or `false`).
  Password field text is omitted. Try `count(//TabHeader)` or `//Button[@enabled='true']/@id`. Node sets display
  their full match count and the first 100 results in document order.
  The Attributes tab reads, sets and removes attributes on the selected element in the live window document.
  Read loads the named attribute. The status distinguishes an absent attribute from an empty string.
  Validation errors preserve the previous value. Edits are in memory until reload.
  Select a row on the Tree tab to expand that branch and inspect the selected element across the property tabs.
  The tree includes hidden, programmatic and generated nodes of the current window. Anonymous nodes have a serial
  number. Refresh tree rereads the window hierarchy. Attribute editing follows the selected element's permissions.
  The GPU tab samples memory in bytes when the inspector opens. Refresh counters takes another sample.
  Window texture bytes include the glyph atlas; buffer bytes are tracked separately. Local memory budget and usage
  cover the driver's accounting scope. Unsupported counters are marked unavailable.
- **C.2 Interface tests for application developers — complete.** Node search via XPath, event delivery, condition waiting,
  frame snapshots with tolerance.
  Use `AppDriver::findAllByXPath(index, expression)` to select elements in one window.
  `requireOneByXPath` requires a single match and reports the query and match count on a cardinality error.
  Pass the result to `click` or `hover`. Repeat the query after rebuilding the tree.
  Use `press` and `type` for keyboard input, or `driver.window(index).pushEvent(event)` to queue an individual window event.
  `driver.waitUntil([&] { return saved; }, std::chrono::seconds(2), "document saved")`
  checks the condition on the UI thread and processes events and timers between checks.
  On timeout the exception reports the duration and description. A zero timeout checks the condition once.
  The predicate runs synchronously, like event handlers, and should return promptly.
  `driver.compareFrame(index, reference, tolerance)` compares the window's last rendered frame to an
  in-memory `image::Image`. Call `settle()` or `waitUntil` first to process pending changes.
  Check `sameSize`, then `differentPixels`: a pixel counts once if any RGBA8 channel differs by more than the
  tolerance (0–255). `maxDelta` reports the largest difference even within tolerance.
  An unavailable snapshot raises `GranException`. After a surface resize or device recovery,
  the snapshot becomes available with the first successfully rendered frame.
- **C.3 `gran_lint` and `gran_compile` — complete.** XSD markup validation includes key/keyref and `xs:assert`
  for explicit touch target dimensions. The loader also checks computed contrast, target size constraints
  and accessible names. Precompiling markup speeds up window loading.
  `gran_lint window.xml` checks declared `requireAccessibleName`, `minTextContrast` and `minTargetSize`
  rules, including inherited constraints. A violation exits with code 1 and reports the input file and reason.
  A computed contrast failure includes the measured and required ratios.
  `gran_compile window.xml window.granc` validates and precompiles a window. The engine opens the trusted
  `.granc` file through `loadFile` or `openWindow` and resolves external dependencies relative to it.
- **C.4 Fuzzing and sanitizers** — see P.7.
  In `gran_tests --parsers`, a series of valid windows is loaded as both XML and `.granc`.
  The tests compare DOM equality, UI trees, text and source positions. Replay the series with a decimal
  `GRAN_TEST_SEED` between 0 and 4294967295.
- **C.5 Comparative measurements** with Qt Widgets, Qt Quick, Electron, and WPF on the same programs: memory, start,
  frame, size — see also P.11.
  The first Windows x64 series was completed on 2026-12-19 for the 960×620 form in all five frameworks. [Method](../benchmarks/compact-form/README.en.md) and [five rounds plus warm-up](../benchmarks/compact-form/windows-x64-2026-12-19.jsonl).
- **C.6 Release:** version number in exe resources, icon, and manifest, checks on NVIDIA and Intel — see P.5 and P.12.
  (Semantic versions, `gran_export.h` and CHANGELOG — done in 0.1.0.)

## Follow-ups to Completed Work

Small loose ends of finished parts. They are picked up along with stage items that touch the same area.

**Commands and Keys.** System (outside the program) hotkeys; the `+`, `-`, `/` keys in shortcuts;
commands with a checked state; `enabled="{…}"` on `<Command>`.

**Undo and Redo.** Macro steps (`beginMacro`/`endMacro`) — a single undo step for a group of actions; undo in UI Automation;
window title API (unsaved document asterisk).

**Live Document.** Editing attributes of `<Window>` and `<Resources>` (styles, theme) through a live DOM without a full
reload; insertion and reordering of elements through the DOM; when a child is inserted, match nodes by `id`
instead of rebuilding the whole parent.

**Binding Expressions.** Expressions in `Style` and states; new `<Variable>` on partial reload; searching
for a record copy without linear traversal (currently O(n) per binding); node properties (`$id.property`) in view filters.

<a id="component-expansion"></a>

**Components.** Parameters in `style` and enumerations; components declared directly in the window; `xpointer`
and `xi:include` inside libraries.
Document the nesting limit in the guide. The loader allows 64 active component expansions and rejects the next one even in an acyclic chain. Supporting deeper chains would require preserving stack safety. [T-90 review](../tests/manual/tasks/2026-11-22-early-code-review.md#t-90).

**Models.** UI Automation for lists with selection; lazy trees from files (currently the entire tree is read).

**Windows and Program.** Own XSD for program settings values; `<WebView>` with content from `res:/`;
stack overflow interception in task pool threads (Linux); centering windows considering multiple monitors in X11.

<a id="chat-markdown"></a>

**Text.** Lines of different heights within a single block (section with a larger font); parsing Markdown only the changed
tail during streaming output.

**Lists and Layout.** Virtualization of `Grid`; traversing children of a very long non-virtualized stack without O(n) per pass.

**Window Frame.** Scrolling the tab strip by arrows (now the overflow is a menu); the dock edge length from the keyboard
at the edge handle; keeping torn-off panels between runs; access letters on buttons and field labels (now — menus only);
UI Automation events about expanding and collapsing menus; panels of one dock edge side by side (now — as tabs only).

**Popup Layers.** Submenu close delay when moving the mouse
diagonally; ComboBox width by the longest item; ComboBox label when editing the list model.

**Widgets and Animations.** `animationPlayState` and pause; restarting animation from code; mixing
transformations of different forms through matrices (currently — jump); animations in `gran_snapshot` at a specified time.

**Accessibility.** ScrollPattern on Scroll, TextPattern (caret and selection for screen readers), LiveRegion
(announcements about text changes not in focus, for example, status), value change events on nodes not in focus,
LabeledBy as a UIA property.

**Images.** Fast inverse DCT for JPEG; interlaced PNG (Adam7).

**Development.** Reloading individual assets (images, fonts) without reloading the markup; applying
OS window parameters on reload.

**Linux.** Large clipboard transfers (INCR); browser for `<WebView>`.

**Release and CI** (found during the 0.2.0 release). The Linux archives' `BUILD_INFO.txt` has no commit and Beresta
version (git in the container does not read the work tree). Gitverse CI repeats the GitHub Linux matrix and exhausts the
cloud runner limit within a day of pushes — run it on `release/*` and manually. `actions/upload-artifact` and
`download-artifact@v5` run on the deprecated Node.js 20 — update when versions on Node.js 24 come out. The macOS jobs wait
for an arm64 runner when GitHub is short of them — make `macos.yml` lighter. Into the release run — building a foreign
program against the archives (MSVC `/MD`, GCC 13 with `gcc10`), into `test-render` — a snapshot from a folder with "日本"
in the path. MSVC C4244 warnings from `vector<uint8_t>.assign(n, 0)` in `image/`, `text/`, `vector/`.

## Postponed

We'll return when real demand arises:

- right-to-left text and complex scripts (Arabic, Hebrew, Indic);
- macOS (detailed plan — in [ideas](#macos)), Android, iOS, WebAssembly;
- 3D, video, Lottie, MathML; constraint solver, subgrid;
- AT-SPI and own Wayland (on Russian OSes, the main server is X11);
- server interface; LSP server for markup; SCXML state machines;
- Rust, Go, PHP, TypeScript wrappers;
- touch input, pen, and gestures; program auto-updates; spell checking and hyphenation by dictionaries.

## Future Ideas

Ideas discussed but not yet part of the plan. Their content may change significantly.

### User-Customizable Interface

Moved into the plan on 2026-11-16 and shipped in 0.3.0. See section [C](#c-user-customizable-interface).

### macOS

The steps done without a Mac (M1–M6) are in the ["First Priority"](#first-priority-macos-without-an-own-mac) section; here is the full plan.

- **Graphics** — own Metal backend (`src/rhi/metal/`), not MoltenVK: Metal is available on all supported Macs,
  no third-party library is needed. Shaders — the same HLSL: dxc → SPIR-V → MSL through SPIRV-Cross during build.
- **Platform** — Objective-C++ only in `src/platform/cocoa/*.mm`; public headers remain pure C++.
- **Steps:** core and tests without a window (CI on macOS) → Metal off-screen and snapshots against reference with tolerance → Cocoa window with CAMetalLayer and Retina → input (trackpad, IME, Cmd instead of Ctrl) → system fonts → file dialogs,
  own frame, program menu → accessibility NSAccessibility → universal binary, `.app`, signing and notarization.
- **Verification without own Mac:** macOS runners in CI for building, tests, and snapshots; renting Mac at control
  points for live testing of trackpad, IME, VoiceOver, and font appearance.

### Converting Markup to HTML

Deferred on 2026-12-03.

Separate utility `tools/convert` (not in the core): Gran UI XML → HTML + CSS — Stack and Grid to flex and grid, styles —
to CSS classes, states — to `:hover`/`:focus`. Needed for preview in the browser and web versions of programs and removes
the concern of "binding" to the engine.
