#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/a11y/access_tree.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"
#include "gran/markup/form.hpp"
#include "gran/render/text_engine.hpp"
#include "gran/ui/picker.hpp"
#include "gran/ui/node_state.hpp"
#include <stdexcept>

namespace
{
    using gran::platform::Key;
    using gran::ui::Node;

    // Запуск без окна и графического устройства.
    // Run without a native window or a graphics device.
    gran::AppOptions headlessOptions()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        return options;
    }

    // Замена текста через обычные события ввода.
    // Replace the text through normal input events.
    void replaceText(gran::AppDriver& driver, const Node& field, const std::string& text)
    {
        driver.click(field);
        driver.press(Key::A, gran::platform::MODIFIER_CONTROL);
        if (text.empty())
            driver.press(Key::BACKSPACE);
        else
            driver.type(text);
    }

    // Сообщение об ошибке следует за полем в раскладке.
    // The validation message follows its field in the layout.
    const Node& fieldMessage(const Node& field)
    {
        const auto& siblings = field.parent->children;
        for (std::size_t i = 1; i < siblings.size(); ++i)
            if (siblings[i - 1].get() == &field && siblings[i]->content.fieldMessage)
                return *siblings[i];
        throw std::runtime_error("Field validation message missing");
    }

    // Выбрать видимую ячейку по её значению в открытой панели.
    // Select a visible cell by its value in the open popup.
    void clickOption(gran::AppDriver& driver, Node& picker, const std::string& option)
    {
        for (const auto& item : gran::ui::pickerItems(picker).children)
            if (item->visible && item->content.option == option)
            {
                driver.click(*item);
                return;
            }
        throw std::runtime_error("Picker option missing");
    }

    // Координату указателя задаём в долях ширины полосы.
    // Set the pointer coordinate as a fraction of the track width.
    void clickTrack(gran::AppDriver& driver, const Node& slider, float fraction, float dragTo = -1.0f)
    {
        const auto& frame = slider.layout.frame;
        gran::platform::Event event;
        event.position = gran::affineApply(gran::ui::nodeToWindow(slider),
            {frame.x + frame.width * fraction, frame.y + frame.height * 0.5f});
        event.button = gran::platform::MouseButton::LEFT;
        event.kind = gran::platform::EventKind::MOUSE_MOVE;
        driver.window().pushEvent(event);
        event.kind = gran::platform::EventKind::MOUSE_DOWN;
        driver.window().pushEvent(event);
        if (dragTo >= 0.0f)
        {
            event.position = gran::affineApply(gran::ui::nodeToWindow(slider),
                {frame.x + frame.width * dragTo, frame.y + frame.height * 0.5f});
            event.kind = gran::platform::EventKind::MOUSE_MOVE;
            driver.window().pushEvent(event);
        }
        event.kind = gran::platform::EventKind::MOUSE_UP;
        driver.window().pushEvent(event);
        driver.settle();
    }
}

namespace form_tests
{
    void xpathFieldTargets()
    {
        gran::markup::FormDocument document("samples/forms/profile.xsd", "samples/forms/profile.xml");
        const std::string name = "/profile[@age='32']/name";
        const std::string age = "/profile[name='Анна']/@age";
        TEST_ASSERT(document.value(name) == "Анна");
        TEST_ASSERT(document.value(age) == "32");
        TEST_ASSERT(document.update(name, "Mary").empty());
        TEST_ASSERT(document.value(name) == "Mary");
        TEST_ASSERT(!document.update(age, "42").empty());
        TEST_ASSERT(document.value("/profile/@age") == "32");
        TEST_ASSERT_THROWS(document.value("/profile/@"), gran::GranException);
        TEST_ASSERT_THROWS(document.value("/profile/@age | /profile/name"), gran::GranException);
    }

