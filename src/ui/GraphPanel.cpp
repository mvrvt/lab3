#include "GraphPanel.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include <wx/dcbuffer.h>
#include <wx/settings.h>

namespace w_graphs {

GraphPanel::GraphPanel(wxWindow* parent) : wxPanel(parent) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    Bind(wxEVT_PAINT, &GraphPanel::OnPaint, this);
    Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
        Refresh();
        event.Skip();
    });
}

void GraphPanel::SetGraph(const NetworkGraph& graph) {
    DynamicArray<DrawnEdge> edges(graph.GetEdgeCount());
    for (EdgeId id = 0; id < edges.GetCount(); ++id) {
        const auto& [first, second, weight] = graph.GetEdge(id);
        edges[id] = {id, std::min(first, second), std::max(first, second), 0.0};
    }
    if (edges.GetCount() > 1) {
        std::sort(edges.begin(), edges.end(), [](const DrawnEdge& a, const DrawnEdge& b) {
            if (a.first != b.first) {
                return a.first < b.first;
            }
            if (a.second != b.second) {
                return a.second < b.second;
            }
            return a.id < b.id;
        });
    }

    for (std::size_t start = 0; start < edges.GetCount();) {
        std::size_t end = start + 1;
        while (end < edges.GetCount() && edges[end].first == edges[start].first &&
               edges[end].second == edges[start].second) {
            ++end;
        }
        const double middle = static_cast<double>(end - start - 1) / 2.0;
        for (std::size_t i = start; i < end; ++i) {
            edges[i].offset = static_cast<double>(i - start) - middle;
        }
        start = end;
    }

    graph_ = &graph;
    edges_ = std::move(edges);
    selectedEdges_.Clear();
    components_.Clear();
    Refresh();
}

void GraphPanel::SetHighlights(const ConnectivityResult* connectivity,
                               const SpanningForestResult* forest,
                               std::size_t vertexSteps, std::size_t edgeSteps) {
    if (graph_ == nullptr) {
        return;
    }

    const std::size_t vertexCount = graph_->GetVertexCount();
    DynamicArray<std::size_t> components(vertexCount, vertexCount);
    DynamicArray<bool> selectedEdges(graph_->GetEdgeCount(), false);
    if (connectivity != nullptr) {
        const auto steps = std::min(vertexSteps, connectivity->visitOrder.GetCount());
        for (std::size_t i = 0; i < steps; ++i) {
            const VertexId id = connectivity->visitOrder[i];
            components[id] = connectivity->componentByVertex[id];
        }
    }
    if (forest != nullptr) {
        const auto steps = std::min(edgeSteps, forest->selectedEdgeIds.GetCount());
        for (std::size_t i = 0; i < steps; ++i) {
            selectedEdges[forest->selectedEdgeIds[i]] = true;
        }
    }
    components_ = std::move(components);
    selectedEdges_ = std::move(selectedEdges);
    Refresh();
}

DynamicArray<wxPoint> GraphPanel::LayoutVertices() const {
    const std::size_t count = graph_->GetVertexCount();
    DynamicArray<wxPoint> points(count);
    const auto& first = graph_->GetVertex(0);
    int minX = first.x;
    int maxX = first.x;
    int minY = first.y;
    int maxY = first.y;
    for (VertexId id = 1; id < count; ++id) {
        const auto& vertex = graph_->GetVertex(id);
        minX = std::min(minX, vertex.x);
        maxX = std::max(maxX, vertex.x);
        minY = std::min(minY, vertex.y);
        maxY = std::max(maxY, vertex.y);
    }

    const wxSize size = GetClientSize();
    const int margin = FromDIP(36);
    const double width = std::max(0, size.x - 2 * margin);
    const double height = std::max(0, size.y - 2 * margin);
    const double spanX = static_cast<double>(maxX) - minX;
    const double spanY = static_cast<double>(maxY) - minY;
    const double scale = std::min(width / std::max(1.0, spanX), height / std::max(1.0, spanY));
    for (VertexId id = 0; id < count; ++id) {
        const auto& vertex = graph_->GetVertex(id);
        const double x = static_cast<double>(vertex.x) - minX - spanX / 2.0;
        const double y = static_cast<double>(vertex.y) - minY - spanY / 2.0;
        points[id] = {
            static_cast<int>(std::lround(size.x / 2.0 + x * scale)),
            static_cast<int>(std::lround(size.y / 2.0 + y * scale))
        };
    }
    if (count < 2) {
        return points;
    }

    // Если корпуса попали в один пиксель, меняем только раскладку схемы.
    auto sortedPoints = points;
    std::sort(sortedPoints.begin(), sortedPoints.end(), [](const wxPoint& a, const wxPoint& b) {
        return a.x != b.x ? a.x < b.x : a.y < b.y;
    });
    if (std::adjacent_find(sortedPoints.begin(), sortedPoints.end()) == sortedPoints.end()) {
        return points;
    }

    const double radius = std::min(width, height) / 2.0;
    for (VertexId id = 0; id < count; ++id) {
        const double angle = 6.283185307179586 * (static_cast<double>(id) / count);
        points[id] = {
            static_cast<int>(std::lround(size.x / 2.0 + radius * std::cos(angle))),
            static_cast<int>(std::lround(size.y / 2.0 + radius * std::sin(angle)))
        };
    }
    return points;
}

