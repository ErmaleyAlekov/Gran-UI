#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/application.hpp"
#include "gran/a11y/access_tree.hpp"
#include "gran/ui/data_grid.hpp"

namespace
{
    void testNumberBoxRejectsInvertedBounds()
    {
        gran::ui::Node node;
        node.kind = gran::ui::ElementKind::NUMBER_BOX;
        node.content.minimum = 100.0f;
        node.content.maximum = 0.0f;
        node.content.value = 50.0f;
        node.content.text = "draft";

        TEST_ASSERT(!gran::ui::setNumberBoxValue(node, 25.0f));
        TEST_ASSERT(node.content.value == 50.0f && node.content.text == "draft");
    }

    // Создать параметры приложения для безоконной проверки.
    // Create application options for a headless test.
    gran::AppOptions headlessOptions()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        return options;
    }

    // Набрать новый текст целиком, как при замене выделенного значения.
    // Type a complete replacement as if replacing a selected value.
    void replaceNumber(gran::AppDriver& driver, const std::string& text)
    {
        driver.press(gran::platform::Key::A, gran::platform::MODIFIER_CONTROL);
        driver.type(text);
    }

    void testNumberBoxBindingRefreshesClampedDraft()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window><Resources><Variable name="amount" type="number" value="10"/></Resources>
            <NumberBox id="n" min="0" max="10" value="{$amount}"/></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        auto& box = *app.find("n");
        driver.click(box);
        replaceNumber(driver, "draft");
        TEST_ASSERT(box.content.text == "draft" && box.content.value == 10.0f);
        app.setVariableNumber("amount", 11);
        driver.settle();
        TEST_ASSERT(box.content.text == "10" && box.content.value == 10.0f);
        replaceNumber(driver, "second draft");
        driver.settle();
        TEST_ASSERT(box.content.text == "second draft" && box.content.value == 10.0f);
        app.setVariableNumber("amount", 10);
        driver.settle();
        TEST_ASSERT(box.content.text == "10" && box.content.value == 10.0f);
    }

    // Нажать одну из кнопок у правого края поля.
    // Click one of the buttons on the right edge of the field.
    void clickArrow(gran::AppDriver& driver, const gran::ui::Node& node, float heightFraction)
    {
        const gran::Rect& frame = node.layout.frame;
        gran::platform::Event event;

        event.position = gran::affineApply(gran::ui::nodeToWindow(node),
            {frame.x + frame.width - 5.0f, frame.y + frame.height * heightFraction});
        event.button = gran::platform::MouseButton::LEFT;
        event.kind = gran::platform::EventKind::MOUSE_MOVE;
        driver.window().pushEvent(event);
        driver.settle();
        event.kind = gran::platform::EventKind::MOUSE_DOWN;
        driver.window().pushEvent(event);
        driver.settle();
        event.kind = gran::platform::EventKind::MOUSE_UP;
        driver.window().pushEvent(event);
        driver.settle();
    }

    // Текст остаётся черновиком до Enter, а правильный ввод фиксируется и при потере фокуса.
    // Text stays a draft until Enter, and valid typing also commits on blur.
    void testNumberBoxCommit()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="300" height="200"><Stack><NumberBox id="n" min="-2" max="10"
            value="2" onChange="changed"/><Input id="other"/></Stack></Window>)");
        int changes = 0;
        app.onAction("changed", [&changes](gran::ui::Node&) { ++changes; });
        gran::AppDriver driver(app);
        driver.start();
        auto& box = *app.find("n");

        driver.click(box);
        replaceNumber(driver, "-1.5");
        TEST_ASSERT(box.content.text == "-1.5");
        TEST_ASSERT(box.content.value == 2);
        TEST_ASSERT(changes == 0);
        driver.press(gran::platform::Key::ENTER);
        TEST_ASSERT(box.content.value == -1.5);
        TEST_ASSERT(changes == 1);
        replaceNumber(driver, "4");
        driver.click(*app.find("other"));
        TEST_ASSERT(box.content.value == 4);
        TEST_ASSERT(changes == 2);
    }

    // Невалидный черновик восстанавливает предыдущее значение.
    // An invalid draft restores the previous value.
    void testNumberBoxRejectsInvalid()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="300" height="200"><NumberBox id="n" min="0" max="10"
            value="7" onChange="changed"/></Window>)");
        int changes = 0;
        app.onAction("changed", [&changes](gran::ui::Node&) { ++changes; });
        gran::AppDriver driver(app);
        driver.start();
        auto& box = *app.find("n");
        driver.click(box);

        for (const char* draft : {"abc", "11", "-1", "nan", "inf"})
        {
            replaceNumber(driver, draft);
            driver.press(gran::platform::Key::ENTER);
            TEST_ASSERT(box.content.value == 7);
            TEST_ASSERT(box.content.text == "7");
            TEST_ASSERT(changes == 0);
        }
    }
}

