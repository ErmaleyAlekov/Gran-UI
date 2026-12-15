#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/internal/layout_panel.hpp"
#include "gran/ui/node.hpp"

namespace
{
    // Идентификаторы дерева действуют только внутри выбранного окна.
    // Tree identities only resolve within the selected window.
    void testFindInspectionNode()
    {
        using gran::app::panel::findInspectionNode;
        using namespace gran::ui;
        Node root;
        auto& anonymous = appendChild(root, std::make_unique<Node>());
        auto& named = appendChild(anonymous, std::make_unique<Node>());
        named.id = "reused";
        auto& tabHeader = appendChild(anonymous, std::make_unique<Node>());
        tabHeader.kind = ElementKind::TAB_HEADER;
        auto& inspector = appendChild(root, std::make_unique<Node>());
        inspector.layoutInspector = true;
        auto& nestedChild = appendChild(inspector, std::make_unique<Node>());
        Node separateRoot;
        auto& separateChild = appendChild(separateRoot, std::make_unique<Node>());
        const auto anonymousSerial = anonymous.serial;
        const auto namedSerial = named.serial;
        const auto tabHeaderSerial = tabHeader.serial;
        TEST_ASSERT(findInspectionNode(root, anonymousSerial) == &anonymous);
        TEST_ASSERT(findInspectionNode(root, tabHeaderSerial) == &tabHeader);
        TEST_ASSERT(findInspectionNode(root, inspector.serial) == nullptr);
        TEST_ASSERT(findInspectionNode(root, nestedChild.serial) == nullptr);
        TEST_ASSERT(findInspectionNode(root, separateChild.serial) == nullptr);
        root.children.erase(root.children.begin());
        auto& replacement = appendChild(root, std::make_unique<Node>());
        replacement.id = "reused";
        TEST_ASSERT(findInspectionNode(root, namedSerial) == nullptr);
        TEST_ASSERT(findInspectionNode(root, replacement.serial) == &replacement);
        TEST_ASSERT(findInspectionNode(root, anonymousSerial) == nullptr);
        TEST_ASSERT(findInspectionNode(root, tabHeaderSerial) == nullptr);
    }

    // В следующей группе доступны следующие строки и возврат на предыдущую.
    // The next group exposes further rows and a return to the previous group.
    void testInspectionSiblingPages()
    {
        using gran::app::panel::Element;
        using gran::app::panel::treePage;
        gran::ui::Node root;
        for (int i = 0; i < 34; ++i)
            gran::ui::appendChild(root, std::make_unique<gran::ui::Node>());
        const auto previous = "layout-tree-node-" + std::to_string(root.children[31]->serial) + '"';
        const auto next = "layout-tree-node-" + std::to_string(root.children[32]->serial) + '"';
        const auto last = "layout-tree-node-" + std::to_string(root.children[33]->serial) + '"';
        Element first("Tabs");
        treePage(first, root, root);
        std::string firstXml;
        first.serialize(firstXml);
        TEST_ASSERT(firstXml.find(next) != std::string::npos && firstXml.find(last) == std::string::npos);
        Element second("Tabs");
        treePage(second, root, *root.children[32]);
        std::string secondXml;
        second.serialize(secondXml);
        TEST_ASSERT(secondXml.find(previous) != std::string::npos && secondXml.find(last) != std::string::npos);
    }
}

namespace suites
{
    void registerLayoutInspectionNodeTests(test::TestRunner& runner)
    {
        runner.add("layout: inspection node finding", testFindInspectionNode);
        runner.add("layout: inspection sibling pages", testInspectionSiblingPages);
    }
}
