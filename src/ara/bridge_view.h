#pragma once

#include <ARA_Library/PlugIn/ARAPlug.h>

namespace bridge {

/// Remembers what the DAW told this window about its selection.
class BridgeView : public ARA::PlugIn::EditorView {
public:
    using EditorView::EditorView;

    bool selectionShared() const { return selectionShared_; }
    bool timeRangeShared() const { return timeRangeShared_; }

protected:
    void doNotifySelection(const ARA::PlugIn::ViewSelection* selection) noexcept override {
        selectionShared_ = true;
        timeRangeShared_ = timeRangeShared_ || selection->getTimeRange() != nullptr;
    }

private:
    bool selectionShared_ = false;
    bool timeRangeShared_ = false;
};

} // namespace bridge