    void slottedFieldKeepsItsContainerVisible()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window xmlns:xi="http://www.w3.org/2001/XInclude" xmlns:w="urn:gran:samples:widgets">
            <Resources><xi:include href="samples/components/widgets.xml"/></Resources>
            <Form schema="samples/forms/profile.xsd" document="samples/forms/profile.xml">
            <w:Card title="Profile" accent="#445566">
              <Field id="hidden" path="/profile/name" relevant="false"/>
              <Text id="neighbor">Visible</Text>
            </w:Card></Form></Window>)");
        const auto* field = app.find("hidden");
        const auto* neighbor = app.find("neighbor");
        TEST_ASSERT(field && neighbor);
        TEST_ASSERT(!gran::ui::isShown(*field) && gran::ui::isShown(*neighbor));
        TEST_ASSERT(!fieldMessage(*field).visible);
    }

    // Схема ограничивает лист и атрибут, оставляя прежнее принятое значение.
    // The schema constrains a leaf and an attribute and preserves the previous accepted value.
    void validation()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="640" height="720">
            <Form id="profile" schema="samples/forms/profile.xsd" document="samples/forms/profile.xml">
            <Field id="name" path="/profile/name"/><Field id="age" path="/profile/@age"/>
            </Form></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        auto& name = *app.find("name");
        auto& age = *app.find("age");
        const auto& document = *app.find("profile")->content.form;

        TEST_ASSERT(name.content.text == "Анна" && age.content.text == "32");
        replaceText(driver, name, "Mary");
        replaceText(driver, age, "42");
        TEST_ASSERT(document.value("/profile/name") == "Mary");
        TEST_ASSERT(document.value("/profile/@age") == "42");
        const auto accepted = document.xml();
        replaceText(driver, age, "126");
        TEST_ASSERT(age.content.text == "126" && document.value("/profile/@age") == "12");
        TEST_ASSERT(fieldMessage(age).visible && !fieldMessage(age).content.text.empty());
        auto* profile = app.find("profile");
        const auto saved = gran::ui::captureState(*profile, &age);
        replaceText(driver, age, "50");
        gran::ui::restoreState(*profile, saved, false);
        TEST_ASSERT(age.content.text == "126" && document.value("/profile/@age") == "12");
        TEST_ASSERT(fieldMessage(age).visible);
        replaceText(driver, age, "42");
        TEST_ASSERT(!fieldMessage(age).visible && document.xml() == accepted);
        replaceText(driver, name, std::string(41, 'x'));
        TEST_ASSERT(document.value("/profile/name") == std::string(40, 'x'));
        TEST_ASSERT(fieldMessage(name).visible && !fieldMessage(name).content.text.empty());
    }

    // Вычисляемые ограничения меняют доступность поля и проверку значения.
    // Computed constraints change field availability and value validation.
    void bindings()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="640" height="720"><Resources>
            <Variable name="locked" type="boolean" value="false"/>
            <Variable name="needed" type="boolean" value="false"/>
            <Variable name="shown" type="boolean" value="true"/>
            </Resources><Form id="profile" schema="samples/forms/profile.xsd" document="samples/forms/profile.xml">
            <Field id="name" path="/profile/name" readonly="{$locked}" required="{$needed}" relevant="{$shown}"/>
            </Form></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        auto& name = *app.find("name");
        TEST_ASSERT(!name.content.readOnly && !name.content.required && name.content.relevant);
        app.setVariableBoolean("locked", true);
        app.setVariableBoolean("needed", true);
        app.refreshBindings();
        driver.settle();
        TEST_ASSERT(name.content.readOnly && name.content.required);
        replaceText(driver, name, "Bob");
        TEST_ASSERT(name.content.text == "Анна");
        app.setVariableBoolean("locked", false);
        app.refreshBindings();
        driver.settle();
        replaceText(driver, name, "");
        TEST_ASSERT(fieldMessage(name).visible);
        app.setVariableBoolean("shown", false);
        app.refreshBindings();
        driver.settle();
        TEST_ASSERT(!name.content.relevant && !fieldMessage(name).visible);
        TEST_ASSERT(name.content.form->value("/profile/name") == "Анна");
    }
}

