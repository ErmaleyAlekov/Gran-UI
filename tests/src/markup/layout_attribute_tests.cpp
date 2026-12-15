#include "framework/test_framework.hpp"
#include "support/layout_helpers.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/application.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/commands.hpp"
#include "gran/core/i18n.hpp"
#include "gran/ui/node.hpp"

namespace
{
    constexpr auto MARKUP = R"(<Window><Resources>
        <Data name="first"><Item text="A"/></Data><Data name="second"><Item text="B"/></Data>
        <Selection name="selectedFirst" model="first"/><Selection name="selectedSecond" model="second"/>
        </Resources><Stack>
        <Box id="target" customizable="attributes" width="120" height="60"/>
        <Input id="optional" customizable="attributes" placeholder="" width="120"/>
        <Button id="styleOnly" customizable="style" onClick="original">Button</Button>
        <Stack id="bound" customizable="attributes" items="first" selection="selectedFirst" minHeight="36">
            <ItemTemplate><Text>{@text}</Text></ItemTemplate>
        </Stack>
        <Input id="secret" customizable="attributes" password="true" value="secret-text" width="120"/>
    </Stack></Window>)";

    // Подключаемся к работающему инспектору и выбираем вкладку правки.
    // Open the actual inspector and select its attribute editing tab.
    void openAttributeTab(gran::Application& app, gran::AppDriver& driver, const char* id)
    {
        auto* target = app.find(id);
        TEST_ASSERT(target);
        driver.click(*target, gran::platform::MouseButton::RIGHT);
        auto* field = app.find("layout-attribute-name");
        TEST_ASSERT(field && field->parent && field->parent->parent && field->parent->parent->parent);
        auto* header = gran::ui::headerOfPage(*field->parent->parent->parent);
        TEST_ASSERT(header);
        support::clickTabHeader(driver, *header);
        TEST_ASSERT(header->content.checked);
    }

    // Заполняем поля и передаём команду через её кнопку.
    // Fill the fields and invoke the command through its button.
    void runAttributeAction(gran::Application& app, gran::AppDriver& driver, const char* action,
        const char* name, const char* value = nullptr)
    {
        auto* field = app.find("layout-attribute-name");
        auto* input = app.find("layout-attribute-value");
        TEST_ASSERT(field && input && field->parent && field->parent == input->parent);
        gran::app::writeProperty(app, *field, "text", name);
        if (value) gran::app::writeProperty(app, *input, "text", value);
        driver.settle();
        for (const auto& child : field->parent->children)
        {
            if (child->content.onClick != std::string("gran:layout:") + action) continue;
            driver.click(*child);
            return;
        }
        TEST_ASSERT(false);
    }

    // Читаем, меняем и удаляем атрибут, проверяя откат ошибки построителя.
    // Read, change, and remove the attribute, checking rollback on a builder error.
    void checkWidth(gran::Application& app, gran::AppDriver& driver)
    {
        using gran::i18n::format;
        using gran::i18n::Message;
        openAttributeTab(app, driver, "target");
        auto* target = app.find("target");
        auto* field = app.find("layout-attribute-value");
        auto* feedback = app.find("feedback");
        TEST_ASSERT(target && field && feedback);
        runAttributeAction(app, driver, "attributeRead", "width");
        TEST_ASSERT(field->content.text == "120" && feedback->content.text == format(Message::ATTRIBUTE_PRESENT));
        runAttributeAction(app, driver, "attributeSet", "width", "160");
        TEST_ASSERT(app.markupAttribute(*target, "width") == "160" && target->layout.frame.width == 160);
        runAttributeAction(app, driver, "attributeSet", "width", "invalid-width");
        TEST_ASSERT(app.markupAttribute(*target, "width") == "160" && target->layout.frame.width == 160);
        TEST_ASSERT(!feedback->content.text.empty() && feedback->content.text != format(Message::ATTRIBUTE_PRESENT));
        runAttributeAction(app, driver, "attributeRemove", "width");
        runAttributeAction(app, driver, "attributeRead", "width");
        TEST_ASSERT(!app.markupAttribute(*target, "width") && field->content.text.empty());
        TEST_ASSERT(feedback->content.text == format(Message::ATTRIBUTE_ABSENT));
    }

    // Отсутствующий атрибут и пустое значение отличаются даже при одинаковом поле.
    // An absent attribute and an empty value differ even when the input looks the same.
    void checkEmptyAndDenied(gran::Application& app, gran::AppDriver& driver)
    {
        using gran::i18n::format;
        using gran::i18n::Message;
        driver.press(gran::platform::Key::ESCAPE);
        openAttributeTab(app, driver, "optional");
        auto* target = app.find("optional");
        TEST_ASSERT(target);
        runAttributeAction(app, driver, "attributeRead", "placeholder");
        TEST_ASSERT(app.markupAttribute(*target, "placeholder") == "");
        TEST_ASSERT(app.find("layout-attribute-value")->content.text.empty());
        TEST_ASSERT(app.find("feedback")->content.text == format(Message::ATTRIBUTE_EMPTY));
        runAttributeAction(app, driver, "attributeRemove", "placeholder");
        TEST_ASSERT(!app.markupAttribute(*target, "placeholder"));
        TEST_ASSERT(app.find("layout-attribute-value")->content.text.empty());
        TEST_ASSERT(app.find("feedback")->content.text == format(Message::ATTRIBUTE_ABSENT));
        driver.press(gran::platform::Key::ESCAPE);
        openAttributeTab(app, driver, "styleOnly");
        runAttributeAction(app, driver, "attributeSet", "onClick", "replacement");
        target = app.find("styleOnly");
        TEST_ASSERT(target && app.markupAttribute(*target, "onClick") == "original");
        TEST_ASSERT(app.find("feedback")->content.text.find(format(Message::OVERLAY_DENIED, {"onClick"})) != std::string::npos);
    }

    // Совместимость источника и выделения проверяется после XSD.
    // Check that source and selection compatibility is enforced after XSD validation.
    void checkBindingRollback(gran::Application& app, gran::AppDriver& driver)
    {
        using gran::i18n::format;
        using gran::i18n::Message;
        driver.press(gran::platform::Key::ESCAPE);
        openAttributeTab(app, driver, "bound");
        auto* target = app.find("bound");
        auto* field = app.find("layout-attribute-value");
        auto* feedback = app.find("feedback");
        TEST_ASSERT(target && field && feedback);
        runAttributeAction(app, driver, "attributeSet", "selection", "selectedSecond");
        TEST_ASSERT(app.markupAttribute(*target, "selection") == "selectedFirst");
        TEST_ASSERT(target->content.selection == "selectedFirst");
        TEST_ASSERT(!feedback->content.text.empty() && feedback->content.text != format(Message::ATTRIBUTE_PRESENT));
        runAttributeAction(app, driver, "attributeSet", "items", "second");
        TEST_ASSERT(app.markupAttribute(*target, "items") == "first" && target->content.items == "first");
        runAttributeAction(app, driver, "attributeRead", "selection");
        TEST_ASSERT(field->content.text == "selectedFirst" && feedback->content.text == format(Message::ATTRIBUTE_PRESENT));
    }

    // Инспектор не позволяет открыть скрытое значение снятием признака пароля.
    // The inspector cannot expose a protected value by clearing the password flag.
    void checkPasswordRemainsMasked(gran::Application& app, gran::AppDriver& driver)
    {
        using gran::i18n::format;
        using gran::i18n::Message;
        driver.press(gran::platform::Key::ESCAPE);
        openAttributeTab(app, driver, "secret");
        auto* target = app.find("secret");
        auto* feedback = app.find("feedback");
        TEST_ASSERT(target && feedback && target->content.password);
        runAttributeAction(app, driver, "attributeSet", "password", "false");
        TEST_ASSERT(app.markupAttribute(*target, "password") == "true" && target->content.password);
        const auto denied = format(Message::OVERLAY_DENIED, {"password"});
        TEST_ASSERT(feedback->content.text.find(denied) != std::string::npos);
        runAttributeAction(app, driver, "attributeRemove", "password");
        TEST_ASSERT(app.markupAttribute(*target, "password") == "true" && target->content.password);
        TEST_ASSERT(feedback->content.text.find(denied) != std::string::npos);
    }

    // Проверяем полный цикл правки через приложение без окна ОС.
    // Exercise the full editing workflow through the application without a native window.
    void testLayoutAttributeEditing()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran::Application app(options);
        app.loadString(MARKUP);
        gran::AppDriver driver(app);
        driver.start();
        app.setEditMode(true);
        checkWidth(app, driver);
        checkEmptyAndDenied(app, driver);
        checkBindingRollback(app, driver);
        checkPasswordRemainsMasked(app, driver);
    }
}

namespace suites
{
    void registerLayoutAttributeTests(test::TestRunner& runner)
    {
        runner.add("layout: inspect and edit live attributes", testLayoutAttributeEditing);
    }
}
