#include "panel/take_row.h"

#include "panel/theme.h"
#include "platform/desktop.h"

#include <cmath>

namespace bridge {

using namespace VSTGUI;

namespace {

constexpr double kRevealWidth = 62;
constexpr double kDragDistance = 4;

std::string label(const TakeRow& row) {
    if (row.missing)
        return "Datei fehlt: " + row.title;
    return row.unplayable ? "Nur zum Ziehen: " + row.title : row.title;
}

} // namespace

TakeRowView::TakeRowView(const CRect& size, TakeRow row, std::function<void()> choose)
    : CView(size), row_(std::move(row)), choose_(std::move(choose)) {}

CRect TakeRowView::revealArea() const {
    auto area = getViewSize();
    area.left = area.right - kRevealWidth;
    return area;
}

void TakeRowView::draw(CDrawContext* context) {
    auto area = getViewSize();
    context->setDrawMode(kAntiAliasing);
    if (choose_) {
        CRect dot(CPoint(area.left + 8, area.getCenter().y - 5), CPoint(10, 10));
        context->setFrameColor(row_.active ? theme::kGold : theme::kMuted);
        context->setFillColor(theme::kGold);
        context->setLineWidth(1);
        context->drawEllipse(dot, row_.active ? kDrawFilledAndStroked : kDrawStroked);
    }
    auto text = area;
    text.left += choose_ ? 28 : 8;
    text.right -= hasFile() ? kRevealWidth : 8;
    context->setFont(theme::font(12, row_.active));
    context->setFontColor(row_.missing || row_.unplayable ? theme::kError : theme::kText);
    drawClipped(context, text, [&] { context->drawString(label(row_).c_str(), text, kLeftText); });
    if (!hasFile())
        return;
    context->setFont(theme::font(11));
    context->setFontColor(theme::kGold);
    context->drawString("Zeigen", revealArea(), kCenterText);
}

void TakeRowView::onMouseDownEvent(MouseDownEvent& event) {
    pressed_ = event.mousePosition;
    dragging_ = false;
    event.consumed = event.buttonState.isLeft();
}

void TakeRowView::onMouseMoveEvent(MouseMoveEvent& event) {
    const auto way = event.mousePosition - pressed_;
    if (dragging_ || !event.buttonState.isLeft() || !hasFile() || std::hypot(way.x, way.y) < kDragDistance)
        return;
    dragging_ = true;
    event.consumed = true;
    startDrag();
}

/// Choosing rebuilds the list and with it this row, so it runs last.
void TakeRowView::onMouseUpEvent(MouseUpEvent& event) {
    event.consumed = true;
    if (dragging_ || !getViewSize().pointInside(event.mousePosition))
        return;
    if (hasFile() && revealArea().pointInside(event.mousePosition)) {
        revealFile(row_.file);
        return;
    }
    if (const auto choose = choose_)
        choose();
}

void TakeRowView::startDrag() {
    const auto path = row_.file.u8string();
    doDrag(DragDescription(CDropSource::create(path.c_str(), static_cast<uint32_t>(path.size() + 1),
                                               IDataPackage::kFilePath)));
}

} // namespace bridge
