#pragma once

#include "panel/main_page.h"

namespace bridge {

inline constexpr double kPanelWidth = 380;
inline constexpr double kPanelHeight = 640;

/// The whole plug-in window: header, one page, and links to the other pages.
class Panel : public VSTGUI::CViewContainer {
public:
    enum class Page { Main, Setup, Report };

    Panel(Workspace& workspace, Form& form, std::function<void()> formChanged);

    void show(Page page);
    /// Show the current state. Called regularly.
    void update();

private:
    void addHeader();
    void addFooter();

    Workspace& workspace_;
    Form& form_;
    std::function<void()> formChanged_;
    Page page_ = Page::Main;
    MainPage* main_ = nullptr;
    VSTGUI::CViewContainer* content_ = nullptr;
    VSTGUI::CTextLabel* status_ = nullptr;
    Button* setup_ = nullptr;
    Button* report_ = nullptr;
};

} // namespace bridge
