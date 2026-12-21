#pragma once

#include <cstddef>

#include <wx/frame.h>

#include "app/NetworkPlanner.hpp"

class wxButton;
class wxChoice;
class wxGrid;
class wxTextCtrl;

namespace w_graphs {

class GraphPanel;

class MainFrame final : public wxFrame {
public:
    MainFrame();

private:
    enum class RunMode { Components, Forest, Network };

    NetworkData ReadData();
    void LoadData(const NetworkData& data);
    void Generate();
    void SetCurrentGraph(NetworkGraph graph);
    void AddBuilding();
    void RemoveBuilding();
    void AddCable();
    void MarkEdited();
    void ClearResult();
    void Run(RunMode mode);
    void ShowStep(std::size_t step);
    void ShowReport();
    void UpdateStepButtons();

    NetworkGraph graph_;
    NetworkPlan plan_;
    bool showComponents_ = false;
    bool showForest_ = false;
    std::size_t step_ = 0;
    std::size_t stepLimit_ = 0;

    wxGrid* buildings_ = nullptr;
    wxGrid* cables_ = nullptr;
    wxChoice* algorithm_ = nullptr;
    wxTextCtrl* report_ = nullptr;
    GraphPanel* graphPanel_ = nullptr;
    wxButton* firstStepButton_ = nullptr;
    wxButton* nextStepButton_ = nullptr;
    wxButton* lastStepButton_ = nullptr;
};

} // namespace w_graphs
