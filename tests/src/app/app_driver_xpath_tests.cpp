#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"
#include "gran/ui/node.hpp"

namespace
{
    constexpr auto MARKUP = R"(<Window width="300" height="200">
        <Stack id="host" padding="10" spacing="8">
            <Button id="first" onClick="increment" customizable="style">First</Button>
            <Button id="second">Second</Button>
        </Stack>
    </Window>)";

    gran::AppOptions options()
    {
        gran::AppOptions result;
        result.headless = true;
        result.backend = gran::rhi::BackendKind::NONE;
        return result;
    }

    // Запрос возвращает узлы окна в порядке документа даже при обратном объединении.
    // The query returns live window nodes in document order even for a reversed union.
    void testAppDriverXPath()
    {
        gran::Application app(options());
        app.loadString(MARKUP);
        auto& other = app.openWindowString(R"(<Window><Button id="other">Other</Button></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        const auto nodes = driver.findAllByXPath(0, "//Button[@id='second'] | //Button[@id='first']");
        TEST_ASSERT(nodes.size() == 2 && nodes[0] == app.find("first") && nodes[1] == app.find("second"));
        TEST_ASSERT(driver.findAllByXPath(0, "//Button[@id='other']").empty());
        TEST_ASSERT(driver.findAllByXPath(1, "//Button").size() == 1);
        TEST_ASSERT(&driver.requireOneByXPath(1, "//Button[@id='other']") == gran::ui::findNode(other, "other"));
        int incrementCount = 0;
        app.onAction("increment", [&incrementCount](gran::ui::Node&) { ++incrementCount; });
        driver.click(driver.requireOneByXPath(0, "//Button[@id='first']"));
        TEST_ASSERT(incrementCount == 1);
        auto dynamic = std::make_unique<gran::ui::Node>();
        dynamic->kind = gran::ui::ElementKind::TEXT;
        dynamic->content.text = "Fresh";
        auto& added = app.append(*app.find("host"), std::move(dynamic));
        TEST_ASSERT(&driver.requireOneByXPath(0, "//Text[@text='Fresh']") == &added);
        app.remove(added);
        TEST_ASSERT(driver.findAllByXPath(0, "//Text[@text='Fresh']").empty());
    }

    // Внешний драйвер видит открытый инспектор, чтобы тестировать его органы управления.
    // The external driver sees the open inspector so it can exercise its controls.
    void testAppDriverXPathInspector()
    {
        gran::Application app(options());
        app.loadString(MARKUP);
        gran::AppDriver driver(app);
        driver.start();
        app.setEditMode(true);
        constexpr auto query = "//Input[@id='layout-xpath-query']";
        TEST_ASSERT(driver.findAllByXPath(0, query).empty());
        driver.click(driver.requireOneByXPath(0, "//Button[@id='first']"), gran::platform::MouseButton::RIGHT);
        auto& input = driver.requireOneByXPath(0, query);
        TEST_ASSERT(&input == app.find("layout-xpath-query"));
        const auto* dialog = gran::ui::popupOf(&input);
        TEST_ASSERT(dialog && dialog->layoutInspector && dialog->visible);
    }

    // Ошибка кратности сообщает исходный запрос и фактическое число совпадений.
    // A cardinality error reports the original query and actual result count.
    void checkCount(gran::AppDriver& driver, const char* expression, const char* count)
    {
        try
        {
            driver.requireOneByXPath(0, expression);
        }
        catch (const gran::GranException& error)
        {
            using namespace gran::i18n;
            TEST_ASSERT(error.getMessage() == format(Message::APP_DRIVER_XPATH_COUNT, {expression, count}));
            return;
        }
        TEST_ASSERT(false);
    }

    // Из результата нельзя получить скаляр, атрибут, текст или сам документ.
    // A scalar, attribute, text node, or document cannot resolve to a live UI node.
    void testAppDriverXPathErrors()
    {
        gran::Application app(options());
        app.loadString(MARKUP);
        gran::AppDriver driver(app);
        driver.start();
        TEST_ASSERT_THROWS(driver.findAllByXPath(1, "//Button"), gran::GranException);
        TEST_ASSERT_THROWS(driver.findAllByXPath(0, "count("), gran::GranException);
        TEST_ASSERT_THROWS(driver.findAllByXPath(0, "count(//Button)"), gran::GranException);
        TEST_ASSERT_THROWS(driver.findAllByXPath(0, "//Button/@id"), gran::GranException);
        TEST_ASSERT_THROWS(driver.findAllByXPath(0, "//Button/text()"), gran::GranException);
        TEST_ASSERT_THROWS(driver.findAllByXPath(0, "/"), gran::GranException);
        checkCount(driver, "//Text[@id='missing']", "0");
        checkCount(driver, "//Button", "2");
    }
}

namespace suites
{
    void registerAppDriverXPathTests(test::TestRunner& runner)
    {
        runner.add("driver: xpath finds live nodes in the selected window", testAppDriverXPath);
        runner.add("driver: xpath reaches the open inspector", testAppDriverXPathInspector);
        runner.add("driver: xpath rejects non-elements and wrong match counts", testAppDriverXPathErrors);
    }
}
