#include "MainFrame.hpp"

#include <algorithm>
#include <exception>
#include <limits>
#include <stdexcept>
#include <utility>

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/dialog.h>
#include <wx/grid.h>
#include <wx/msgdlg.h>
#include <wx/notebook.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#include "app/NetworkGenerator.hpp"
#include "BenchmarkPage.hpp"
#include "GraphPanel.hpp"

namespace w_graphs {
namespace {

wxString Text(const char* utf8) {
    return wxString::FromUTF8(utf8);
}

template <typename Action>
wxButton* AddButton(wxWindow* parent, wxBoxSizer* row, const char* label, Action action) {
    auto* button = new wxButton(parent, wxID_ANY, Text(label));
    row->Add(button, 0, wxRIGHT, parent->FromDIP(6));
    button->Bind(wxEVT_BUTTON, [parent, action](wxCommandEvent&) {
        try {
            action();
        } catch (const std::exception& error) {
            wxMessageBox(Text(error.what()), Text("Ошибка"), wxOK | wxICON_ERROR, parent);
        }
    });
    return button;
}

void ResizeRows(wxGrid& grid, int count) {
    const int current = grid.GetNumberRows();
    if (current > count) {
        grid.DeleteRows(count, current - count);
    } else if (current < count) {
        grid.AppendRows(count - current);
    }
    for (int row = 0; row < count; ++row) {
        grid.SetRowLabelValue(row, wxString::Format("%d", row));
    }
}

bool ParseInteger(wxString text, wxLongLong_t& value) {
    text.Trim().Trim(false);
    return text.ToLongLong(&value);
}

wxLongLong_t ReadInteger(wxGrid& grid, int row, int column,
                         wxLongLong_t minimum, wxLongLong_t maximum) {
    wxLongLong_t value = 0;
    if (!ParseInteger(grid.GetCellValue(row, column), value) || value < minimum || value > maximum) {
        const auto message = wxString::Format(Text("Строка %d, столбец «%s»\nВведите допустимое целое число."),
                                              row, grid.GetColLabelValue(column));
        throw std::invalid_argument(message.utf8_str().data());
    }
    return value;
}

} // namespace

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, Text("ЛР3 · Кабельная сеть кампуса")) {
    SetSize(FromDIP(wxSize(1120, 690)));
    SetMinSize(FromDIP(wxSize(980, 540)));
    CreateStatusBar();

    auto* pages = new wxNotebook(this, wxID_ANY);
    auto* page = new wxPanel(pages);
    auto* root = new wxBoxSizer(wxVERTICAL);
    auto* toolbar = new wxBoxSizer(wxHORIZONTAL);
    AddButton(page, toolbar, "Пример", [this] { LoadData(MakeDemoNetworkData()); });
    AddButton(page, toolbar, "Сгенерировать", [this] { Generate(); });
    AddButton(page, toolbar, "Показать граф", [this] { SetCurrentGraph(BuildNetworkGraph(ReadData())); });
    toolbar->AddStretchSpacer();
    algorithm_ = new wxChoice(page, wxID_ANY);
    algorithm_->Append(Text("Прим"));
    algorithm_->Append(Text("Краскал"));
    algorithm_->SetSelection(0);
    toolbar->Add(algorithm_, 0, wxRIGHT, FromDIP(8));
    AddButton(page, toolbar, "Компоненты", [this] { Run(RunMode::Components); });
    AddButton(page, toolbar, "Остов", [this] { Run(RunMode::Forest); });
    AddButton(page, toolbar, "Проект сети", [this] { Run(RunMode::Network); });
    root->Add(toolbar, 0, wxEXPAND | wxALL, FromDIP(10));

    auto* body = new wxBoxSizer(wxHORIZONTAL);
    auto* editors = new wxNotebook(page, wxID_ANY);
    const auto addEditor = [this, editors](const char* title, const char* first,
                                          const char* second, const char* third,
                                          auto add, auto remove) {
        auto* tab = new wxPanel(editors);
        auto* layout = new wxBoxSizer(wxVERTICAL);
        auto* actions = new wxBoxSizer(wxHORIZONTAL);
        AddButton(tab, actions, "Добавить", add);
        AddButton(tab, actions, "Удалить", remove);
        layout->Add(actions, 0, wxALL, FromDIP(8));
        auto* grid = new wxGrid(tab, wxID_ANY);
        grid->CreateGrid(0, 3);
        grid->SetColLabelValue(0, Text(first));
        grid->SetColLabelValue(1, Text(second));
        grid->SetColLabelValue(2, Text(third));
        grid->SetColSize(0, FromDIP(126));
        grid->SetColSize(1, FromDIP(94));
        grid->SetColSize(2, FromDIP(105));
        grid->Bind(wxEVT_GRID_CELL_CHANGED, [this](wxGridEvent& event) {
            MarkEdited();
            event.Skip();
        });
        layout->Add(grid, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(8));
        tab->SetSizer(layout);
        editors->AddPage(tab, Text(title));
        return grid;
    };

    buildings_ = addEditor("Корпуса", "Название", "X", "Y",
                           [this] { AddBuilding(); }, [this] { RemoveBuilding(); });
    cables_ = addEditor("Линии", "Корпус 1 (ID)", "Корпус 2 (ID)", "Цена, ₽",
                        [this] { AddCable(); }, [this] {
                            cables_->DisableCellEditControl();
                            const int row = cables_->GetGridCursorRow();
                            if (row >= 0 && row < cables_->GetNumberRows()) {
                                cables_->DeleteRows(row);
                                ResizeRows(*cables_, cables_->GetNumberRows());
                                MarkEdited();
                            }
                        });
    editors->SetMinSize(FromDIP(wxSize(397, 280)));
    body->Add(editors, 0, wxEXPAND | wxRIGHT, FromDIP(10));

    auto* output = new wxBoxSizer(wxVERTICAL);
    graphPanel_ = new GraphPanel(page);
    graphPanel_->SetMinSize(FromDIP(wxSize(440, 230)));
    output->Add(graphPanel_, 1, wxEXPAND);
    auto* stepButtons = new wxBoxSizer(wxHORIZONTAL);
    firstStepButton_ = AddButton(page, stepButtons, "Сначала", [this] { ShowStep(0); });
    nextStepButton_ = AddButton(page, stepButtons, "Следующий шаг", [this] { ShowStep(step_ + 1); });
    lastStepButton_ = AddButton(page, stepButtons, "Весь результат", [this] { ShowStep(stepLimit_); });
    output->Add(stepButtons, 0, wxTOP | wxBOTTOM, FromDIP(8));
    report_ = new wxTextCtrl(page, wxID_ANY, wxEmptyString, wxDefaultPosition,
                             FromDIP(wxSize(-1, 130)), wxTE_MULTILINE | wxTE_READONLY);
    output->Add(report_, 0, wxEXPAND);
    body->Add(output, 1, wxEXPAND);
    root->Add(body, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(10));
    page->SetSizer(root);
    pages->AddPage(page, Text("Граф"));
    pages->AddPage(new BenchmarkPage(pages, [this] { return ReadData(); }), Text("Сравнение"));

    auto* frameLayout = new wxBoxSizer(wxVERTICAL);
    frameLayout->Add(pages, 1, wxEXPAND);
    SetSizer(frameLayout);
    LoadData(MakeDemoNetworkData());
    Centre();
}

