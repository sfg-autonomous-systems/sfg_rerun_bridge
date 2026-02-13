#include <string>

namespace sfg_rerun_bridge_core
{
    class IVisualizerManagerObserver
    {
    public:
        virtual ~IVisualizerManagerObserver() = default;
        IVisualizerManagerObserver(const IVisualizerManagerObserver &) = delete;
        IVisualizerManagerObserver &operator=(const IVisualizerManagerObserver &) = delete;
        IVisualizerManagerObserver(IVisualizerManagerObserver &&) = delete;
        IVisualizerManagerObserver &operator=(IVisualizerManagerObserver &&) = delete;

        virtual void add_visualizer_callback(const std::string &identifier) = 0;
        virtual void remove_visualizer_callback(const std::string &identifier) = 0;

    protected:
        IVisualizerManagerObserver() = default;
    };
}