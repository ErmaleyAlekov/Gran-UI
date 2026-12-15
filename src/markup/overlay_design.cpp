#include "gran/markup/internal/overlay.hpp"
#include "gran/markup/theme.hpp"
#include "gran/core/i18n.hpp"
#include "gran/a11y/access_tree.hpp"
#include "gran/style/value_parsers.hpp"
#include "gran/ui/style_pass.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>

namespace gran::markup::internal
{
    // Идентификатор живого узла помогает найти экземпляр шаблона.
    // The live node ID helps identify a template instance.
    std::string designTarget(const ui::Node& node)
    {
        const auto& tag = node.domElement->getName();
        return node.id.empty() ? tag : tag + "#" + node.id;
    }

    namespace
    {
        struct Limits
        {
            float size = 0;
            float contrast = 0;
            bool name = false;
            float opacity = 1;
            DesignBackdrop backdrop;
        };

        // У близких значений показываем достаточно цифр, чтобы нарушение было видно.
        // Keep enough significant digits to distinguish a ratio just below the minimum.
        std::string contrastMessage(const ui::Node& node, double ratio, double minimum)
        {
            std::ostringstream actual, required;
            actual.imbue(std::locale::classic());
            required.imbue(std::locale::classic());
            for (int digits = 6; digits <= std::numeric_limits<double>::max_digits10; ++digits)
            {
                actual.str({});
                required.str({});
                actual << std::setprecision(digits) << ratio;
                required << std::setprecision(digits) << minimum;
                if (actual.str() != required.str()) break;
            }
            return i18n::format(i18n::Message::DESIGN_CONTRAST, {designTarget(node), actual.str(), required.str()});
        }

        // Явное значение заменяет предел области у родителя.
        // An explicit value replaces the limit inherited from the parent region.
        void readLimits(const beresta::Element& el, Limits& limits)
        {
            if (const auto* size = findAttribute(el, "minTargetSize")) limits.size = style::parseNumber(*size);
            if (const auto* ratio = findAttribute(el, "minTextContrast")) limits.contrast = style::parseNumber(*ratio);
            if (const auto* name = findAttribute(el, "requireAccessibleName")) limits.name = style::parseBoolean(*name);
        }

        // Передаём потомкам вычисленный фон и авторские пределы области.
        // Pass the resolved backdrop and the author's regional limits to descendants.
        void inspect(ui::Node& node, Limits limits)
        {
            if (!node.visible) return;
            if (node.domElement) readLimits(*node.domElement, limits);
            limits.opacity *= node.computed.opacity;
            designBackdrop(node.computed.background, limits.opacity, limits.backdrop);
            if (node.domElement && a11y::isFocusable(node))
            {
                if (limits.name && a11y::accessibleName(node).empty())
                    throwElementError(*node.domElement, i18n::format(i18n::Message::DESIGN_NAME, {designTarget(node)}));
            }
            if (limits.contrast > 1 && node.domElement
                && (!node.content.text.empty() || !node.content.placeholder.empty() || ui::isTextField(node)))
            {
                const double ratio = designContrast(node.computed.color, limits.opacity, limits.backdrop);
                if (ratio < limits.contrast)
                    throwElementError(*node.domElement, contrastMessage(node, ratio, limits.contrast));
            }
            for (auto& child : node.children) inspect(*child, limits);
        }
    }

    // Проверка использует тот же каскад, что и обычная отрисовка окна.
    // Validation uses the same cascade as normal window rendering.
    void checkOverlayDesign(UiDocument& document)
    {
        Limits limits;
        readLimits(*document.dom->getRoot(), limits);
        TargetTransforms transforms;
        inspectDesignStates(document, [&](ui::Node& root, bool collectTransforms)
        {
            const auto& theme = defaultTheme();
            auto style = windowStyle(theme, document.window);
            auto local = limits;
            designBackdrop(style.background, 1, local.backdrop);
            ui::markDirty(root, ui::DIRTY_STYLE);
            ui::resolveStyles(root, style, theme.kinds, nullptr);
            if (collectTransforms) recordTargetTransform(root, transforms);
            inspect(root, local);
        });
        if (!transforms.empty()) checkTargetSizes(*document.root, limits.size, transforms);
    }
}
