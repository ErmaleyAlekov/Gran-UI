#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/a11y/access_tree.hpp"
#include "gran/app/application.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/input/input_router.hpp"
#include "gran/render/scene_builder.hpp"
#include "gran/rhi/null/null_backend.hpp"

namespace
{
    struct LayerWindow
    {
        static gran::AppOptions options()
        {
            gran::AppOptions result;
            result.headless = true;
            result.backend = gran::rhi::BackendKind::NONE;
            return result;
        }
        gran::Application app{options()};
        gran::AppDriver driver{app};

        LayerWindow()
        {
            app.loadString(R"(<Window width="200" height="160"><Stack>
                <Box id="parent"><Popup id="red" width="40" height="40" background="#ff0000"/></Box>
                <Popup id="blue" width="40" height="40" background="#0000ff"/>
            </Stack></Window>)");
            driver.start();
            app.showPopupAt(*app.find("blue"), {20, 20});
            app.showPopupAt(*app.find("red"), {20, 20});
            driver.settle();
        }
    };

    std::uint32_t topFill(const gran::a11y::AccessTree& tree)
    {
        using namespace gran;
        rhi::NullBackend backend;
        text::FontLibrary fonts;
        render::TextEngine textEngine(fonts);
        text::GlyphAtlas atlas;
        render::GradientRamps ramps;
        render::ImageStore images(backend, {});
        render::SceneResources resources{textEngine, atlas, ramps, images};
        if (tree.router)
            resources.openLayers = &tree.router->openLayers();
        render::Scene scene;
        render::buildScene(*tree.root, {}, 1, resources, scene);
        TEST_ASSERT(!scene.instances.empty());
        return scene.instances.back().fill;
    }

    void layerOrder()
    {
        LayerWindow fixture;
        auto& tree = *fixture.driver.window().state().accessTree;
        auto& red = *fixture.app.find("red");
        auto& blue = *fixture.app.find("blue");
        const gran::Vec2 point{red.layout.frame.x + 5, red.layout.frame.y + 5};
        TEST_ASSERT(gran::a11y::nodeAt(tree, point) == &red);
        TEST_ASSERT(topFill(tree) == gran::colorPackPremultiplied({1, 0, 0, 1}));
        gran::a11y::AccessTree standalone;
        standalone.root = tree.root;
        TEST_ASSERT(gran::a11y::nodeAt(standalone, point) == &blue);
        TEST_ASSERT(topFill(standalone) == gran::colorPackPremultiplied({0, 0, 1, 1}));
        fixture.app.showPopupAt(blue, {20, 20});
        fixture.driver.settle();
        TEST_ASSERT(tree.router->openLayers().size() == 2);
        TEST_ASSERT(gran::a11y::nodeAt(tree, point) == &blue);
        TEST_ASSERT(topFill(tree) == gran::colorPackPremultiplied({0, 0, 1, 1}));
        fixture.app.hidePopup(blue);
        fixture.driver.settle();
        TEST_ASSERT(gran::a11y::nodeAt(tree, point) == &red);
    }

    void hiddenAndRemoved()
    {
        LayerWindow fixture;
        auto& tree = *fixture.driver.window().state().accessTree;
        auto* red = fixture.app.find("red");
        auto* blue = fixture.app.find("blue");
        const gran::Vec2 point{red->layout.frame.x + 5, red->layout.frame.y + 5};
        red->parent->visible = false;
        TEST_ASSERT(gran::a11y::nodeAt(tree, point) == blue);
        TEST_ASSERT(topFill(tree) == gran::colorPackPremultiplied({0, 0, 1, 1}));
        fixture.app.remove(*red->parent);
        fixture.driver.settle();
        TEST_ASSERT(tree.router->openLayers().size() == 1);
        TEST_ASSERT(gran::a11y::nodeAt(tree, point) == blue);
    }

    void boundVisibility()
    {
        gran::Application app{LayerWindow::options()};
        app.loadString(R"(<Window><Resources><Variable name="show" type="boolean" value="false"/></Resources>
            <Stack><Popup id="bound" visible="{$show}" width="48" height="48" background="#ff0000"/>
            <Popup id="manual" width="48" height="48" background="#0000ff"/></Stack></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        app.setVariableBoolean("show", true);
        app.refreshBindings();
        driver.settle();
        auto& tree = *driver.window().state().accessTree;
        auto* bound = app.find("bound");
        const gran::Vec2 point{bound->layout.frame.x + 8, bound->layout.frame.y + 8};
        app.showPopupAt(*app.find("manual"), {0, 0});
        app.showPopupAt(*bound, {0, 0});
        driver.settle();
        TEST_ASSERT(gran::a11y::nodeAt(tree, point) == bound);
        app.setVariableBoolean("show", false);
        app.refreshBindings();
        driver.settle();
        TEST_ASSERT(tree.router->openLayers().size() == 1);
        app.setVariableBoolean("show", true);
        app.refreshBindings();
        driver.settle();
        const auto& reopened = tree.router->openLayers();
        TEST_ASSERT(reopened.size() == 2 && reopened.front().node == bound);
        TEST_ASSERT(reopened.front().fromVisibility && reopened.front().returnFocus == nullptr);
        TEST_ASSERT(gran::a11y::nodeAt(tree, point) == app.find("manual"));
        TEST_ASSERT(topFill(tree) == gran::colorPackPremultiplied({0, 0, 1, 1}));
    }
}

namespace suites
{
    void registerLayerOrderTests(test::TestRunner& runner)
    {
        runner.add("layers: reopening agrees with painting and accessible hit testing", layerOrder);
        runner.add("layers: hidden ancestors and removal", hiddenAndRemoved);
        runner.add("layers: bound visibility below explicitly opened layers", boundVisibility);
    }
}