NetworkData MainFrame::ReadData() {
    buildings_->SaveEditControlValue();
    cables_->SaveEditControlValue();
    NetworkData data;
    const int count = buildings_->GetNumberRows();
    constexpr auto minCoordinate = std::numeric_limits<int>::min();
    constexpr auto maxCoordinate = std::numeric_limits<int>::max();
    for (int row = 0; row < count; ++row) {
        auto name = buildings_->GetCellValue(row, 0);
        name.Trim().Trim(false);
        const auto utf8 = name.utf8_str();
        const int x = static_cast<int>(ReadInteger(*buildings_, row, 1, minCoordinate, maxCoordinate));
        const int y = static_cast<int>(ReadInteger(*buildings_, row, 2, minCoordinate, maxCoordinate));
        data.buildings.Append(MakeBuilding(utf8.data(), x, y));
    }
    for (int row = 0; row < cables_->GetNumberRows(); ++row) {
        const auto first = static_cast<VertexId>(ReadInteger(*cables_, row, 0, 0, count - 1));
        const auto second = static_cast<VertexId>(ReadInteger(*cables_, row, 1, 0, count - 1));
        const auto cost = ReadInteger(*cables_, row, 2, 0, std::numeric_limits<CableCost>::max());
        data.cableOptions.Append({first, second, static_cast<CableCost>(cost)});
    }
    return data;
}

