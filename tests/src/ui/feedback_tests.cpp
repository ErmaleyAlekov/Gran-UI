#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "support/layout_helpers.hpp"
#include "gran/a11y/access_tree.hpp"
#include "gran/app/application.hpp"

namespace
{
    constexpr char MARKUP[] = R"(<Window><GroupBox id="group" labeledBy="heading">
        <Text id="heading">Network</Text>
        <InfoBar id="notice"><Text id="message">Connected</Text></InfoBar>
    </GroupBox></Window>)";

    void layoutAndAccess()
    {
        auto doc = support::layoutMarkup(MARKUP, 400, 300);
        const auto& group = *gran::ui::findNode(*doc.root, "group");
        const auto& notice = *gran::ui::findNode(*doc.root, "notice");
        const auto& heading = *gran::ui::findNode(*doc.root, "heading");
        const auto info = gran::a11y::describe(group);

        TEST_ASSERT(group.kind == gran::ui::ElementKind::GROUP_BOX);
        TEST_ASSERT(info.role == gran::a11y::Role::GROUP && !info.decorative && info.name == "Network");
        TEST_ASSERT(notice.kind == gran::ui::ElementKind::INFO_BAR);
        TEST_ASSERT(gran::a11y::roleOf(notice) == gran::a11y::Role::STATUS_BAR);
        TEST_ASSERT(gran::a11y::accessibleName(notice) == "Connected");
        TEST_ASSERT(group.computed.padding.top == 12 && notice.computed.padding.left == 12);
        TEST_ASSERT(notice.layout.frame.y >= heading.layout.frame.y + heading.layout.frame.height);
    }

    void announcements()
    {
        auto doc = support::layoutMarkup(MARKUP, 400, 300);
        auto& notice = *gran::ui::findNode(*doc.root, "notice");
        auto& group = *gran::ui::findNode(*doc.root, "group");
        std::vector<gran::ui::Node*> changed;
        gran::ui::collectStatusChanges(*doc.root, changed);
        TEST_ASSERT(changed.size() == 1 && changed.front() == &notice);
        changed.clear();
        gran::ui::collectStatusChanges(*doc.root, changed);
        TEST_ASSERT(changed.empty());
        notice.children.front()->content.text = "Offline";
        gran::ui::collectStatusChanges(*doc.root, changed);
        TEST_ASSERT(changed.size() == 1 && notice.content.announced == "Offline");
        changed.clear();
        group.visible = false;
        gran::ui::collectStatusChanges(*doc.root, changed);
        TEST_ASSERT(changed.empty());
        group.visible = true;
        gran::ui::collectStatusChanges(*doc.root, changed);
        TEST_ASSERT(changed.size() == 1 && changed.front() == &notice);
    }

    void dynamicChildren()
    {
        gran::Application app;
        app.loadString("<Window><GroupBox id='group'/></Window>");
        auto& notice = app.appendMarkup(*app.find("group"), "<InfoBar id='bar'/>");
        app.appendMarkup(notice, "<Text>Saved</Text>");
        gran::Application second;
        second.loadString(app.saveMarkup());
        auto* restored = second.find("bar");
        TEST_ASSERT(restored && gran::ui::statusText(*restored) == "Saved");
    }

    void privateValues()
    {
        auto doc = support::layoutMarkup(R"(<Window><InfoBar id="bar">
            <Text>Sign in</Text><Input id="secret" password="true"/><WebView id="page"/>
            <ComboBox id="choice"/>
        </InfoBar></Window>)", 400, 300);
        auto& bar = *gran::ui::findNode(*doc.root, "bar");
        auto& choice = *gran::ui::findNode(*doc.root, "choice");
        choice.content.text = "First choice";
        std::vector<gran::ui::Node*> changed;
        gran::ui::collectStatusChanges(*doc.root, changed);
        TEST_ASSERT(changed.size() == 1 && bar.content.announced == "Sign in");
        changed.clear();
        gran::ui::findNode(*doc.root, "secret")->content.text = "private";
        gran::ui::findNode(*doc.root, "page")->content.text = "<html>private</html>";
        choice.content.text = "Second choice";
        gran::ui::collectStatusChanges(*doc.root, changed);
        TEST_ASSERT(changed.empty() && gran::a11y::accessibleName(bar) == "Sign in");
        bar.content.accessibleName = "Authentication";
        gran::ui::collectStatusChanges(*doc.root, changed);
        TEST_ASSERT(changed.size() == 1 && bar.content.announced == "Authentication");
        changed.clear();
        bar.content.accessibleName.clear();
        bar.content.labeledBy = "secret";
        gran::ui::collectStatusChanges(*doc.root, changed);
        TEST_ASSERT(changed.size() == 1 && bar.content.announced == "Sign in");
    }
}

namespace suites
{
    void registerFeedbackTests(test::TestRunner& runner)
    {
        runner.add("feedback: layout, theme and accessible names", layoutAndAccess);
        runner.add("feedback: show, update and show again", announcements);
        runner.add("feedback: append and restore children", dynamicChildren);
        runner.add("feedback: private values stay out of announcements", privateValues);
    }
}
