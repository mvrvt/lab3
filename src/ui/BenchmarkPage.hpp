#pragma once

#include <functional>
#include <future>

#include <wx/panel.h>
#include <wx/timer.h>

#include "Benchmark.hpp"

class wxButton;
class wxGrid;
class wxSpinCtrl;
class wxStaticText;
class wxTextCtrl;

namespace w_graphs {

class BenchmarkPage final : public wxPanel {
public:
    BenchmarkPage(wxWindow* parent, std::function<NetworkData()> readData);

private:
    void StartBenchmark(wxCommandEvent& event);
    void CheckBenchmark(wxTimerEvent& event);
    void SaveCsvAndPlot(wxCommandEvent& event);
    void FillTable();

    std::function<NetworkData()> readData_;
    DynamicArray<BenchmarkRow> rows_;
    std::future<DynamicArray<BenchmarkRow>> pending_;
    wxTimer timer_;

    wxSpinCtrl* repetitions_ = nullptr;
    wxTextCtrl* seed_ = nullptr;
    wxButton* runButton_ = nullptr;
    wxButton* saveButton_ = nullptr;
    wxStaticText* status_ = nullptr;
    wxGrid* table_ = nullptr;
};

} // namespace w_graphs
