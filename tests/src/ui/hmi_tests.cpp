#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/a11y/access_tree.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/capi/internal/bridge.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/render/internal/scene_internal.hpp"
#include "gran/ui/gauge.hpp"

#include <algorithm>
#include <set>

#ifdef _WIN32
#include "gran/platform/win32/internal/uia_element.hpp"
#endif

namespace
{
    using namespace gran;

    AppOptions hmiOptions()
    {
        AppOptions options;
        options.headless = true;
        options.backend = rhi::BackendKind::NONE;
        return options;
    }

    // Граница принадлежит следующему диапазону, последнее значение включено.
    // A shared boundary belongs to the next range, and the maximum is included.
    void testHmiLiveBindings()
    {
        Application app(hmiOptions());
        app.loadString(u8R"(<Window width="480" height="300"><Resources>
            <Data name="metrics"><Item reading="-4"/></Data>
            <Variable name="pressure" type="number" value="20"/><Variable name="status" value="Ready"/>
            <Variable name="lamp" value="#218565"/>
            </Resources><Stack id="group">
            <Gauge id="linear" value="{$pressure}" unit="kPa"><GaugeRange from="0" to="25" color="#218565" label="Normal"/>
                <GaugeRange from="25" to="100" color="#bd4c43" label="High"/></Gauge>
            <Gauge id="radial" kind="radial" min="-10" max="10" value="{number(metrics/Item/@reading)}"/>
            <SignalIndicator id="signal" accessibleName="Pump" text="{$status}" accentColor="{$lamp}"/></Stack></Window>)");
        AppDriver driver(app);
        driver.start();
        auto& linear = *app.find("linear");
        auto& radial = *app.find("radial");
        auto& signal = *app.find("signal");
        TEST_ASSERT(!linear.content.gauge->radial && radial.content.gauge->radial && radial.content.value == -4);
        TEST_ASSERT(ui::gaugeReading(linear) == u8"20 kPa · Normal" && signal.content.announced == "Pump, Ready");
        app.setVariable("pressure", "25");
        app.setVariable("status", "Stopped");
        app.setVariable("lamp", "#bd4c43");
        app.model("metrics").set(0, "reading", "6");
        app.refreshBindings();
        driver.settle();
        TEST_ASSERT(ui::gaugeReading(linear) == u8"25 kPa · High" && radial.content.value == 6);
        TEST_ASSERT(a11y::roleOf(signal) == a11y::Role::STATUS_BAR && signal.content.announced == "Pump, Stopped");
        TEST_ASSERT(colorPackPremultiplied(signal.computed.accentColor) == colorPackPremultiplied(colorFromBytes(189, 76, 67, 255)));
        app.setVariable("pressure", "100");
        app.refreshBindings();
        TEST_ASSERT(ui::gaugeRange(linear) && ui::gaugeRange(linear)->label == "High");
    }

    // Проверки схемы и загрузчика предшествуют появлению новой шкалы.
    // Schema and loader validation run before publishing a new gauge.
    void testHmiSchema()
    {
        Application app(hmiOptions());
        TEST_ASSERT_THROWS(app.loadString("<Window><Gauge min='10' max='10'/></Window>"), MarkupException);
        TEST_ASSERT_THROWS(app.loadString("<Window><Gauge value='101'/></Window>"), MarkupException);
        TEST_ASSERT_THROWS(app.loadString("<Window><Gauge><GaugeRange from='20' to='20' color='#123456'/></Gauge></Window>"), MarkupException);
        TEST_ASSERT_THROWS(app.loadString("<Window><Gauge><GaugeRange from='90' to='110' color='#123456'/></Gauge></Window>"), MarkupException);
        TEST_ASSERT_THROWS(app.loadString("<Window><Gauge><GaugeRange from='10' to='40' color='#123456'/><GaugeRange from='30' to='50' color='#abcdef'/></Gauge></Window>"), MarkupException);
    }

    // Через C ABI записывается ограниченное значение и запрашивается новый кадр.
    // The C ABI clamps the value and requests a fresh frame.
    void testHmiCabi()
    {
        gran_app app(hmiOptions());
        TEST_ASSERT(gran_app_load(&app, "<Window><Gauge id='g' min='-10' max='70' value='5'/></Window>", 0) == GRAN_OK);
        AppDriver driver(app.application);
        driver.start();
        driver.settle();
        const auto frame = driver.nullStats()->frames;
        const gran_update update{"g", "value", "100"};
        TEST_ASSERT(gran_app_apply(&app, &update, 1) == GRAN_OK);
        TEST_ASSERT(driver.step() && driver.nullStats()->frames == frame + 1);
        for (const auto& entry : {gran_update{"g", "min", "-10"}, {"g", "max", "70"}, {"g", "value", "70"}})
        {
            char* number = nullptr;
            const auto status = gran_app_read(&app, entry.target, entry.property, &number);
            const std::unique_ptr<char, decltype(&gran_string_free)> owned(number, gran_string_free);
            TEST_ASSERT(status == GRAN_OK && owned && std::string(owned.get()) == entry.value);
        }
    }

