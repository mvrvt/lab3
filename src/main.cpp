#include <wx/app.h>

#include "ui/MainFrame.hpp"

class Lab3App final : public wxApp {
public:
    bool OnInit() override {
        if (!wxApp::OnInit()) {
            return false;
        }
        auto* frame = new w_graphs::MainFrame();
        SetTopWindow(frame);
        frame->Show();
        return true;
    }
};

wxIMPLEMENT_APP(Lab3App);
