#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/application.hpp"
#include "gran/ui/node_state.hpp"

namespace
{
    // Создать параметры приложения без нативного окна.
    // Create application options without a native window.
    gran::AppOptions headlessOptions()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        return options;
    }

    // Ввод заменяет выделенное значение через обычный маршрут событий.
    // Typing replaces the selected value through the normal event route.
    void replaceText(gran::AppDriver& driver, const std::string& text)
    {
        driver.press(gran::platform::Key::A, gran::platform::MODIFIER_CONTROL);
        driver.type(text);
    }

    // Проверить видимую подпись и значение поля.
    // Check the visible label and the field value.
    void checkComboBoxTextAndValue(const gran::ui::Node& combo,
        const std::string& expectedText, const std::string& expectedValue)
    {
        TEST_ASSERT(combo.content.text == expectedText);
        TEST_ASSERT(combo.content.option == expectedValue);
    }

    // Автодополнение выбирает пункт для префикса и сохраняет свободный текст.
    // Autocomplete selects an option for a prefix and preserves free text.
    void testEditableComboBox()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="300" height="200"><Resources>
            <Variable name="choice" type="string" value="apple"/></Resources>
            <ComboBox id="box" width="180" editable="true" value="{$choice}" onChange="changed">
            <MenuItem text="Apple" value="apple"/><MenuItem text="Banana" value="banana"/>
            </ComboBox></Window>)");
        int changes = 0;
        app.onAction("changed", [&changes](gran::ui::Node&) { ++changes; });
        gran::AppDriver driver(app);
        driver.start();
        auto& box = *app.find("box");

        checkComboBoxTextAndValue(box, "Apple", "apple");
        driver.click(box);
        replaceText(driver, "Ba");
        checkComboBoxTextAndValue(box, "Banana", "banana");
        TEST_ASSERT(box.content.anchor == 2 && box.content.caret == 6);
        TEST_ASSERT(app.variable("choice") == "banana");
        replaceText(driver, "Quartz");
        checkComboBoxTextAndValue(box, "Quartz", "Quartz");
        TEST_ASSERT(app.variable("choice") == "Quartz");
        driver.press(gran::platform::Key::LEFT);
        const auto saved = gran::ui::captureState(box, &box);
        const auto history = box.content.history;
        const auto caret = box.content.caret;
        TEST_ASSERT(history && caret < box.content.text.size());
        app.selectOption(box, "Banana");
        TEST_ASSERT(gran::ui::restoreState(box, saved, false) == &box);
        checkComboBoxTextAndValue(box, "Quartz", "Quartz");
        TEST_ASSERT(box.content.history == history && box.content.caret == caret && box.content.anchor == caret);
        const int beforeExternal = changes;
        TEST_ASSERT(beforeExternal > 0);
        app.setVariable("choice", "free");
        app.refreshBindings();
        driver.settle();
        checkComboBoxTextAndValue(box, "free", "free");
        TEST_ASSERT(changes == beforeExternal);
        app.remove(*gran::ui::comboList(box));
        replaceText(driver, "No list");
        checkComboBoxTextAndValue(box, "No list", "No list");
    }

    void testCompletionRedo()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window><ComboBox id="box" editable="true">
            <MenuItem text="Apple" value="apple"/><MenuItem text="Banana" value="banana"/>
            </ComboBox></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        auto& box = *app.find("box");
        app.focus(&box);
        replaceText(driver, "B");
        TEST_ASSERT(box.content.text == "Banana" && box.content.anchor == 1 && box.content.caret == 6);
        driver.press(gran::platform::Key::Z, gran::platform::MODIFIER_CONTROL);
        TEST_ASSERT(box.content.text.empty());
        driver.press(gran::platform::Key::Z, gran::platform::MODIFIER_CONTROL | gran::platform::MODIFIER_SHIFT);
        TEST_ASSERT(box.content.text == "Banana" && box.content.anchor == 1 && box.content.caret == 6);
    }

    // Обычный список сохраняет выбор при попытке ввода текста.
    // The standard list preserves its choice when text is typed.
    void testReadonlyComboBox()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="300" height="200">
            <ComboBox id="box" width="180" value="apple">
            <MenuItem text="Apple" value="apple"/><MenuItem text="Banana" value="banana"/>
            </ComboBox></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        auto& box = *app.find("box");
        driver.press(gran::platform::Key::TAB);
        checkComboBoxTextAndValue(box, "Apple", "apple");
        replaceText(driver, "Quartz");
        checkComboBoxTextAndValue(box, "Apple", "apple");
        app.selectOption(box, "missing");
        checkComboBoxTextAndValue(box, "", "");
    }

    void testComboStateKeepsCurrentLabelAndPickerType()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window><Stack id="root">
            <ComboBox id="box" editable="true" value="a"><MenuItem text="Apple" value="a"/></ComboBox>
            <ColorPicker id="picker" value="#008000"/>
            </Stack></Window>)");
        const auto saved = gran::ui::captureState(*app.find("root"), nullptr);
        app.loadString(R"(<Window><Stack id="root">
            <ComboBox id="box" editable="true"><MenuItem text="Apfel" value="a"/></ComboBox>
            <DatePicker id="picker" value="2028-02-29"/>
            </Stack></Window>)");

        gran::ui::restoreState(*app.find("root"), saved, false);
        checkComboBoxTextAndValue(*app.find("box"), "Apfel", "a");
        checkComboBoxTextAndValue(*app.find("picker"), "2028-02-29", "2028-02-29");
    }
}

namespace suites
{
    void registerComboBoxTests(test::TestRunner& runner)
    {
        runner.add("editable combo box: completion, free text and binding", testEditableComboBox);
        runner.add("editable combo box: redo restores completed suffix selection", testCompletionRedo);
        runner.add("readonly combo box: typing preserves selection", testReadonlyComboBox);
        runner.add("combo state: new labels and picker type remain current", testComboStateKeepsCurrentLabelAndPickerType);
    }
}
