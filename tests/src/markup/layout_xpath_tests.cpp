#include "framework/test_framework.hpp"
#include "support/layout_helpers.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/application.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/commands.hpp"
#include "gran/app/internal/layout_panel.hpp"
#include "gran/core/i18n.hpp"
#include "gran/ui/node.hpp"

namespace
{
    constexpr auto MARKUP = R"(<Window><Stack id="main">
        <Box id="box" customizable="style" width="120" height="60"/>
        <Tabs>
            <Tab id="tab1" text="First"><Text>One</Text></Tab>
            <Tab id="tab2" text="Second"><Text>Two</Text></Tab>
        </Tabs>
    </Stack></Window>)";

    // Находим команду внутри вкладки по действию, которое получает приложение.
    // Locate the tab command by the action delivered to the application.
    gran::ui::Node* findXPathButton(gran::ui::Node& rows)
    {
        for (const auto& child : rows.children)
            if (child->content.onClick == "gran:layout:xpath") return child.get();
        return nullptr;
    }

    // Запускаем запрос через кнопку и считываем текст в интерфейсе.
    // Run the query through its button and read the text in the interface.
    std::string runQuery(gran::Application& app, gran::AppDriver& driver, const char* query, bool typeQuery = false)
    {
        auto* input = app.find("layout-xpath-query");
        auto* result = app.find("layout-xpath-result");
        TEST_ASSERT(input && result && input->parent && input->parent == result->parent);
        auto* button = findXPathButton(*input->parent);
        TEST_ASSERT(button);
        if (typeQuery)
        {
            driver.click(*input);
            driver.press(gran::platform::Key::A, gran::platform::MODIFIER_CONTROL);
            driver.type(query);
            TEST_ASSERT(input->content.text == query);
        }
        else
        {
            gran::app::writeProperty(app, *input, "text", query);
            driver.settle();
        }
        driver.click(*button);
        return result->content.text;
    }

    // После вставки без DOM-элемента запрос видит новый живой узел.
    // A node inserted without a DOM element becomes visible to the query.
    void checkDynamicNodeInsertion(gran::Application& app, gran::AppDriver& driver)
    {
        TEST_ASSERT(runQuery(app, driver, "count(//Text[@id='late'])") == "0");
        auto* mainStack = app.find("main");
        TEST_ASSERT(mainStack);
        auto newNode = std::make_unique<gran::ui::Node>();
        newNode->kind = gran::ui::ElementKind::TEXT;
        newNode->id = "late";
        newNode->content.text = "Fresh";
        app.append(*mainStack, std::move(newNode));
        TEST_ASSERT(runQuery(app, driver, "count(//Text[@id='late' and @text='Fresh'])") == "1");
    }

    // Проверяем пустой и атрибутный наборы, ошибку и успешный повтор.
    // Check empty and attribute sets, an error, and a successful retry.
    void checkXPathResults(gran::Application& app, gran::AppDriver& driver)
    {
        using gran::i18n::format;
        using gran::i18n::Message;
        TEST_ASSERT(runQuery(app, driver, "//Text[@id='missing']") == format(Message::INSPECT_XPATH_COUNT, {"0", "0"}));
        const auto attributes = format(Message::INSPECT_XPATH_COUNT, {"1", "1"}) + "\n@id = late";
        TEST_ASSERT(runQuery(app, driver, "//Text[@id='late']/@id") == attributes);
        const auto errorPrefix = format(Message::INSPECT_XPATH_ERROR, {""});
        TEST_ASSERT(runQuery(app, driver, "count(").find(errorPrefix) == 0);
        TEST_ASSERT(runQuery(app, driver, "count(//TabHeader)", true) == "2");
    }

    // Возврат с кнопки запуска показывает поле после прокрутки результатов.
    // Returning from Run reveals the query field after scrolling the results.
    void checkXPathFocusAfterScroll(gran::Application& app, gran::AppDriver& driver)
    {
        using namespace gran;
        auto& host = *app.find("main");
        auto& input = *app.find("layout-xpath-query");
        auto& scroll = *input.parent->parent;
        TEST_ASSERT(scroll.kind == ui::ElementKind::SCROLL && scroll.parent);
        auto* header = ui::headerOfPage(*scroll.parent);
        TEST_ASSERT(header && header->parent);
        auto* more = ui::toolBarMore(*header->parent);
        TEST_ASSERT(more && more->visible);
        for (unsigned row = 0; row < 90; ++row)
            app.append(host, std::make_unique<ui::Node>());
        TEST_ASSERT(!runQuery(app, driver, "//*").empty());
        TEST_ASSERT(more->visible);
        platform::Event wheel{};
        wheel.kind = platform::EventKind::MOUSE_WHEEL;
        wheel.position = driver.centerOf(scroll);
        wheel.wheel.y = -20;
        driver.window().pushEvent(wheel);
        driver.settle();
        TEST_ASSERT(scroll.layout.scrollOffset.y > 0 && !rectContains(scroll.layout.frame, driver.centerOf(input)));
        driver.press(platform::Key::TAB, platform::MODIFIER_SHIFT);
        TEST_ASSERT((input.stateMask & style::stateBit(style::State::FOCUSED)) != 0);
        TEST_ASSERT(rectContains(scroll.layout.frame, driver.centerOf(input)));
    }

    // Два события фокуса в одной очереди используют одну раскладку содержимого.
    // Two queued focus events share one arrangement of the scroll content.
    void testQueuedTabFocus()
    {
        using namespace gran;
        AppOptions options;
        options.headless = true;
        options.backend = rhi::BackendKind::NONE;
        Application app(options);
        app.loadString(R"(<Window><Scroll id="scroll" width="180" height="100"><Stack>
            <Button id="first" text="First" height="30"/><Box height="140"/>
            <Button id="second" text="Second" height="30"/><Box height="140"/>
            <Button id="third" text="Third" height="30"/><Box height="400"/>
        </Stack></Scroll></Window>)");
        AppDriver driver(app);
        driver.start();
        auto& scroll = *app.find("scroll");
        auto& third = *app.find("third");
        TEST_ASSERT(!rectContains(scroll.layout.frame, driver.centerOf(third)));
        app.focus(app.find("first"));
        platform::Event tab{};
        tab.kind = platform::EventKind::KEY_DOWN;
        tab.key = platform::Key::TAB;
        driver.window().pushEvent(tab);
        driver.window().pushEvent(tab);
        driver.step();
        TEST_ASSERT((third.stateMask & style::stateBit(style::State::FOCUSED)) != 0);
        TEST_ASSERT(rectContains(scroll.layout.frame, driver.centerOf(third)));
    }

    // Запрос видит служебные заголовки данного окна и игнорирует инспектор.
    // The query sees the current window's generated tab headers and ignores the inspector.
    void testLayoutXPath()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran::Application app(options);
        app.loadString(MARKUP);
        app.openWindowString(R"(<Window><Box id="otherWindow"/></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        app.setEditMode(true);
        auto* box = app.find("box");
        TEST_ASSERT(box && app.find("otherWindow") && driver.windowCount() == 2);
        driver.click(*box, gran::platform::MouseButton::RIGHT);
        auto* result = app.find("layout-xpath-result");
        TEST_ASSERT(result && result->parent && result->parent->parent && result->parent->parent->parent);
        auto* header = gran::ui::headerOfPage(*result->parent->parent->parent);
        TEST_ASSERT(header);
        support::clickTabHeader(driver, *header);
        TEST_ASSERT(header->content.checked);
        TEST_ASSERT(runQuery(app, driver, "count(//TabHeader)") == "2");
        TEST_ASSERT(runQuery(app, driver, "count(//*[@id='otherWindow' or @id='layout-xpath-query'])") == "0");
        checkDynamicNodeInsertion(app, driver);
        checkXPathResults(app, driver);
        checkXPathFocusAfterScroll(app, driver);
    }

    // Корень письменно представлен как /, пароль сохраняет только открытое состояние.
    // Represent the document root as / and expose only non-secret password-node state.
    void testXPathDocumentRootAndPassword()
    {
        using gran::app::panel::queryWindowTree;
        using gran::i18n::format;
        using gran::i18n::Message;
        gran::ui::Node password;
        password.kind = gran::ui::ElementKind::INPUT;
        password.id = "secret";
        password.content.password = true;
        password.content.text = "redact-me";
        password.visible = false;
        password.enabled = false;
        password.content.checked = true;
        TEST_ASSERT(queryWindowTree(password, "/") == format(Message::INSPECT_XPATH_COUNT, {"1", "1"}) + "\n/");
        const auto noNodes = format(Message::INSPECT_XPATH_COUNT, {"0", "0"});
        TEST_ASSERT(queryWindowTree(password, "//Input/text()") == noNodes);
        TEST_ASSERT(queryWindowTree(password, "//Input/@text") == noNodes);
        TEST_ASSERT(queryWindowTree(password, "string(.)") == format(Message::INSPECT_XPATH_EMPTY_STRING));
        TEST_ASSERT(queryWindowTree(password, "count(//Input[@visible='false' and @enabled='false' and @checked='true'])") == "1");
    }
}

namespace suites
{
    void registerLayoutXPathTests(test::TestRunner& runner)
    {
        runner.add("layout: xpath query and result", testLayoutXPath);
        runner.add("layout: queued tab navigation reveals the final focus", testQueuedTabFocus);
        runner.add("layout: xpath document root and password text", testXPathDocumentRootAndPassword);
    }
}