void MainFrame::LoadData(const NetworkData& data) {
    constexpr auto maxRows = static_cast<std::size_t>(std::numeric_limits<int>::max());
    if (data.buildings.GetCount() > maxRows || data.cableOptions.GetCount() > maxRows) {
        throw std::invalid_argument("Too many rows for the editor");
    }
    auto graph = BuildNetworkGraph(data);
    buildings_->DisableCellEditControl();
    cables_->DisableCellEditControl();
    wxGridUpdateLocker lockBuildings(buildings_);
    wxGridUpdateLocker lockCables(cables_);
    ResizeRows(*buildings_, static_cast<int>(data.buildings.GetCount()));
    ResizeRows(*cables_, static_cast<int>(data.cableOptions.GetCount()));
    for (int row = 0; row < buildings_->GetNumberRows(); ++row) {
        const auto& building = data.buildings[row];
        buildings_->SetCellValue(row, 0, Text(building.name.begin()));
        buildings_->SetCellValue(row, 1, wxString::Format("%d", building.x));
        buildings_->SetCellValue(row, 2, wxString::Format("%d", building.y));
    }
    for (int row = 0; row < cables_->GetNumberRows(); ++row) {
        const auto& cable = data.cableOptions[row];
        cables_->SetCellValue(row, 0, wxString::Format("%zu", cable.first_v));
        cables_->SetCellValue(row, 1, wxString::Format("%zu", cable.second_v));
        cables_->SetCellValue(row, 2, wxString::Format("%lld", static_cast<long long>(cable.cost)));
    }
    SetCurrentGraph(std::move(graph));
}

void MainFrame::Generate() {
    wxString randomCableCount;
    bool randomConnected = true;
    wxDialog dialog(this, wxID_ANY, Text("Сгенерировать кампус"));
    auto* layout = new wxBoxSizer(wxVERTICAL);
    const int gap = dialog.FromDIP(10);
    auto* fields = new wxFlexGridSizer(2, gap, gap);
    fields->AddGrowableCol(1);
    fields->Add(new wxStaticText(&dialog, wxID_ANY, Text("Топология")), 0, wxALIGN_CENTER_VERTICAL);
    auto* topology = new wxChoice(&dialog, wxID_ANY);
    topology->Append(Text("Случайный граф"));
    topology->Append(Text("Цепочка"));
    topology->Append(Text("Кольцо"));
    topology->Append(Text("Звезда"));
    topology->Append(Text("Полный граф"));
    topology->SetSelection(0);
    fields->Add(topology, 1, wxEXPAND);

    const auto addField = [&dialog, fields](const char* label, const char* initial) {
        fields->Add(new wxStaticText(&dialog, wxID_ANY, Text(label)), 0, wxALIGN_CENTER_VERTICAL);
        auto* field = new wxTextCtrl(&dialog, wxID_ANY, Text(initial));
        fields->Add(field, 1, wxEXPAND);
        return field;
    };
    auto* buildingCount = addField("Корпусов", "12");
    auto* cableCount = addField("Линий", "18");
    auto* seed = addField("Seed", "42");
    auto* connected = new wxCheckBox(&dialog, wxID_ANY, Text("Соединить все корпуса"));
    connected->SetValue(true);

    randomCableCount = cableCount->GetValue();
    const auto updateFields = [=, &randomCableCount, &randomConnected] {
        const auto selected = static_cast<GraphTopology>(topology->GetSelection());
        const bool random = selected == GraphTopology::Random;
        if (random) {
            if (!cableCount->IsEnabled()) {
                cableCount->ChangeValue(randomCableCount);
                connected->SetValue(randomConnected);
            }
        } else {
            if (cableCount->IsEnabled()) {
                randomCableCount = cableCount->GetValue();
                randomConnected = connected->GetValue();
            }
            connected->SetValue(true);
            wxString displayedCount = Text("—");
            wxLongLong_t vertices = 0;
            if (ParseInteger(buildingCount->GetValue(), vertices) &&
                vertices >= 0 && vertices <= std::numeric_limits<int>::max()) {
                try {
                    const auto count = GetGeneratedCableCount({
                        static_cast<std::size_t>(vertices), 0, 0, false, selected});
                    displayedCount = wxString::Format("%zu", count);
                } catch (const std::exception&) {
                    // При недопустимом числе корпусов оставляем прочерк.
                }
            }
            cableCount->ChangeValue(displayedCount);
        }
        cableCount->Enable(random);
        connected->Enable(random);
    };
    topology->Bind(wxEVT_CHOICE, [updateFields](wxCommandEvent&) { updateFields(); });
    buildingCount->Bind(wxEVT_TEXT, [updateFields](wxCommandEvent&) { updateFields(); });

    layout->Add(fields, 0, wxEXPAND | wxALL, gap);
    layout->Add(connected, 0, wxLEFT | wxRIGHT | wxBOTTOM, gap);
    layout->Add(dialog.CreateSeparatedButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxALL, gap);
    dialog.SetSizerAndFit(layout);
    dialog.CentreOnParent();

    while (dialog.ShowModal() == wxID_OK) {
        try {
            const auto read = [](const wxTextCtrl& field, wxLongLong_t maximum, const char* error) {
                wxLongLong_t value = 0;
                if (!ParseInteger(field.GetValue(), value) || value < 0 || value > maximum) {
                    throw std::invalid_argument(error);
                }
                return value;
            };
            const auto vertices = read(*buildingCount, std::numeric_limits<int>::max(),
                                       "Введите допустимое число корпусов.");
            const auto selected = static_cast<GraphTopology>(topology->GetSelection());
            const auto cables = selected == GraphTopology::Random
                ? read(*cableCount, std::numeric_limits<int>::max(), "Введите допустимое число линий.")
                : 0;
            const auto seedValue = read(*seed, std::numeric_limits<std::uint32_t>::max(),
                                        "Seed должен быть целым числом от 0 до 4294967295.");
            const NetworkGenerationOptions options{
                static_cast<std::size_t>(vertices),
                static_cast<std::size_t>(cables),
                static_cast<std::uint32_t>(seedValue),
                connected->GetValue(),
                selected
            };
            if (GetGeneratedCableCount(options) > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
                throw std::invalid_argument("Слишком много линий для таблицы.");
            }
            LoadData(GenerateNetworkData(options));
            return;
        } catch (const std::exception& error) {
            wxMessageBox(Text(error.what()), Text("Ошибка генерации"), wxOK | wxICON_ERROR, this);
        }
    }
}

