#pragma once

#include "gran/data/list_source.hpp"
#include "gran/ui/node.hpp"
#include "gran/ui/chart.hpp"

namespace gran::binding
{
    class ChartBinding final : public data::ListObserver
    {
    public:
        ChartBinding(ui::Node& node, data::ListSource& source);
        ~ChartBinding() override;
        void inserted(std::size_t index, std::size_t count) override;
        void removed(std::size_t index, std::size_t count) override;
        void changed(std::size_t index) override;
        void changedRange(std::size_t index, std::size_t count) override;
        void moved(std::size_t, std::size_t, std::size_t) override;
        void reordered(const std::vector<std::size_t>&) override;
        ui::Node& container() const noexcept { return _node; }

    private:
        void invalidate();
        ui::ChartRow row(std::size_t index) const;
        void refresh();
        ui::Node& _node;
        data::ListSource& _source;
    };
}
