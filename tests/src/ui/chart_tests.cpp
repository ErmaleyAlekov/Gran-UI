#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/a11y/access_tree.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/render/internal/scene_internal.hpp"
#include "gran/ui/chart_geometry.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
    using namespace gran;

    // У графиков хранилища и представления одинаковые уведомления после правки.
    // Charts on a storage and a view get the same post-change notifications.
    void testChartBinding()
    {
        AppOptions options;
        options.headless = true;
        options.backend = rhi::BackendKind::NONE;
        Application app(options);
        app.loadString(u8R"(<Window><Resources><Data name="sales"><Item label="Май" price="4"/><Item label="Июнь" price="9"/></Data>
            <SortFilter name="ordered" source="sales" sort="price:number desc"/></Resources><Stack>
            <Chart id="source" items="sales" labelField="label" accessibleName="Продажи"><ChartSeries field="price"/></Chart>
            <Chart id="view" items="ordered" labelField="label"><ChartSeries field="price"/></Chart></Stack></Window>)");
        AppDriver driver(app);
        driver.start();
        auto& source = *app.find("source");
        auto& view = *app.find("view");
        auto snapshot = source.content.chart;
        TEST_ASSERT(a11y::roleOf(source) == a11y::Role::IMAGE && a11y::describe(source).name == u8"Продажи");
        TEST_ASSERT(snapshot->rows[0].label == u8"Май" && view.content.chart->rows[0].label == u8"Июнь");
        const auto frames = driver.nullStats()->frames;
        auto& sales = app.model("sales");
        sales.set(0, "price", "12");
        driver.settle();
        TEST_ASSERT(driver.nullStats()->frames > frames && view.content.chart->rows[0].label == u8"Май");
        sales.append({{"label", "July"}, {"price", "15"}});
        TEST_ASSERT(snapshot->rows.size() == 3 && view.content.chart->rows[0].label == "July");
        app.remove(source);
        sales.remove(0);
        TEST_ASSERT(snapshot->rows.size() == 3 && view.content.chart->rows.size() == 2);
    }

    // Числовая ось использует расстояния между X, а пропуск разрывает линию и заливку.
    // The numeric axis uses X distances, and missing values break the line and fill.
    void testChartNumericGaps()
    {
        ui::Node node;
        node.kind = ui::ElementKind::CHART;
        node.layout.frame = {0, 0, 350, 180};
        node.content.chart = std::make_shared<ui::ChartState>();
        auto& data = *node.content.chart;
        data.legend = false;
        data.xField = "time";
        data.series = {{"price", "Price", {1, 0, 0, 1}}};
        data.rows = {{"First", 0, {3}}, {"Second", 1, {4}}, {"Missing", 2, {std::numeric_limits<double>::quiet_NaN()}}, {"Last", 4, {5}}};
        std::vector<Vec2> dots;
        unsigned segments = 0;
        for (const auto& mark : ui::chartPlot(node).marks)
        {
            if (mark.kind == ui::ChartMark::DOT) dots.push_back(mark.end);
            if (mark.kind == ui::ChartMark::LINE && mark.series != ui::internal::AXIS) ++segments;
        }
        TEST_ASSERT(segments == 1 && dots.size() == 3);
        TEST_ASSERT_NEAR(dots[2].x - dots[1].x, 3 * (dots[1].x - dots[0].x), 0.01);
        TEST_ASSERT(ui::chartTooltip(node, dots[1]).find("Second") != std::string::npos);
        TEST_ASSERT(ui::chartTooltip(node, {-100, -100}).empty());
        data.kind = ui::ChartKind::AREA;
        data.plot.reset();
        const auto& plot = ui::chartPlot(node);
        const auto fills = std::count_if(plot.marks.begin(), plot.marks.end(), [](const auto& mark) { return mark.shape != nullptr; });
        TEST_ASSERT(fills == 1);
    }

    void testChartSparseTicks()
    {
        ui::Node node;
        node.kind = ui::ElementKind::CHART;
        node.layout.frame = {0, 0, 300, 20};
        node.computed.fontSize = 16;
        node.content.chart = std::make_shared<ui::ChartState>();
        auto& data = *node.content.chart;
        data.legend = false;
        data.xField = "time";
        const auto missing = std::numeric_limits<double>::quiet_NaN();
        data.series = {{"value", "Series", {1, 0, 0, 1}}};
        data.rows = {{"First", missing, {3}}, {"Second", missing, {4}}};
        TEST_ASSERT(ui::chartPlot(node).labels.size() == 1);
        data.rows[0].x = 0;
        data.rows[1].x = 1;
        data.plot.reset();
        const auto& labels = ui::chartPlot(node).labels;
        TEST_ASSERT(labels.size() == 3);
    }

    void testChartDecimalInput()
    {
        Application app;
        app.loadString(R"(<Window><Resources><Data name="values">
          <Item num=" +1.25e2 "/><Item num="4.9406564584124654e-324"/><Item num="1e-999"/>
          <Item num="0x1p+2"/><Item num="1e999"/><Item num="0e-999"/><Item num="1,5"/>
          </Data></Resources><Chart id="chart" items="values"><ChartSeries field="num"/></Chart></Window>)");
        const auto& rows = app.find("chart")->content.chart->rows;
        TEST_ASSERT(rows.size() == 7 && rows[0].values[0] == 125);
        TEST_ASSERT(rows[1].values[0] == std::numeric_limits<double>::denorm_min());
        TEST_ASSERT(std::isnan(rows[2].values[0]) && std::isnan(rows[3].values[0]) && std::isnan(rows[4].values[0]));
        TEST_ASSERT(rows[5].values[0] == 0 && std::isnan(rows[6].values[0]));
    }

    // Положительные и отрицательные ряды используют отдельные основания столбцов.
    // Positive and negative series use separate stacking baselines.
    void testChartBarsAndPie()
    {
        ui::Node node;
        node.kind = ui::ElementKind::CHART;
        node.layout.frame = {0, 0, 300, 180};
        node.content.chart = std::make_shared<ui::ChartState>();
        auto& data = *node.content.chart;
        data.kind = ui::ChartKind::BAR;
        data.legend = false;
        data.stacked = true;
        data.series = {{"a", "A", {}}, {"b", "B", {}}, {"c", "C", {}}, {"d", "D", {}}};
        data.rows = {{"One", 0, {4, -3, 2, -2}}};
        std::vector<Rect> bars;
        for (const auto& mark : ui::chartPlot(node).marks)
            if (mark.kind == ui::ChartMark::BOX) bars.push_back(mark.box);
        TEST_ASSERT(bars.size() == 4);
        TEST_ASSERT_NEAR(bars[0].y + bars[0].height, bars[1].y);
        TEST_ASSERT_NEAR(bars[2].y + bars[2].height, bars[0].y);
        TEST_ASSERT_NEAR(bars[1].y + bars[1].height, bars[3].y);
        data.kind = ui::ChartKind::PIE;
        data.series.resize(1);
        data.rows = {{"Valid", 0, {5}}, {"Zero", 0, {0}}, {"Negative", 0, {-2}},
            {"Bad", 0, {std::numeric_limits<double>::quiet_NaN()}}};
        data.plot.reset();
        const auto& pie = ui::chartPlot(node);
        TEST_ASSERT(pie.marks.size() == 1 && pie.marks.front().kind == ui::ChartMark::SECTOR);
        TEST_ASSERT_NEAR(pie.marks.front().sweep, 6.283185307179586);
        TEST_ASSERT(ui::chartTooltip(node, pie.marks.front().end).find("Valid") != std::string::npos);
        data.rows = {{"Largest", 0, {7}}, {"Second", 0, {1}}, {"Third", 0, {1}}, {"Fourth", 0, {1}}};
        data.plot.reset();
        const auto center = ui::chartPlot(node).marks.front().end;
        TEST_ASSERT(ui::chartTooltip(node, {center.x - 17.32f, center.y - 10}).find("Third") != std::string::npos);
    }

    // Широкая заливка остаётся в сцене при размере растра свыше предела атласа.
    // A wide area remains in the scene when its natural raster exceeds the atlas limit.
    void testWideChartFill()
    {
        rhi::NullBackend backend;
        text::FontLibrary fonts;
        render::TextEngine engine(fonts);
        text::GlyphAtlas atlas;
        render::GradientRamps ramps;
        render::ImageStore images(backend, {});
        render::SceneResources resources{engine, atlas, ramps, images};
        render::Scene scene;
        ui::Node node;
        node.kind = ui::ElementKind::CHART;
        node.layout.frame = {0, 0, 2800, 110};
        node.content.chart = std::make_shared<ui::ChartState>();
        auto& data = *node.content.chart;
        data.kind = ui::ChartKind::AREA;
        data.legend = false;
        data.xField = "x";
        data.series = {{"value", "Series", {1, 0, 0, 1}}};
        data.rows = {{"First", 0, {2}}, {"Last", 1, {5}}};
        render::buildScene(node, {}, 1, resources, scene);
        const auto redFill = colorPackPremultiplied(Color{1, 0, 0, 0.32f});
        TEST_ASSERT(std::any_of(scene.instances.begin(), scene.instances.end(), [redFill](const auto& instance) {
            return instance.kind == render::KIND_GLYPH && instance.fill == redFill && instance.rect[2] > 2048;
        }));
    }

    // Схема отклоняет неполное описание, а пример проходит обычный цикл кадра.
    // The schema rejects incomplete declarations and the sample goes through the normal frame loop.
    void testChartSampleAndSchema()
    {
        AppOptions options;
        options.headless = true;
        options.backend = rhi::BackendKind::NONE;
        Application app(options);
        TEST_ASSERT_THROWS(app.loadString("<Window><Chart items='model'/></Window>"), MarkupException);
        TEST_ASSERT_THROWS(app.loadString("<Window><Chart items='model' kind='pie'><ChartSeries field='a'/><ChartSeries field='b'/></Chart></Window>"), MarkupException);
        app.loadFile("samples/charts.xml");
        AppDriver driver(app);
        driver.start();
        TEST_ASSERT(driver.nullStats() && driver.nullStats()->lastInstances > 40);
        const auto& line = ui::chartPlot(*app.find("outputTrend"));
        const auto& bars = ui::chartPlot(*app.find("outputChange"));
        const auto& area = ui::chartPlot(*app.find("outputArea"));
        const auto& pie = ui::chartPlot(*app.find("productionMix"));
        TEST_ASSERT(std::count_if(line.marks.begin(), line.marks.end(), [](const auto& mark) { return mark.kind == ui::ChartMark::DOT; }) == 10);
        TEST_ASSERT(std::count_if(bars.marks.begin(), bars.marks.end(), [](const auto& mark) {
            return mark.kind == ui::ChartMark::BOX && mark.series != ui::internal::AXIS;
        }) == 10);
        TEST_ASSERT(std::any_of(area.marks.begin(), area.marks.end(), [](const auto& mark) { return mark.kind == ui::ChartMark::FILL; }));
        TEST_ASSERT(std::count_if(pie.marks.begin(), pie.marks.end(), [](const auto& mark) { return mark.kind == ui::ChartMark::SECTOR; }) == 4);
    }
}

namespace suites
{
    void registerChartTests(test::TestRunner& runner)
    {
        runner.add("chart: binds model and sorted view until removal", testChartBinding);
        runner.add("chart: numeric X, gaps and point tooltip", testChartNumericGaps);
        runner.add("chart: compact Y and missing numeric X avoid misleading labels", testChartSparseTicks);
        runner.add("chart: decimal parsing preserves subnormals and rejects unsupported forms", testChartDecimalInput);
        runner.add("chart: signed stacking and valid pie sectors", testChartBarsAndPie);
        runner.add("chart: wide area emits a fill instance", testWideChartFill);
        runner.add("chart: schema and dashboard frame", testChartSampleAndSchema);
    }
}