namespace suites
{
    // Клавиши и кнопки используют числовую привязку и ограничивают шаг границей.
    // Keys and buttons use the numeric binding and clamp the step at the bound.
    static void testNumberBoxSteps()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="300" height="200"><Resources>
            <Variable name="amount" type="number" value="9"/></Resources><Stack>
            <NumberBox id="n" width="150" height="40" min="0" max="10" step="2" value="{$amount}"/>
            <NumberBox id="defaultStep" min="0" max="10" value="3"/></Stack></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        auto& box = *app.find("n");
        driver.click(box);
        driver.press(gran::platform::Key::UP);
        TEST_ASSERT(box.content.value == 10);
        clickArrow(driver, box, 0.75f);
        TEST_ASSERT(box.content.value == 8);
        TEST_ASSERT(app.variable("amount") == "8");
        app.setVariableNumber("amount", 3);
        driver.settle();
        TEST_ASSERT(box.content.value == 3);
        TEST_ASSERT(box.content.text == "3");
        auto& defaultStep = *app.find("defaultStep");
        driver.click(defaultStep);
        driver.press(gran::platform::Key::DOWN);
        TEST_ASSERT(defaultStep.content.value == 2);
    }

    // F2 открывает числовой редактор с текущим значением ячейки.
    // F2 opens the numeric editor with the current value of the cell.
    static void testNumberBoxGridEditor()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="300" height="200"><Resources>
            <Data name="rows"><Item amount="4"/></Data><Selection name="sel" model="rows"/>
            </Resources><DataGrid id="grid" items="rows" selection="sel" editable="true" height="150">
            <GridColumn field="amount" type="number" width="120"><EditTemplate>
            <NumberBox id="editor" min="0" max="10"/></EditTemplate></GridColumn></DataGrid></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        auto& rows = *gran::ui::gridRows(*app.find("grid"));
        for (auto& row : rows.children)
            if (row->kind == gran::ui::ElementKind::GRID_ROW)
            {
                driver.click(*gran::ui::gridCell(*row, 0));
                break;
            }
        driver.press(gran::platform::Key::F2);
        auto* editor = app.find("editor");
        TEST_ASSERT(editor != nullptr && editor->content.value == 4 && editor->content.text == "4");
        driver.type("7");
        driver.press(gran::platform::Key::ENTER);
        TEST_ASSERT(app.model("rows").at(0).at("amount") == "7");
        driver.press(gran::platform::Key::F2);
        driver.type("11");
        driver.press(gran::platform::Key::ENTER);
        TEST_ASSERT(app.model("rows").at(0).at("amount") == "7");
        driver.press(gran::platform::Key::ESCAPE);
        TEST_ASSERT(app.model("rows").at(0).at("amount") == "7");
    }

    // Доступность читает подтверждённое число и обновляет его через RangeValue.
    // Accessibility reads the committed number and updates it through RangeValue.
    static void testNumberBoxAccess()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="300" height="200"><NumberBox id="n" min="-2" max="10"
            step="0.5" value="2" onChange="changed"/></Window>)");
        int changes = 0;
        app.onAction("changed", [&changes](gran::ui::Node&) { ++changes; });
        gran::AppDriver driver(app);
        driver.start();
        auto& box = *app.find("n");
        driver.click(box);
        replaceNumber(driver, "3");
        const auto info = gran::a11y::describe(box);
        TEST_ASSERT(info.role == gran::a11y::Role::SPINNER);
        TEST_ASSERT((gran::a11y::patternsOf(box) & gran::a11y::PATTERN_RANGE) != 0);
        TEST_ASSERT(info.minimum == -2 && info.maximum == 10 && info.current == 2);
        TEST_ASSERT(changes == 0);
        auto* tree = driver.window().state().accessTree;
        TEST_ASSERT(tree != nullptr);
        gran::a11y::postRequest(*tree, {gran::a11y::Request::SET_VALUE, &box, {}, 5.5f});
        driver.settle();
        TEST_ASSERT(gran::a11y::describe(box).current == 5.5f && box.content.text == "5.5");
        TEST_ASSERT(changes == 1);
        box.content.readOnly = true;
        TEST_ASSERT(gran::a11y::describe(box).readOnly);
        gran::a11y::postRequest(*tree, {gran::a11y::Request::SET_VALUE, &box, {}, 6.0f});
        driver.settle();
        TEST_ASSERT(box.content.value == 5.5f && box.content.text == "5.5" && changes == 1);
    }

    // Открытие и подтверждение редактора не переписывает исходные значения.
    // Opening and committing the editor preserves the original values.
    static void testNumberBoxGridPreservesOriginal()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="300" height="200"><Resources>
            <Data name="rows"><Item amount="15"/><Item amount=""/></Data><Selection name="sel" model="rows"/>
            </Resources><Stack><DataGrid id="grid" items="rows" selection="sel" editable="true" height="150">
            <GridColumn field="amount" type="number" width="120"><EditTemplate>
            <NumberBox id="editor" min="0" max="10"/></EditTemplate></GridColumn></DataGrid>
            <Input id="other"/></Stack></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        auto& rows = *gran::ui::gridRows(*app.find("grid"));
        std::size_t index = 0;
        for (const auto& row : rows.children)
        {
            if (row->kind != gran::ui::ElementKind::GRID_ROW)
                continue;
            const std::string original = index == 0 ? "15" : "";
            driver.click(*gran::ui::gridCell(*row, 0));
            driver.press(gran::platform::Key::F2);
            TEST_ASSERT(app.find("editor") && app.find("editor")->content.text == original);
            if (index == 0)
                driver.press(gran::platform::Key::ENTER);
            else
                driver.click(*app.find("other"));
            TEST_ASSERT(app.model("rows").at(index++).at("amount") == original);
        }
        TEST_ASSERT(index == 2);
    }

    void registerNumberBoxTests(test::TestRunner& runner)
    {
        runner.add("number box: inverted bounds preserve value and draft", testNumberBoxRejectsInvertedBounds);
        runner.add("number box: binding replaces draft at the same clamped value", testNumberBoxBindingRefreshesClampedDraft);
        runner.add("number box: commit by enter and blur", testNumberBoxCommit);
        runner.add("number box: invalid drafts restore the value", testNumberBoxRejectsInvalid);
        runner.add("number box: stepping and numeric binding", testNumberBoxSteps);
        runner.add("number box: data grid edit template", testNumberBoxGridEditor);
        runner.add("number box: data grid preserves original field", testNumberBoxGridPreservesOriginal);
        runner.add("number box: accessibility range value", testNumberBoxAccess);
    }
}
