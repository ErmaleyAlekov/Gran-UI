import unittest
import sys
import os
import gc
import weakref
import ctypes as C
from pathlib import Path

# Add repo bindings/python to sys.path
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "bindings" / "python"))

from granui import Application, SIZE_MAX

class TestApplication(unittest.TestCase):
    def setUp(self):
        backend = 1 if os.name == "nt" else 3
        self.app = Application(backend=backend, warp=True, exit_after=2.0)
        self.app.load_string('<Window title="BindingsPython" width="320" height="200"><Stack id="root"><Button id="go" text="Go" onClick="business"/><Text id="text">Привет 🌲</Text></Stack></Window>')

    def tearDown(self):
        self.app.close()

    def test_context_manager(self):
        with Application() as app:
            self.assertIsNotNone(app._app)
        self.assertFalse(app._app)

    def test_layout_callback_can_unsubscribe_itself(self):
        self.app.load_string('<Window><Stack customizable="hide"><Box id="item"/></Stack></Window>')
        seen = []

        def unsubscribe():
            seen.append("layout")
            self.app.on_layout_changed(None)

        self.app.on_layout_changed(unsubscribe)
        self.app.import_profile("hidden", '<Overlay version="1"><Hide id="item"/></Overlay>')
        self.app.import_profile("normal", '<Overlay version="1"/>')
        self.assertEqual(seen, ["layout"])

    def test_utf8_non_bmp_text(self):
        self.app.load_string('<Window title="BindingsPython" width="320" height="200"><Stack id="root"><Button id="go" text="Go" onClick="business"/><Text id="text">Привет 🌲</Text></Stack></Window>')
        text = self.app.read("text", "text")
        self.assertEqual(text, "Привет 🌲")

    def test_model_operations(self):
        self.app.model_insert("test_model", {"field1": "value1"})
        count = self.app.model_count("test_model")
        self.assertEqual(count, 1)
        self.assertEqual(self.app.model_read("test_model", 0, "field1"), "value1")
        self.app.model_set("test_model", 0, {"field1": "value2"})
        self.assertEqual(self.app.model_read("test_model", 0, "field1"), "value2")
        self.app.model_remove("test_model", 0)
        count = self.app.model_count("test_model")
        self.assertEqual(count, 0)
        self.app.model_clear("test_model")
        count = self.app.model_count("test_model")
        self.assertEqual(count, 0)

    def test_models(self):
        # Дерево, плоское представление, прокси с сортировкой, выделение / A tree, a flat view, a sorted proxy, a selection
        top = self.app.tree_insert("org", 0, {"name": "Б"})
        self.app.tree_insert("org", top, {"name": "Б1"})
        self.app.tree_insert("org", 0, {"name": "А"})
        self.assertEqual(len(self.app.tree_children("org")), 2)
        self.app.create_tree_list("orgRows", "org", sort="name", expanded=1)
        self.assertEqual(self.app.model_count("orgRows"), 3)
        self.assertEqual(self.app.model_read("orgRows", 0, "name"), "А")
        self.assertEqual(self.app.tree_row("orgRows", 2)["depth"], 1)
        for value in ("2", "10", "1"):
            self.app.model_insert("nums", {"n": value})
        self.app.create_proxy("sorted", "nums", sort="n:number desc")
        self.assertEqual(self.app.model_read("sorted", 0, "n"), "10")
        self.assertEqual(self.app.source_index("sorted", 0), 1)
        self.app.create_selection("pick", "sorted")
        seen = []
        self.app.on_selection_changed("pick", seen.append)
        self.app.selection_change("pick", "range", 0, 1)
        self.assertEqual(self.app.selection("pick"), (None, [0, 1]))
        self.assertEqual(seen, ["pick"])

    def test_events_listen_dispatch(self):
        # Своё событие: всплытие от go к root, слушатель кода и обработчик разметки on="ping:named"
        # A custom event: bubbling from go to root, a code listener and the on="ping:named" markup handler
        self.app.command("appendMarkup", "root", '<Stack id="box" on="ping:named"><Button id="inner" text="I"/></Stack>')
        seen = []
        def listener(event):
            seen.append((event.type, event.target, event.current, event.phase, event.detail))
            event.prevent_default()
        def named(event):
            seen.append(("named", event.current))
        number = self.app.listen("root", "ping", listener)
        self.app.on_event("named", named)
        self.assertFalse(self.app.dispatch("inner", "ping", "data"))
        self.assertEqual(seen, [("named", "box"), ("ping", "inner", "root", 3, "data")])
        self.app.unlisten("root", number)
        self.assertTrue(self.app.dispatch("inner", "ping"))

    def test_unlisten_releases_listener(self):
        errors = []

        def listener(event):
            pass

        def on_release(reference):
            try:
                self.app.read("text", "text")
            except RuntimeError as error:
                errors.append(str(error))

        number = self.app.listen("root", "ping", listener)
        weak_listener = weakref.ref(listener, on_release)
        del listener
        gc.collect()
        self.assertIsNotNone(weak_listener())

        self.app.unlisten("root", number)
        gc.collect()
        self.assertIsNone(weak_listener())
        self.assertEqual(len(errors), 1)
        self.assertTrue(errors[0])
        self.assertEqual(self.app.read("text", "text"), "Привет 🌲")

    def test_unlisten_preserves_active_delivery(self):
        seen = []

        def first(event):
            seen.append("first")
            if len(seen) == 1:
                self.app.unlisten("root", second)

        self.app.listen("root", "ping", first)
        second = self.app.listen("root", "ping", lambda event: seen.append("second"))
        self.assertTrue(self.app.dispatch("root", "ping"))
        self.assertEqual(seen, ["first", "second"])
        self.assertTrue(self.app.dispatch("root", "ping"))
        self.assertEqual(seen, ["first", "second", "first"])

    def _load_editable_grid(self):
        self.app.load_string('<Window title="BindingsGrid" width="320" height="200"><Resources><Data name="rows">'
                             '<Item name="Анна"/></Data><Selection name="sel" model="rows"/></Resources><Stack>'
                             '<DataGrid id="g" items="rows" selection="sel" editable="true" onCellEdit="check" height="150">'
                             '<GridColumn field="name" width="1fr"/></DataGrid></Stack></Window>')

    def test_editable_grid_model(self):
        seen = []
        self.app.on_event("check", seen.append)
        self._load_editable_grid()
        self.assertEqual(self.app.model_count("rows"), 1)
        self.assertEqual(self.app.model_read("rows", 0, "name"), "Анна")
        self.app.model_set("rows", 0, {"name": "Z"})
        self.assertEqual(self.app.model_read("rows", 0, "name"), "Z")
        self.assertEqual(seen, [])

    @unittest.skipUnless(os.name == "nt", "this case injects Win32 keyboard messages")
    def test_cell_edit_event(self):
        # Правка ячейки живыми клавишами: обработчик onCellEdit видит запись и значения и заменяет значение
        # A cell edit by live keys: the onCellEdit handler sees the record and the values and replaces the value
        seen = []
        def check(event):
            seen.append((event.cell_row, event.cell_field, event.cell_old, event.cell_value))
            event.cell_value = event.cell_value + "!"
        self.app.on_event("check", check)
        def keys():
            user32 = C.windll.user32
            user32.FindWindowW.argtypes = [C.c_wchar_p, C.c_wchar_p]
            user32.FindWindowW.restype = C.c_void_p
            user32.PostMessageW.argtypes = [C.c_void_p, C.c_uint, C.c_size_t, C.c_ssize_t]
            user32.PostMessageW.restype = C.c_bool
            hwnd = user32.FindWindowW(None, "BindingsGrid")
            self.assertTrue(hwnd)
            for key in (9, 0x28, 0x71):
                self.assertTrue(user32.PostMessageW(hwnd, 0x0100, key, 0))
            self.assertTrue(user32.PostMessageW(hwnd, 0x0102, ord("Z"), 0))
            self.assertTrue(user32.PostMessageW(hwnd, 0x0100, 13, 0))
            self.app.timer(0.3, lambda: self.app.command("close"))
        self.app.timer(0.1, keys)
        self._load_editable_grid()
        gc.collect()
        self.app.run()
        self.assertEqual(seen, [(0, "name", "Анна", "Z")])
        self.assertEqual(self.app.model_read("rows", 0, "name"), "Z!")

    def test_invalid_id_errors(self):
        with self.assertRaises(RuntimeError):
            self.app.read("invalid_id", "property")

    def test_valid_xml_kept_after_invalid_xml(self):
        self.app.load_string('<Window title="BindingsPython" width="320" height="200"><Stack id="root"><Button id="go" text="Go" onClick="business"/><Text id="text">Привет 🌲</Text></Stack></Window>')
        with self.assertRaises(RuntimeError):
            self.app.load_string('<InvalidXML>')
        text = self.app.read("text", "text")
        self.assertEqual(text, "Привет 🌲")

    def test_command_append_markup_remove(self):
        self.app.command("appendMarkup", "root", '<Button id="new_button" text="New Button"/>')
        self.assertEqual(self.app.read("new_button", "text"), "New Button")
        self.app.command("remove", "new_button")
        with self.assertRaises(RuntimeError):
            self.app.read("new_button", "text")

    def test_commands(self):
        self.app.load_string('<Window title="BindingsPython" width="320" height="200"><Resources><Command id="saveDoc" text="Save" key="Mod+S" action="business"/></Resources><Stack id="root"><Button id="save" command="saveDoc"/></Stack></Window>')
        calls = []
        self.app.on_action("business", lambda event: calls.append(event["target"]))
        self.assertEqual(self.app.read("save", "text"), "Save")
        self.app.run_command("saveDoc")
        self.assertEqual(calls, ["root"])
        self.app.set_command_enabled("saveDoc", False)
        self.assertEqual(self.app.read("save", "enabled"), "false")
        self.app.run_command("saveDoc")
        self.assertEqual(len(calls), 1)
        self.app.set_command_enabled("saveDoc", True)
        self.assertEqual(self.app.read("save", "enabled"), "true")

    def test_undo_stack(self):
        # Команды gran:undo/gran:redo следуют за стеком; шаг кладётся выполненным, release — при отбрасывании
        # The gran:undo/gran:redo commands follow the stack; a step is pushed done, release — when dropped
        self.app.load_string('<Window title="BindingsPython" width="320" height="200"><Resources><Command id="undo" key="Mod+Z" action="gran:undo"/><Command id="redo" key="Mod+Y" action="gran:redo"/></Resources><Stack id="root"><Button id="u" command="undo" text="U"/><Button id="r" command="redo" text="R"/></Stack></Window>')
        values, changes = [0], []
        self.app.on_undo_changed(lambda stack, state: changes.append((stack, state)))
        self.assertEqual(self.app.read("u", "enabled"), "false")
        values[0] = 1
        self.app.push_undo(lambda: values.__setitem__(0, 0), lambda: values.__setitem__(0, 1))
        self.assertEqual(self.app.undo_state(), (True, False, False))
        self.assertEqual(self.app.read("u", "enabled"), "true")
        self.app.run_command("undo")
        self.assertEqual(values[0], 0)
        self.assertTrue(self.app.undo_state().clean)
        self.assertEqual(self.app.read("r", "enabled"), "true")
        self.app.redo()
        self.assertEqual(values[0], 1)
        self.app.set_undo_clean()
        self.assertTrue(self.app.undo_state().clean)
        self.assertEqual(changes[-1][0], "")
        self.app.clear_undo()
        self.assertEqual(len(self.app._undo_steps), 0)
        self.app.push_undo(lambda: None, lambda: None, "doc")
        self.assertEqual(self.app.undo_state("doc").can_undo, True)
        self.assertEqual(self.app.undo_state().can_undo, False)
        self.app.set_undo_limit(1, "doc")
        self.app.on_undo_changed(None)

    def test_live_markup(self):
        # Правка атрибута идёт в живую разметку; ошибка схемы оставляет прежнее значение; сохранённый XML её содержит
        # An attribute edit goes into the live markup; a schema error keeps the former value; the saved XML holds it
        self.assertIsNone(self.app.markup_attribute("root", "padding"))
        self.app.set_markup_attribute("root", "padding", "6")
        self.assertEqual(self.app.markup_attribute("root", "padding"), "6")
        with self.assertRaises(RuntimeError):
            self.app.set_markup_attribute("root", "padding", "wide")
        self.assertEqual(self.app.markup_attribute("root", "padding"), "6")
        self.assertIn('padding="6"', self.app.save_markup())
        self.app.set_markup_attribute("root", "padding", None)
        self.assertIsNone(self.app.markup_attribute("root", "padding"))
        self.assertEqual(self.app.read("text", "text"), "Привет 🌲")

    def test_components(self):
        # Экземпляр компонента из библиотеки samples/components/widgets.xml; правка параметра перестраивает развёртку
        # A component instance from the samples/components/widgets.xml library; a parameter edit rebuilds the expansion
        root = Path(__file__).resolve().parents[2]
        library = (root / "samples" / "components" / "widgets.xml").as_posix()
        self.app.load_string('<Window xmlns:xi="http://www.w3.org/2001/XInclude" xmlns:w="urn:gran:samples:widgets">'
                             '<Resources><xi:include href="' + library + '"/></Resources>'
                             '<w:Badge id="badge" text="Новое"/></Window>')
        self.assertEqual(self.app.markup_attribute("badge", "text"), "Новое")
        self.app.set_markup_attribute("badge", "text", "Старое")
        self.assertIn('<w:Badge id="badge" text="Старое"/>', self.app.save_markup())
        self.assertIn('name="Badge"', self.app.component_schema("urn:gran:samples:widgets"))
        self.assertEqual(self.app.component_schema("urn:none"), "")

    @unittest.skipUnless(os.name == "nt", "this case injects Win32 keyboard messages")
    def test_live_test_app(self):
        happened = []
        def on_action(snapshot):
            self.assertEqual(snapshot["target"], "go")
            self.assertEqual(snapshot["text"], "Go")
            self.assertEqual(snapshot["model"], "")
            self.assertEqual(snapshot["index"], SIZE_MAX)
            happened.append(True)
            self.app.apply([("text", "text", "done")])
            self.app.command("close")

        self.app.on_action("business", on_action)
        self.app.post(lambda: self.app.model_insert("test_model", {"field1": "value1"}))
        def press_button():
            user32 = C.windll.user32
            user32.FindWindowW.argtypes = [C.c_wchar_p, C.c_wchar_p]
            user32.FindWindowW.restype = C.c_void_p
            user32.PostMessageW.argtypes = [C.c_void_p, C.c_uint, C.c_size_t, C.c_ssize_t]
            user32.PostMessageW.restype = C.c_bool
            hwnd = user32.FindWindowW(None, "BindingsPython")
            self.assertTrue(hwnd)
            self.assertEqual(self.app.model_count("test_model"), 1)
            self.assertTrue(user32.PostMessageW(hwnd, 0x0100, 9, 0))
            self.assertTrue(user32.PostMessageW(hwnd, 0x0100, 13, 0))
        self.app.timer(0.05, press_button)
        self.app.load_string('<Window title="BindingsPython" width="320" height="200"><Stack id="root"><Button id="go" text="Go" onClick="business"/><Text id="text">Привет 🌲</Text></Stack></Window>')
        gc.collect()
        self.app.run()
        self.assertEqual(happened, [True])
        self.assertEqual(self.app.read("text", "text"), "done")

    def test_timer_callback(self):
        def task():
            self.app.model_insert("test_model", {"field1": "value2"})
            count = self.app.model_count("test_model")
            self.assertEqual(count, 2)
            self.app.command("close")

        self.app.model_insert("test_model", {"field1": "value1"})
        self.app.timer(0.05, task)
        self.app.run()

    def test_owned_modal_window(self):
        # Модальное окно с владельцем: результат close_window приходит в on_closed / A modal window with an owner: the close_window result comes to on_closed
        results = []
        def closed(result):
            results.append(result)
            self.app.command("close")
        def open_dialog():
            self.app.open_window('<Window title="Dialog" width="200" height="120" kind="dialog"><Text id="dlg">?</Text></Window>',
                                 is_file=False, owner="root", modal=True, on_closed=closed)
        self.app.timer(0.05, open_dialog)
        self.app.timer(0.4, lambda: self.app.close_window("dlg", "ok"))
        self.app.run()
        self.assertEqual(results, ["ok"])

    def test_background_task(self):
        # Результат, прогресс и сбой фоновой работы приходят в поток UI / The result, the progress and the failure of a background work come to the UI thread
        outcomes, steps = [], []
        def work(task):
            for step in range(1, 11):
                task.progress(step / 10, "шаг")
            return {"answer": 42}
        def failing(task):
            raise ValueError("broken")
        def finish(status, result, error):
            outcomes.append((status, result, error))
            if len(outcomes) == 2:
                self.app.command("close")
        self.app.run_task(work, finish, lambda fraction, text: steps.append(fraction))
        self.app.run_task(failing, finish)
        self.app.run()
        self.assertIn(("done", {"answer": 42}, ""), outcomes)
        self.assertIn(("failed", None, "broken"), outcomes)
        self.assertEqual(steps[-1], 1.0)
        self.assertFalse(self.app.cancel_task(12345))

    def test_resources_blob(self):
        # Блок ресурсов (формат gran_rcc --blob): разметка грузится по пути res:/ / A resource block (the gran_rcc --blob format): markup loads by a res:/ path
        import struct
        markup = '<Window title="FromResources"><Text id="res_text">из ресурсов</Text></Window>'.encode("utf-8")
        path = b"bindings/python_window.xml"
        blob = b"GRANRES1" + struct.pack("<I", 1) + struct.pack("<I", len(path)) + path + struct.pack("<Q", len(markup)) + markup
        self.app.mount_resources(blob)
        self.app.load_file("res:/bindings/python_window.xml")
        self.assertEqual(self.app.read("res_text", "text"), "из ресурсов")
        with self.assertRaises(RuntimeError):
            self.app.mount_resources(b"broken")

    def test_settings(self):
        # Настройки: типы значений, список, сохранение и повторная загрузка / The settings: the value types, a list, saving and reloading
        import tempfile, os
        path = os.path.join(tempfile.mkdtemp(prefix="gran_settings_py_"), "settings.xml")
        self.app.load_settings(path=path)
        self.app.set_setting("theme", "тёмная")
        self.app.set_setting("zoom", 1.25)
        self.app.set_setting("sidebar", True)
        self.app.set_setting("recent", ["a.txt", "б.txt"])
        self.app.save_settings()
        self.app.remove_setting("theme")
        self.assertIsNone(self.app.setting("theme"))
        self.app.load_settings(path=path)
        self.assertEqual(self.app.setting("theme"), "тёмная")
        self.assertEqual(self.app.setting("zoom"), 1.25)
        self.assertIs(self.app.setting("sidebar"), True)
        self.assertEqual(self.app.setting("recent"), ["a.txt", "б.txt"])
        self.assertEqual(self.app.setting("missing", 7), 7)

    def test_saved_layout(self):
        # Раскладка: переменная и атрибут persist, место окна — сохраняются в конце run и возвращаются при следующем запуске
        # The layout: the persist variable and attribute, the window place — saved at the end of run and restored on the next start
        import tempfile, os
        path = os.path.join(tempfile.mkdtemp(prefix="gran_layout_py_"), "settings.xml")
        markup = ('<Window title="LayoutPython" width="420" height="260" layout="main"><Resources>'
                  '<Variable name="dark" type="boolean" value="false" persist="true"/></Resources>'
                  '<Stack id="side" width="200" persist="width"><Text id="label">x</Text></Stack></Window>')
        first = Application(backend=1 if os.name == "nt" else 3, warp=True, exit_after=3.0)
        first.load_settings(path=path)
        first.load_string(markup)
        def change():
            first.set_variable("dark", True)
            first.set_markup_attribute("side", "width", "320")
            first.command("close")
        first.timer(0.1, change)
        first.run()
        first.close()
        with open(path, encoding="utf-8") as stream:
            saved = stream.read()
        self.assertIn('<Attribute layout="main" node="side" name="width" value="320"/>', saved)
        self.assertIn('<Variable name="dark" type="boolean">true</Variable>', saved)
        self.assertIn('<Window layout="main"', saved)
        second = Application(backend=1 if os.name == "nt" else 3, warp=True, exit_after=3.0)
        second.load_settings(path=path)
        second.load_string(markup)
        seen = []
        def check():
            seen.append((second.variable("dark"), second.markup_attribute("side", "width")))
            second.command("close")
        second.timer(0.1, check)
        second.run()
        second.close()
        self.assertEqual(seen, [("true", "320")])

    def test_log_file(self):
        # Журнал процесса: запись попадает в файл / The process log: a record goes into the file
        import tempfile
        folder = tempfile.mkdtemp(prefix="gran_log_py_")
        self.app.open_log("GranPythonTest", folder, crash_reports=False)
        self.app.log("info", "test", "запись журнала")
        path = self.app.log_path()
        self.assertTrue(path.endswith("GranPythonTest.log"))
        with open(path, encoding="utf-8") as stream:
            self.assertIn("| test | запись журнала", stream.read())
        self.assertEqual(self.app.previous_crash(), "")

    def test_timer_raises_value_error(self):
        def task():
            raise ValueError('callback marker')

        self.app.timer(0.05, task)
        with self.assertRaises(ValueError) as context:
            self.app.run()
        self.assertEqual(str(context.exception), 'callback marker')

    def test_app_close_inside_timer(self):
        def task():
            with self.assertRaises(RuntimeError):
                self.app.close()
            self.assertEqual(self.app.read("text", "text"), "Привет 🌲")
            self.app.command("close")

        self.app.timer(0.05, task)
        self.app.run()

    def test_tasks_released_after_call(self):
        # Одноразовые задачи и снятый таймер не копятся до close / One-shot tasks and a cleared timer do not pile up until close
        calls = []
        for _ in range(1000):
            self.app.post(lambda: calls.append(1))
        interval = self.app.timer(0.005, lambda: calls.append(2), repeat=True)

        def finish():
            self.app.clear_timer(interval)
            self.app.command("close")

        self.app.timer(0.05, finish)
        self.assertEqual(self.app.pending_tasks(), 1002)
        self.app.run()
        self.assertEqual(calls.count(1), 1000)
        self.assertEqual(self.app.pending_tasks(), 0)

    def test_binding_expressions(self):
        self.app.load_string('<Window><Resources><Variable name="flag" type="boolean" value="true"/></Resources>'
                             '<Stack><Input id="q" value="{$query}"/><Text id="t">{$size ; kb}</Text>'
                             '<Box id="b" visible="{$flag}"/></Stack></Window>')
        self.app.set_converter("kb", lambda value: value + " КБ")
        self.app.set_variable("size", 12)
        self.app.set_variable("flag", "false")
        self.app.apply([("q", "text", "поиск")])
        self.app.refresh_bindings()
        self.assertEqual(self.app.read("t", "text"), "12 КБ")
        self.assertEqual(self.app.read("b", "visible"), "false")
        self.assertEqual(self.app.variable("flag"), "false")
        self.assertEqual(self.app.variable("query"), "поиск")
        self.assertIsNone(self.app.variable("missing"))

    def test_use_after_close(self):
        self.app.close()
        with self.assertRaises(RuntimeError):
            self.app.load_string('<Window title="BindingsPython" width="320" height="200"><Stack id="root"><Button id="go" text="Go" onClick="business"/><Text id="text">Привет 🌲</Text></Stack></Window>')

if __name__ == '__main__':
    unittest.main()
