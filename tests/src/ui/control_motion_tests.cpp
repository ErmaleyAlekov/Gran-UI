#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/animation/animator.hpp"
#include "gran/a11y/access_tree.hpp"
#include "gran/app/application.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/markup/theme.hpp"
#include "gran/render/internal/scene_internal.hpp"
#include "gran/rhi/null/null_backend.hpp"

namespace
{
    void switchMotion()
    {
        gran::ui::Node node;
        node.kind = gran::ui::ElementKind::SWITCH;
        gran::ui::setChecked(node, true);
        gran::animation::Animator animator;
        const auto& kinds = gran::markup::defaultTheme().kinds;
        gran::ui::resolveStyles(node, {}, kinds, &animator);
        TEST_ASSERT(node.controlPosition == 1 && !animator.tick());
        gran::ui::setChecked(node, false);
        gran::ui::resolveStyles(node, {}, kinds, &animator);
        animator.setTime(0.075);
        TEST_ASSERT(animator.tick());
        TEST_ASSERT_NEAR(node.controlPosition, 0.5f, 0.001f);
        gran::ui::setChecked(node, true);
        gran::ui::resolveStyles(node, {}, kinds, &animator);
        TEST_ASSERT_NEAR(node.controlPosition, 0.5f, 0.001f);
        animator.setTime(0.15);
        TEST_ASSERT(animator.tick());
        TEST_ASSERT_NEAR(node.controlPosition, 0.75f, 0.001f);
        animator.setTime(1.0);
        TEST_ASSERT(!animator.tick() && node.controlPosition == 1);
    }

    void indicatorFrames()
    {
        gran::Application app;
        app.loadString(R"(<Window><Resources><Variable name="working" type="boolean" value="true"/></Resources>
            <Stack id="group"><ProgressBar id="bar" indeterminate="{$working}" value="25"/>
            <BusyIndicator id="busy" accessibleName="Loading"/></Stack></Window>)");
        auto& bar = *app.find("bar");
        auto& busy = *app.find("busy");
        auto& group = *app.find("group");
        gran::animation::Animator animator;
        animator.styleCreated(bar, bar.computed);
        animator.styleCreated(busy, busy.computed);
        TEST_ASSERT(animator.tick() && gran::a11y::patternsOf(bar) == 0 && gran::a11y::patternsOf(busy) == 0);
        group.visible = false;
        TEST_ASSERT(!animator.tick());
        group.visible = true;
        animator.setTime(0.3);
        TEST_ASSERT(animator.tick());
        TEST_ASSERT_NEAR(busy.controlPosition, 0.75f, 0.001f);
        TEST_ASSERT_NEAR(bar.controlPosition, 0.75f, 0.001f);
        app.setVariableBoolean("working", false);
        app.refreshBindings();
        animator.styleChanged(bar, bar.computed, bar.computed);
        TEST_ASSERT(bar.content.value == 25 && gran::a11y::patternsOf(bar) == gran::a11y::PATTERN_RANGE);
        TEST_ASSERT(bar.controlPosition < 0.0f);
        animator.forget(busy);
        TEST_ASSERT(!animator.tick());
    }

    void removeRunningIndicator()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran::Application app(options);
        app.loadString("<Window><Stack><GroupBox id='job'><BusyIndicator id='busy'/></GroupBox></Stack></Window>");
        gran::AppDriver driver(app);
        driver.start();
        driver.step();
        TEST_ASSERT(app.find("busy")->controlPosition >= 0.0f);
        app.remove(*app.find("job"));
        TEST_ASSERT(driver.settle(8) < 8);
        TEST_ASSERT(!app.find("busy"));
    }

    void indicatorGeometry()
    {
        using namespace gran;
        rhi::NullBackend backend;
        text::FontLibrary fonts;
        render::TextEngine textEngine(fonts);
        text::GlyphAtlas atlas;
        render::GradientRamps ramps;
        render::ImageStore images(backend, {});
        render::SceneResources resources{textEngine, atlas, ramps, images};
        render::Scene scene;
        render::internal::SceneContext context{resources, scene, 1.0f, nullptr, {}};
        ui::Node node;
        node.kind = ui::ElementKind::PROGRESS_BAR;
        node.content.indeterminate = true;
        node.controlPosition = 0.1f;
        node.layout.frame = {0, 0, 100, 20};
        render::internal::paintControl(node, {}, context);
        TEST_ASSERT(scene.instances.size() == 1 && scene.instances[0].rect[0] == 0);
        TEST_ASSERT(scene.instances[0].rect[2] == 13);
        scene.instances.clear();
        node.kind = ui::ElementKind::BUSY_INDICATOR;
        render::internal::paintControl(node, {}, context);
        TEST_ASSERT(scene.instances.size() == 8);
        for (const auto& dot : scene.instances)
            TEST_ASSERT(dot.rect[0] >= 40 && dot.rect[1] >= 0 && dot.rect[0] + dot.rect[2] <= 60 && dot.rect[1] + dot.rect[3] <= 20);
    }
}

namespace suites
{
    void registerControlMotionTests(test::TestRunner& runner)
    {
        runner.add("switch: initial position and reversal", switchMotion);
        runner.add("progress: binding, patterns, hidden and removed indicators", indicatorFrames);
        runner.add("progress: clipped fill and busy ring", indicatorGeometry);
        runner.add("progress: removing an animating subtree returns to idle", removeRunningIndicator);
    }
}
