#include "framework/test_framework.hpp"
#include "support/layout_helpers.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/application.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/style/style_sheet.hpp"
#include "gran/ui/node.hpp"

namespace
{
    constexpr auto MARKUP = R"(<Window><Stack id="host" customizable="style" width="240" height="180">
        <Box id="sibling" customizable="style" width="90" height="40"/>
    </Stack></Window>)";

    // Ищем строку среди текстовых узлов вкладки.
    // Find a row among the tab's text nodes.
    bool hasStyleRow(const gran::ui::Node& rows, const char* text)
    {
        for (const auto& row : rows.children)
            if (row->kind == gran::ui::ElementKind::TEXT && row->content.text == text) return true;
        return false;
    }

    // У вкладки с деревом тот же путь к заголовку, что и у остальных вкладок.
    // Locate the tree tab header through the same path as the other tabs.
    gran::ui::Node& treeHeader(gran::Application& app)
    {
        auto* rows = app.find("layout-tree-rows");
        TEST_ASSERT(rows && rows->parent && rows->parent->parent);
        auto* header = gran::ui::headerOfPage(*rows->parent->parent);
        TEST_ASSERT(header);
        return *header;
    }

    // После выбора диалог перестраивается, поэтому заголовок ищем заново.
    // The dialog is rebuilt after selection, so look up its header again.
    void selectNode(gran::Application& app, gran::AppDriver& driver, std::uint64_t serial)
    {
        auto* button = app.find("layout-tree-node-" + std::to_string(serial));
        TEST_ASSERT(button && button->content.onClick == "gran:layout:inspectNode");
        driver.click(*button);
        TEST_ASSERT(treeHeader(app).content.checked);
    }

    // Узел из кода доступен для просмотра, авторский сосед — также для правки.
    // A programmatic node is inspectable, while its authored sibling is also editable.
    void testLayoutInspectionTree()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran::Application app(options);
        app.loadString(MARKUP);
        auto* host = app.find("host");
        auto* sibling = app.find("sibling");
        TEST_ASSERT(host && sibling);
        auto anonymous = std::make_unique<gran::ui::Node>();
        using namespace gran::style;
        setDeclaration(anonymous->declared.base, PropertyId::WIDTH, Length{70, LengthUnit::PIXELS});
        const auto anonymousSerial = app.append(*host, std::move(anonymous)).serial;
        const auto siblingSerial = sibling->serial;
        gran::AppDriver driver(app);
        driver.start();
        app.setEditMode(true);
        driver.click(*host, gran::platform::MouseButton::RIGHT);
        if (!treeHeader(app).content.checked) support::clickTabHeader(driver, treeHeader(app));
        selectNode(app, driver, anonymousSerial);
        auto* computed = app.find("layout-computed-style");
        TEST_ASSERT(computed && hasStyleRow(*computed, "width: 70px") && !app.find("layout-attribute-name"));
        selectNode(app, driver, siblingSerial);
        computed = app.find("layout-computed-style");
        TEST_ASSERT(computed && hasStyleRow(*computed, "width: 90px") && app.find("layout-attribute-name"));
    }
}

namespace suites
{
    void registerLayoutInspectionTreeTests(test::TestRunner& runner)
    {
        runner.add("layout: inspection tree selection", testLayoutInspectionTree);
    }
}
