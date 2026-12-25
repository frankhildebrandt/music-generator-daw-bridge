#pragma once

#include "panel/widgets.h"
#include "panel/workspace.h"

namespace bridge {

/// Shows what this DAW really shares, ready to copy.
class ReportPage : public VSTGUI::CViewContainer {
public:
    ReportPage(const VSTGUI::CRect& size, Workspace& workspace);

private:
    std::string text_;
    Button* copy_ = nullptr;
};

} // namespace bridge