namespace field_tests
{
    // Маска, поиск и пароль используют одинаковый путь событий клавиатуры.
    // Masking, search and password use the same keyboard event route.
    void textFields()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="640" height="720"><Stack>
            <Input id="code" mask="?-##"/><SearchBox id="search"/><PasswordBox id="password"/>
            </Stack></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        auto& code = *app.find("code");
        auto& search = *app.find("search");
        auto& password = *app.find("password");
        replaceText(driver, code, "Я-5a6");
        TEST_ASSERT(code.content.text == "Я-56");
        replaceText(driver, search, "query");
        TEST_ASSERT(search.content.text == "query");
        driver.press(Key::ESCAPE);
        TEST_ASSERT(search.content.text.empty());
        replaceText(driver, password, "Яa");
        TEST_ASSERT(password.content.text == "Яa");
        TEST_ASSERT(gran::render::isPasswordMasked(password));
        TEST_ASSERT(gran::render::displayedText(password) == "••");
    }

    // Навигация календаря не подтверждает значение, щелчок по дню подтверждает.
    // Navigating the calendar leaves the value intact and clicking a day commits it.
    void date()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="640" height="720">
            <DatePicker id="date" width="180" value="2028-02-28"/></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        auto& picker = *app.find("date");
        driver.click(picker);
        clickOption(driver, picker, "2028-02-29");
        TEST_ASSERT(picker.content.option == "2028-02-29");
        driver.click(picker);
        clickOption(driver, picker, "2028-02-29");
        TEST_ASSERT(gran::a11y::describe(picker).value == "2028-02-29");
        driver.click(picker);
        driver.click(*gran::ui::pickerItems(picker).children.at(6));
        TEST_ASSERT(picker.content.option == "2028-02-29");
        clickOption(driver, picker, "2028-03-01");
        TEST_ASSERT(picker.content.option == "2028-03-01");
    }

    // Выбор часа открывает минуты, а выбор минуты подтверждает время.
    // Choosing an hour opens the minutes and choosing a minute commits the time.
    void time()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="640" height="720">
            <TimePicker id="time" width="180" value="12:30"/></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        auto& picker = *app.find("time");
        driver.click(picker);
        auto& hour = *gran::ui::pickerItems(picker).children.at(9);
        hour.content.text = "Morning";
        hour.content.option = "9x";
        driver.click(hour);
        TEST_ASSERT(picker.content.pickerHour < 0 && picker.content.option == "12:30");
        hour.content.option = "09";
        clickOption(driver, picker, "09");
        TEST_ASSERT(picker.content.option == "12:30");
        clickOption(driver, picker, "09:45");
        TEST_ASSERT(picker.content.option == "09:45");
    }

    // Ввод произвольного цвета и выбор готового цвета используют одно значение.
    // Typing a custom color and choosing a preset share the same value.
    void color()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="640" height="720">
            <ColorPicker id="color" width="180" value="#008000"/></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        auto& picker = *app.find("color");
        replaceText(driver, picker, "#abc123");
        TEST_ASSERT(picker.content.option == "#abc123");
        replaceText(driver, picker, "#abc");
        const auto saved = gran::ui::captureState(picker, &picker);
        app.selectOption(picker, "#ff0000");
        gran::ui::restoreState(picker, saved, false);
        TEST_ASSERT(picker.content.text == "#abc" && picker.content.option == "#abc123");
        driver.press(Key::DOWN);
        clickOption(driver, picker, "#ff0000");
        TEST_ASSERT(picker.content.option == "#ff0000");
    }

    // Переключаем бегунок мышью и проверяем обе границы клавишами.
    // Switch thumbs with the mouse and check both bounds with the keyboard.
    void range()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="640" height="720">
            <RangeSlider id="range" accessibleName="Range" width="300" value="20" upper="75" min="0" max="100" step="5"/>
            </Window>)");
        gran::AppDriver driver(app);
        driver.start();
        auto& slider = *app.find("range");
        TEST_ASSERT(slider.content.value == 20 && slider.content.upperValue == 75);
        clickTrack(driver, slider, 0.25f);
        TEST_ASSERT(slider.content.value == 25 && slider.content.upperValue == 75);
        TEST_ASSERT(gran::a11y::describe(slider).name == "Range, "
            + gran::i18n::format(gran::i18n::Message::RANGE_LOWER_BOUND));
        for (int i = 0; i < 12; ++i)
            driver.press(Key::RIGHT);
        TEST_ASSERT(slider.content.value == 75 && slider.content.upperValue == 75);
        clickTrack(driver, slider, 0.9f);
        TEST_ASSERT(slider.content.upperValue > 75 && slider.content.value == 75);
        TEST_ASSERT(gran::a11y::describe(slider).name == "Range, "
            + gran::i18n::format(gran::i18n::Message::RANGE_UPPER_BOUND));
        for (int i = 0; i < 12; ++i)
            driver.press(Key::LEFT, gran::platform::MODIFIER_SHIFT);
        TEST_ASSERT(slider.content.value == 75 && slider.content.upperValue == 75);
        clickTrack(driver, slider, 0.75f, 0.60f);
        TEST_ASSERT(slider.content.value == 60 && slider.content.upperValue == 75);
    }
}

