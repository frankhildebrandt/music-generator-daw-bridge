#pragma once

#include "panel/text_field.h"
#include "panel/widgets.h"
#include "panel/workspace.h"

namespace bridge {

/// Describe a song, start it, and use the results.
class MainPage : public VSTGUI::CViewContainer {
public:
    /// `formChanged` tells the DAW that the project has to be saved.
    MainPage(const VSTGUI::CRect& size, Workspace& workspace, Form& form, std::function<void()> formChanged);

    /// Show the current state. Called regularly.
    void update();

private:
    void addClipCard();
    void addForm();
    void addTakes();
    void updateClip();
    void updateJob();
    void updateTakes();
    void toggleJob();

    Workspace& workspace_;
    Form& form_;
    std::function<void()> formChanged_;
    std::vector<TakeRow> rows_;

    VSTGUI::CTextLabel* clip_ = nullptr;
    VSTGUI::CTextLabel* music_ = nullptr;
    VSTGUI::CTextLabel* chords_ = nullptr;
    Button* nextClip_ = nullptr;
    TextField* seconds_ = nullptr;
    Button* generate_ = nullptr;
    ProgressBar* progress_ = nullptr;
    VSTGUI::CMultiLineTextLabel* message_ = nullptr;
    VSTGUI::CScrollView* takes_ = nullptr;
};

} // namespace bridge