void GraphPanel::DrawEdges(wxDC& dc, const DynamicArray<wxPoint>& points, bool highlighted) const {
    const auto color = highlighted ? wxColour(25, 138, 91)
                                   : wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT);
    dc.SetPen(wxPen(color, FromDIP(highlighted ? 3 : 1)));
    const bool showWeights = edges_.GetCount() <= 30;
    for (std::size_t i = 0; i < edges_.GetCount(); ++i) {
        const auto& edge = edges_[i];
        const bool selected = edge.id < selectedEdges_.GetCount() && selectedEdges_[edge.id];
        if (selected != highlighted) {
            continue;
        }

        const wxPoint a = points[edge.first];
        const wxPoint b = points[edge.second];
        const double dx = static_cast<double>(b.x) - a.x;
        const double dy = static_cast<double>(b.y) - a.y;
        const double length = std::hypot(dx, dy);
        if (length == 0.0) {
            continue;
        }
        const double offset = std::clamp(edge.offset * FromDIP(20), -length / 2.0, length / 2.0);
        const wxPoint middle(
            static_cast<int>(std::lround(a.x + dx / 2.0 - offset * dy / length)),
            static_cast<int>(std::lround(a.y + dy / 2.0 + offset * dx / length)));
        dc.DrawLine(a, middle);
        dc.DrawLine(middle, b);
        if (showWeights) {
            const auto cost = static_cast<long long>(graph_->GetEdge(edge.id).weight);
            const auto label = wxString::Format("%lld", cost);
            dc.DrawText(label, middle.x - dc.GetTextExtent(label).x / 2, middle.y - FromDIP(16));
        }
    }
}

void GraphPanel::OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const auto background = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW);
    const auto text = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);
    dc.SetBackground(wxBrush(background));
    dc.Clear();
    dc.SetTextForeground(text);
    dc.SetTextBackground(background);
    dc.SetBackgroundMode(wxBRUSHSTYLE_SOLID);
    if (graph_ == nullptr || graph_->GetVertexCount() == 0) {
        dc.DrawText(wxString::FromUTF8("Нет корпусов"), FromDIP(16), FromDIP(16));
        return;
    }

    const auto points = LayoutVertices();
    DrawEdges(dc, points, false);
    DrawEdges(dc, points, true);

    const wxColour palette[] = {wxColour(101, 163, 245), wxColour(247, 178, 76),
                                wxColour(113, 195, 148), wxColour(197, 142, 233)};
    const auto vertexCount = graph_->GetVertexCount();
    const int radius = FromDIP(vertexCount > 35 ? 4 : 8);
    dc.SetPen(wxPen(text));
    for (VertexId id = 0; id < vertexCount; ++id) {
        const auto component = id < components_.GetCount() ? components_[id] : vertexCount;
        dc.SetBrush(wxBrush(component < vertexCount ? palette[component % 4] : background));
        dc.DrawCircle(points[id], radius);
        if (vertexCount <= 35) {
            const auto& building = graph_->GetVertex(id);
            const auto label = building.name.IsEmpty() ? wxString::Format("%zu", id + 1)
                                                       : wxString::FromUTF8(building.name.begin());
            dc.DrawText(label, points[id].x - dc.GetTextExtent(label).x / 2,
                        points[id].y + radius + FromDIP(4));
        }
    }
}

} // namespace w_graphs
