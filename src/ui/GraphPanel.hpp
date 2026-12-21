#pragma once

#include <cstddef>

#include <wx/panel.h>

#include "algorithms/Connectivity.hpp"
#include "algorithms/GraphResults.hpp"
#include "app/NetworkData.hpp"
#include "lab2_files/DynamicArray.hpp"

namespace w_graphs {

class GraphPanel final : public wxPanel {
public:
    explicit GraphPanel(wxWindow* parent);

    // Вызывающий код хранит граф, пока панель его показывает.
    void SetGraph(const NetworkGraph& graph);
    void SetHighlights(const ConnectivityResult* connectivity, const SpanningForestResult* forest,
                       std::size_t vertexSteps, std::size_t edgeSteps);

private:
    struct DrawnEdge {
        EdgeId id{};
        VertexId first{};
        VertexId second{};
        double offset{};
    };

    void OnPaint(wxPaintEvent& event);
    DynamicArray<wxPoint> LayoutVertices() const;
    void DrawEdges(wxDC& dc, const DynamicArray<wxPoint>& points, bool highlighted) const;

    const NetworkGraph* graph_ = nullptr;
    DynamicArray<DrawnEdge> edges_;
    DynamicArray<bool> selectedEdges_;
    DynamicArray<std::size_t> components_;
};

} // namespace w_graphs
