#include "BenchmarkPage.hpp"

#include <chrono>
#include <exception>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <utility>

#include <wx/button.h>
#include <wx/file.h>
#include <wx/grid.h>
#include <wx/log.h>
#include <wx/msgdlg.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/utils.h>

namespace w_graphs {
namespace {

wxString Text(const char* utf8) {
    return wxString::FromUTF8(utf8);
}

wxString OrderLabel(EdgeOrder order) {
    switch (order) {
        case EdgeOrder::Ascending: return Text("Возрастание");
        case EdgeOrder::Descending: return Text("Убывание");
        case EdgeOrder::Shuffled: return Text("Перемешан");
    }
    return {};
}

std::filesystem::path ExportBenchmark(const DynamicArray<BenchmarkRow>& rows) {
    const auto directory = std::filesystem::u8path(LAB3_BENCHMARK_DIR);
    std::filesystem::create_directories(directory);

    std::filesystem::path csvPath;
    std::filesystem::path pngPath;
    // Каждому экспорту соответствует отдельная пара файлов.
    for (std::size_t number = 1; ; ++number) {
        const auto name = number == 1 ? std::string("network-benchmark")
                                      : "network-benchmark-" + std::to_string(number);
        csvPath = directory / (name + ".csv");
        pngPath = directory / (name + ".png");
        if (std::filesystem::exists(csvPath) || std::filesystem::exists(pngPath)) {
            continue;
        }

        const wxLogNull suppressErrors;
        wxFile reservation;
        if (!reservation.Create(wxString::FromUTF8(csvPath.u8string()), false)) {
            if (std::filesystem::exists(csvPath)) {
                continue;
            }
            throw std::runtime_error("Не удалось создать CSV.\n" + csvPath.u8string());
        }
        if (!reservation.Close()) {
            std::error_code cleanup;
            std::filesystem::remove(csvPath, cleanup);
            throw std::runtime_error("Не удалось закрыть CSV.\n" + csvPath.u8string());
        }
        break;
    }

    try {
        SaveBenchmarkCsv(csvPath, rows);
    } catch (...) {
        std::error_code cleanup;
        std::filesystem::remove(csvPath, cleanup);
        throw;
    }

    const auto script = directory / "plot-benchmark.py";
    if (!std::filesystem::is_regular_file(script)) {
        throw std::runtime_error("CSV сохранён. Не найден скрипт\n" + script.u8string());
    }

    const auto pythonArg = wxString::FromUTF8(LAB3_PYTHON_EXECUTABLE).ToStdWstring();
    const auto scriptArg = wxString::FromUTF8(script.u8string()).ToStdWstring();
    const auto csvArg = wxString::FromUTF8(csvPath.u8string()).ToStdWstring();
    const auto pngArg = wxString::FromUTF8(pngPath.u8string()).ToStdWstring();
    const wchar_t* const command[] = {
        pythonArg.c_str(), scriptArg.c_str(), csvArg.c_str(), pngArg.c_str(), nullptr
    };
    const wxLogNull suppressErrors;
    const auto exitCode = wxExecute(command, wxEXEC_BLOCK);
    if (exitCode != 0 || !std::filesystem::is_regular_file(pngPath) ||
        std::filesystem::file_size(pngPath) == 0) {
        std::error_code cleanup;
        std::filesystem::remove(pngPath, cleanup);
        throw std::runtime_error(
            "CSV сохранён: " + csvPath.u8string() +
            "\nНе удалось построить график. Проверьте Python и наличие matplotlib:\n" +
            LAB3_PYTHON_EXECUTABLE);
    }
    return pngPath;
}

} // namespace

BenchmarkPage::BenchmarkPage(wxWindow* parent, std::function<NetworkData()> readData)
    : wxPanel(parent), readData_(std::move(readData)), timer_(this) {
    const int gap = FromDIP(8);
    auto* root = new wxBoxSizer(wxVERTICAL);
    auto* controls = new wxBoxSizer(wxHORIZONTAL);
    controls->Add(new wxStaticText(this, wxID_ANY, Text("Серии")), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, gap);
    repetitions_ = new wxSpinCtrl(this, wxID_ANY);
    repetitions_->SetRange(1, 1000);
    repetitions_->SetValue(5);
    repetitions_->SetToolTip(Text("Число серий замеров. Число вызовов в каждой серии подбирается автоматически. Измеряется время одного вызова."));
    controls->Add(repetitions_, 0, wxRIGHT, gap);
    controls->Add(new wxStaticText(this, wxID_ANY, Text("Seed")), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, gap);
    seed_ = new wxTextCtrl(this, wxID_ANY, "42", wxDefaultPosition, FromDIP(wxSize(100, -1)));
    controls->Add(seed_, 0, wxRIGHT, gap);
    runButton_ = new wxButton(this, wxID_ANY, Text("Сравнить текущий граф"));
    controls->Add(runButton_, 0, wxRIGHT, gap);
    saveButton_ = new wxButton(this, wxID_ANY, Text("Сохранить CSV и график"));
    saveButton_->Disable();
    controls->Add(saveButton_);
    root->Add(controls, 0, wxEXPAND | wxALL, gap);

    table_ = new wxGrid(this, wxID_ANY);
    table_->CreateGrid(0, 8);
    table_->EnableEditing(false);
    table_->SetRowLabelSize(0);
    const char* labels[] = {"Алгоритм", "Порядок рёбер", "Вершины", "Рёбра", "Серии",
                            "Медиана, мкс", "Компоненты", "Стоимость, ₽"};
    const int widths[] = {93, 133, 80, 70, 82, 113, 113, 125};
    for (int column = 0; column < table_->GetNumberCols(); ++column) {
        table_->SetColLabelValue(column, Text(labels[column]));
        table_->SetColSize(column, FromDIP(widths[column]));
    }
    root->Add(table_, 1, wxEXPAND | wxLEFT | wxRIGHT, gap);
    status_ = new wxStaticText(this, wxID_ANY, Text("Сравнение использует данные из таблиц на вкладке «Граф»."));
    root->Add(status_, 0, wxALL, gap);
    SetSizer(root);

    runButton_->Bind(wxEVT_BUTTON, &BenchmarkPage::StartBenchmark, this);
    saveButton_->Bind(wxEVT_BUTTON, &BenchmarkPage::SaveCsvAndPlot, this);
    Bind(wxEVT_TIMER, &BenchmarkPage::CheckBenchmark, this, timer_.GetId());
}

void BenchmarkPage::StartBenchmark(wxCommandEvent&) {
    if (pending_.valid()) {
        return;
    }
    try {
        auto seedText = seed_->GetValue();
        seedText.Trim().Trim(false);
        wxLongLong_t seedValue = 0;
        if (!seedText.ToLongLong(&seedValue) || seedValue < 0 ||
            seedValue > std::numeric_limits<std::uint32_t>::max()) {
            throw std::invalid_argument("Seed должен быть целым числом от 0 до 4294967295.");
        }
        const BenchmarkOptions options{static_cast<std::size_t>(repetitions_->GetValue()),
                                       static_cast<std::uint32_t>(seedValue)};
        std::packaged_task<DynamicArray<BenchmarkRow>()> task([data = readData_(), options] {
            return CompareForestAlgorithms(data, options);
        });
        auto result = task.get_future();
        if (!timer_.Start(80)) {
            throw std::runtime_error("Не удалось запустить таймер проверки результата.");
        }
        try {
            std::thread(std::move(task)).detach();
        } catch (...) {
            timer_.Stop();
            throw;
        }
        pending_ = std::move(result);
        runButton_->Disable();
        saveButton_->Disable();
        status_->SetLabel(Text("Идёт сравнение Прима и Краскала…"));
    } catch (const std::exception& error) {
        wxMessageBox(Text(error.what()), Text("Ошибка сравнения"), wxOK | wxICON_ERROR, this);
    }
}

void BenchmarkPage::CheckBenchmark(wxTimerEvent&) {
    if (!pending_.valid() || pending_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
        return;
    }
    timer_.Stop();
    try {
        rows_ = pending_.get();
        FillTable();
        status_->SetLabel(Text("Сравнение завершено. Можно сохранить CSV и график."));
    } catch (const std::exception& error) {
        status_->SetLabel(Text("Сравнение завершилось с ошибкой."));
        wxMessageBox(Text(error.what()), Text("Ошибка сравнения"), wxOK | wxICON_ERROR, this);
    }
    runButton_->Enable();
    saveButton_->Enable(!rows_.IsEmpty());
}

void BenchmarkPage::FillTable() {
    if (const int count = table_->GetNumberRows(); count > 0) {
        table_->DeleteRows(0, count);
    }
    table_->AppendRows(static_cast<int>(rows_.GetCount()));
    for (std::size_t i = 0; i < rows_.GetCount(); ++i) {
        const auto& row = rows_[i];
        const auto index = static_cast<int>(i);
        table_->SetCellValue(index, 0, Text(row.algorithm == ForestAlgorithm::Prim ? "Прим" : "Краскал"));
        table_->SetCellValue(index, 1, OrderLabel(row.edgeOrder));
        table_->SetCellValue(index, 2, wxString::Format("%zu", row.vertexCount));
        table_->SetCellValue(index, 3, wxString::Format("%zu", row.edgeCount));
        table_->SetCellValue(index, 4, wxString::Format("%zu", row.repetitions));
        table_->SetCellValue(index, 5, wxString::Format("%.3f", row.medianMicroseconds));
        table_->SetCellValue(index, 6, wxString::Format("%zu", row.componentCount));
        table_->SetCellValue(index, 7, wxString::Format("%lld", static_cast<long long>(row.totalCost)));
    }
}

void BenchmarkPage::SaveCsvAndPlot(wxCommandEvent&) {
    if (rows_.IsEmpty()) {
        return;
    }
    status_->SetLabel(Text("Сохраняются CSV и график…"));
    status_->Update();
    try {
        const wxBusyCursor busy;
        const auto pngPath = ExportBenchmark(rows_);
        const auto name = wxString::FromUTF8(pngPath.stem().u8string());
        status_->SetLabel(Text("Сохранены в benchmarks: ") + name + ".csv, " + name + ".png");
        if (!wxLaunchDefaultApplication(wxString::FromUTF8(pngPath.u8string()))) {
            wxMessageBox(Text("CSV и график сохранены. Не удалось открыть график:\n") +
                         wxString::FromUTF8(pngPath.u8string()),
                         Text("Открытие графика"), wxOK | wxICON_WARNING, this);
        }
    } catch (const std::exception& error) {
        status_->SetLabel(Text("Экспорт завершился с ошибкой."));
        wxMessageBox(Text(error.what()), Text("Ошибка сохранения"), wxOK | wxICON_ERROR, this);
    }
}

} // namespace w_graphs