void MainFrame::SetCurrentGraph(NetworkGraph graph) {
    graph_ = std::move(graph);
    graphPanel_->SetGraph(graph_);
    ClearResult();
    SetStatusText(wxString::Format(Text("Корпусов %zu · линий %zu"),
                                   graph_.GetVertexCount(), graph_.GetEdgeCount()));
}

void MainFrame::ClearResult() {
    plan_ = NetworkPlan{};
    showComponents_ = false;
    showForest_ = false;
    step_ = 0;
    stepLimit_ = 0;
    UpdateStepButtons();
    report_->Clear();
}

void MainFrame::AddBuilding() {
    const int row = buildings_->GetNumberRows();
    ResizeRows(*buildings_, row + 1);
    buildings_->SetCellValue(row, 0, wxString::Format(Text("Корпус %d"), row + 1));
    buildings_->SetCellValue(row, 1, wxString::Format("%d", 80 * (row % 5)));
    buildings_->SetCellValue(row, 2, wxString::Format("%lld", 80LL * (row / 5)));
    buildings_->SetGridCursor(row, 0);
    MarkEdited();
}

void MainFrame::RemoveBuilding() {
    buildings_->DisableCellEditControl();
    cables_->DisableCellEditControl();
    const int removed = buildings_->GetGridCursorRow();
    if (removed < 0 || removed >= buildings_->GetNumberRows()) {
        return;
    }
    buildings_->DeleteRows(removed);
    ResizeRows(*buildings_, buildings_->GetNumberRows());
    for (int row = cables_->GetNumberRows() - 1; row >= 0; --row) {
        wxLongLong_t first = 0;
        wxLongLong_t second = 0;
        const bool hasFirst = ParseInteger(cables_->GetCellValue(row, 0), first);
        const bool hasSecond = ParseInteger(cables_->GetCellValue(row, 1), second);
        if ((hasFirst && first == removed) || (hasSecond && second == removed)) {
            cables_->DeleteRows(row);
            continue;
        }
        if (hasFirst && first > removed) {
            cables_->SetCellValue(row, 0, wxString::Format("%lld", static_cast<long long>(first - 1)));
        }
        if (hasSecond && second > removed) {
            cables_->SetCellValue(row, 1, wxString::Format("%lld", static_cast<long long>(second - 1)));
        }
    }
    ResizeRows(*cables_, cables_->GetNumberRows());
    MarkEdited();
}

