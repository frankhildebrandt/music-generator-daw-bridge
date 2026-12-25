#pragma once

#include "panel/workspace.h"

#include <vstgui/vstgui.h>

#include <functional>

namespace bridge {

/// One song of the list: click to choose it, drag it into the timeline, or show its file.
class TakeRowView : public VSTGUI::CView {
public:
    /// `choose` is empty where songs cannot replace a clip.
    TakeRowView(const VSTGUI::CRect& size, TakeRow row, std::function<void()> choose);

    void draw(VSTGUI::CDrawContext* context) override;
    void onMouseDownEvent(VSTGUI::MouseDownEvent& event) override;
    void onMouseMoveEvent(VSTGUI::MouseMoveEvent& event) override;
    void onMouseUpEvent(VSTGUI::MouseUpEvent& event) override;

private:
    VSTGUI::CRect revealArea() const;
    bool hasFile() const { return !row_.file.empty() && !row_.missing; }
    void startDrag();

    TakeRow row_;
    std::function<void()> choose_;
    VSTGUI::CPoint pressed_;
    bool dragging_ = false;
};

} // namespace bridge