    // Обе шкалы, маркер, лампа и текст попадают в сцену примера.
    // Both gauges, their marks, the lamp and their labels reach the sample scene.
    void testHmiScene()
    {
        Application app(hmiOptions());
        app.loadFile("samples/hmi.xml");
        AppDriver driver(app);
        driver.start();
        TEST_ASSERT(driver.nullStats() && driver.nullStats()->lastInstances > 30);
        rhi::NullBackend backend;
        text::FontLibrary fonts;
        render::TextEngine engine(fonts);
        text::GlyphAtlas atlas;
        render::GradientRamps ramps;
        render::ImageStore images(backend, {});
        render::SceneResources resources{engine, atlas, ramps, images};
        render::Scene scene;
        for (const auto* id : {"pressureGauge", "temperatureGauge", "pump"})
        {
            auto& node = *app.find(id);
            render::buildScene(node, {}, 1, resources, scene);
            TEST_ASSERT(std::any_of(scene.instances.begin(), scene.instances.end(), [](auto& item) { return item.kind == render::KIND_GLYPH; }));
            const auto* range = ui::gaugeRange(node);
            TEST_ASSERT(!node.content.gauge || range);
            const auto color = range ? range->color : node.computed.accentColor;
            TEST_ASSERT(std::any_of(scene.instances.begin(), scene.instances.end(), [color](auto& item) {
                return item.kind == render::KIND_RECT && item.fill == colorPackPremultiplied(color);
            }));
            if (range)
            {
                std::set<std::uint32_t> labelClips;
                for (const auto& item : scene.instances)
                    if (item.kind == render::KIND_GLYPH) labelClips.insert(item.clip);
                TEST_ASSERT(labelClips.size() == 3 && labelClips.count(0) == 0);
            }
        }
        auto& signal = *app.find("pump");
        signal.layout.frame.width = 100;
        signal.layout.frame.height = 100;
        signal.content.text = "First second third fourth";
        signal.computed.textWrap = static_cast<int>(style::TextWrap::WRAP);
        render::buildScene(signal, {}, 1, resources, scene);
        float minY = 100, maxY = 0;
        for (const auto& item : scene.instances)
            if (item.kind == render::KIND_GLYPH)
            {
                minY = std::min(minY, item.rect[1]);
                maxY = std::max(maxY, item.rect[1]);
            }
        TEST_ASSERT(maxY - minY > signal.computed.fontSize);
        signal.layout.frame.height = signal.computed.fontSize * 2;
        render::buildScene(signal, {}, 1, resources, scene);
        auto first = std::find_if(scene.instances.begin(), scene.instances.end(),
            [](const auto& item) { return item.kind == render::KIND_GLYPH; });
        TEST_ASSERT(first != scene.instances.end() && first->rect[1] >= render::internal::contentRect(signal).y);
        ui::Node gauge;
        gauge.kind = ui::ElementKind::GAUGE;
        gauge.content.value = 42;
        TEST_ASSERT(ui::gaugeReading(gauge) == "42");
    }

    // Сигнал объявляется отдельно от текста секции строки состояния.
    // The signal announces independently of its enclosing status section.
    void testStatusSignalAnnouncement()
    {
        ui::Node section;
        section.kind = ui::ElementKind::STATUS_SECTION;
        section.content.text = "Line 1";
        auto& signal = ui::appendChild(section, std::make_unique<ui::Node>());
        signal.kind = ui::ElementKind::SIGNAL_INDICATOR;
        signal.content.text = "Running";
        std::vector<ui::Node*> changed;
        ui::collectStatusChanges(section, changed);
        TEST_ASSERT(changed.size() == 1 && changed.front() == &signal);
        changed.clear();
        signal.content.text = "Stopped";
        ui::collectStatusChanges(section, changed);
        TEST_ASSERT(changed.size() == 1 && changed.front() == &signal);
        TEST_ASSERT(section.content.announced == "Line 1" && signal.content.announced == "Stopped");
    }

#ifdef _WIN32
    void testHmiNativeUia()
    {
        Application app(hmiOptions());
        app.loadString("<Window><Stack><Gauge id='g' min='-10' max='70' value='5'/><SignalIndicator id='signal' text='Ready'/></Stack></Window>");
        AppDriver driver(app);
        driver.start();
        auto host = std::make_shared<platform::win32::UiaHost>();
        host->tree = driver.window().state().accessTree;
        const auto release = [](auto* ptr) { ptr->Release(); };
        auto* element = platform::win32::elementFor(host, app.find("g"));
        const std::unique_ptr<platform::win32::UiaElement, decltype(release)> gauge(element, release);
        IUnknown* pattern = nullptr;
        const auto result = gauge->GetPatternProvider(UIA_RangeValuePatternId, &pattern);
        const std::unique_ptr<IUnknown, decltype(release)> range(pattern, release);
        BOOL readOnly = FALSE;
        double value = 0;
        TEST_ASSERT(result == S_OK && range && gauge->get_IsReadOnly(&readOnly) == S_OK && readOnly);
        TEST_ASSERT(gauge->get_Value(&value) == S_OK && value == 5);
        TEST_ASSERT(gauge->SetValue(20.0) == static_cast<HRESULT>(UIA_E_ELEMENTNOTENABLED));
        auto* signalElement = platform::win32::elementFor(host, app.find("signal"));
        const std::unique_ptr<platform::win32::UiaElement, decltype(release)> signal(signalElement, release);
        VARIANT live{};
        const auto liveResult = signal->GetPropertyValue(UIA_LiveSettingPropertyId, &live);
        const bool polite = live.vt == VT_I4 && live.lVal == Polite;
        VariantClear(&live);
        TEST_ASSERT(liveResult == S_OK && polite);
    }
#endif
}

namespace suites
{
    void registerHmiTests(test::TestRunner& runner)
    {
        runner.add("HMI: gauge ranges, live variables and model", testHmiLiveBindings);
        runner.add("HMI: schema and overlap validation", testHmiSchema);
        runner.add("HMI: C ABI clamps and paints", testHmiCabi);
        runner.add("HMI: sample renders scales and signal", testHmiScene);
        runner.add("HMI: status section does not repeat its signal", testStatusSignalAnnouncement);
#ifdef _WIN32
        runner.add("HMI: native RangeValue and polite live setting", testHmiNativeUia);
#endif
    }
}