namespace suites
{
    // Снимок восстанавливает владельцев и их порождённые элементы.
    // Restore the owners and their generated controls together.
    static void testPickerState()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window><Stack id="root"><Calendar id="calendar" value="2028-01-10"/>
            <TagBox id="tags" value="before"/></Stack></Window>)");
        auto& calendar = *app.find("calendar");
        auto& tags = *app.find("tags");
        calendar.content.option = "2028-02-29";
        gran::ui::setTags(tags, "after,work");
        auto saved = gran::ui::captureState(*app.find("root"), nullptr);
        calendar.content.option = "2028-03-01";
        gran::ui::setTags(tags, "other");
        gran::ui::restoreState(*app.find("root"), saved, false);
        TEST_ASSERT(calendar.content.option == "2028-02-29" && calendar.content.pickerMonth == 2);
        TEST_ASSERT(tags.content.option == "after,work" && tags.children.at(2)->content.option == "work");
    }

    // Новая метка очищает поле ввода, кнопка удаляет только свою метку.
    // A new tag clears the entry and a removal button affects only its own tag.
    static void testTags()
    {
        gran::Application app(headlessOptions());
        app.loadString(R"(<Window width="640" height="720">
            <TagBox id="tags" width="300" value="work,home"/></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        auto& box = *app.find("tags");
        auto& input = *box.children.at(0);
        replaceText(driver, input, "weekend");
        driver.press(Key::ENTER);
        TEST_ASSERT(box.content.option == "work,home,weekend" && input.content.text.empty());
        driver.click(*box.children.at(1));
        TEST_ASSERT(box.content.option == "home,weekend");
        auto& last = *box.children.at(2);
        int leaves = 0;
        app.addEventListener(last, "pointerLeave", [&leaves](Node&, gran::UiEvent&) { ++leaves; });
        driver.click(last);
        TEST_ASSERT(!last.visible && box.content.option == "home" && leaves == 1);
    }

    void registerFormControlsTests(test::TestRunner& runner)
    {
        runner.add("form: XPath predicates resolve leaf and attribute", form_tests::xpathFieldTargets);
        runner.add("form: hidden slotted field preserves sibling visibility", form_tests::slottedFieldKeepsItsContainerVisible);
        runner.add("form: schema validates leaf and attribute", form_tests::validation);
        runner.add("form: computed readonly, required and relevant", form_tests::bindings);
        runner.add("form controls: UTF-8 mask, search and password", field_tests::textFields);
        runner.add("date picker: leap day and next month", field_tests::date);
        runner.add("time picker: hour followed by minute", field_tests::time);
        runner.add("color picker: custom color and preset", field_tests::color);
        runner.add("range slider: both thumbs stop at the opposite value", field_tests::range);
        runner.add("tag box: add and remove through input", testTags);
        runner.add("forms: calendar and tag state survives restore", testPickerState);
    }
}
