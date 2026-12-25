#pragma once

#include "app/session.h"
#include "panel/widgets.h"

namespace bridge {

/// Connect to the app with the configuration copied there.
class SetupPage : public VSTGUI::CViewContainer {
public:
    SetupPage(const VSTGUI::CRect& size, Session& session, std::function<void()> connected);

private:
    void paste();

    Session& session_;
    std::function<void()> connected_;
    VSTGUI::CMultiLineTextLabel* problem_ = nullptr;
};

} // namespace bridge
