#include <string>

namespace sfg_rerun_bridge_core
{
    class IVisualizerManagerObserver
    {

    public:
        virtual ~IVisualizerManagerObserver() = default;

        virtual void add_visualizer_callback(const std::string &identifier) = 0;
        virtual void remove_visualizer_callback(const std::string &identifier) = 0;

    protected:
        IVisualizerManagerObserver() = default;
        IVisualizerManagerObserver(const IVisualizerManagerObserver &) = default;
        IVisualizerManagerObserver &operator=(const IVisualizerManagerObserver &) = default;
        IVisualizerManagerObserver(IVisualizerManagerObserver &&) = default;
        IVisualizerManagerObserver &operator=(IVisualizerManagerObserver &&) = default;
    };
}