void MainFrame::AddCable() {
    const int row = cables_->GetNumberRows();
    ResizeRows(*cables_, row + 1);
    if (buildings_->GetNumberRows() >= 2) {
        cables_->SetCellValue(row, 0, "0");
        cables_->SetCellValue(row, 1, "1");
    }
    cables_->SetCellValue(row, 2, "0");
    cables_->SetGridCursor(row, 0);
    MarkEdited();
}

void MainFrame::MarkEdited() {
    if (showComponents_ || showForest_) {
        graphPanel_->SetHighlights(nullptr, nullptr, 0, 0);
        ClearResult();
    }
    SetStatusText(Text("Таблицы изменены · обновите граф или запустите алгоритм"));
}

void MainFrame::Run(RunMode mode) {
    SetCurrentGraph(BuildNetworkGraph(ReadData()));
    if (mode == RunMode::Components) {
        plan_.connectivity = FindConnectedComponents(graph_);
    } else {
        const auto algorithm = algorithm_->GetSelection() == 0 ? ForestAlgorithm::Prim
                                                              : ForestAlgorithm::Kruskal;
        plan_ = PlanNetwork(graph_, algorithm);
    }

    showComponents_ = mode != RunMode::Forest;
    showForest_ = mode != RunMode::Components;
    const auto vertices = showComponents_ ? plan_.connectivity.visitOrder.GetCount() : 0;
    const auto edges = showForest_ ? plan_.forest.selectedEdgeIds.GetCount() : 0;
    stepLimit_ = std::max(vertices, edges);
    ShowReport();
    ShowStep(stepLimit_);
}

void MainFrame::ShowStep(std::size_t step) {
    if (!showComponents_ && !showForest_) {
        return;
    }
    step_ = std::min(step, stepLimit_);
    graphPanel_->SetHighlights(showComponents_ ? &plan_.connectivity : nullptr,
                               showForest_ ? &plan_.forest : nullptr, step_, step_);
    SetStatusText(wxString::Format(Text("Шаг %zu из %zu"), step_, stepLimit_));
    UpdateStepButtons();
}

void MainFrame::UpdateStepButtons() {
    firstStepButton_->Enable(step_ > 0);
    nextStepButton_->Enable(step_ < stepLimit_);
    lastStepButton_->Enable(step_ < stepLimit_);
}

void MainFrame::ShowReport() {
    wxString report;

    if (showComponents_) {
        const auto& result = plan_.connectivity;
        report += wxString::Format(
            Text("Компонент связности: %zu\n"),
            result.componentCount);

        auto current = result.componentCount;
        for (std::size_t i = 0; i < result.visitOrder.GetCount(); ++i) {
            const VertexId id = result.visitOrder[i];
            const auto component = result.componentByVertex[id];

            if (component != current) {
                current = component;
                report += wxString::Format("\n%zu. ", component + 1);
            } else {
                report += ", ";
            }

            report += Text(graph_.GetVertex(id).name.begin());
        }

        report += "\n";
    }

    if (showForest_) {
        const auto& forest = plan_.forest;
        const auto components = forest.componentCount;

        if (components == 0) {
            report += Text("\nГраф пуст.\n");
        } else {
            if (components == 1) {
                report += Text("\nМинимальный остов\n");
            } else {
                report += wxString::Format(
                    Text("\nМинимальный остовный лес · компонент связности — %zu\n"),
                    components);
                report += Text("По заданным линиям соединить все корпуса невозможно.\n");
            }

            report += wxString::Format(
                Text("Стоимость выбранных линий — %lld ₽\n"),
                static_cast<long long>(plan_.totalCost));

            for (std::size_t i = 0; i < forest.selectedEdgeIds.GetCount(); ++i) {
                const auto& [first, second, cost] =
                    graph_.GetEdge(forest.selectedEdgeIds[i]);

                report += Text(graph_.GetVertex(first).name.begin());
                report += Text(" — ");
                report += Text(graph_.GetVertex(second).name.begin());
                report += wxString::Format(
                    Text(" · %lld ₽\n"),
                    static_cast<long long>(cost));
            }
        }
    }

    report_->ChangeValue(report);
}

} // namespace w_graphs
