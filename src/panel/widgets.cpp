#include "panel/widgets.h"

#include "panel/theme.h"

#include <array>

namespace bridge {

using namespace VSTGUI;

namespace {

constexpr double kRadius = 7;

SharedPointer<CGraphicsPath> roundPath(CDrawContext& context, CRect area, double radius = kRadius) {
    area.inset(0.5, 0.5);
    return owned(context.createRoundRectGraphicsPath(area, radius));
}

void fillPath(CDrawContext& context, CGraphicsPath& path, const CColor& fill, const CColor& frame) {
    context.setDrawMode(kAntiAliasing);
    context.setFillColor(fill);
    context.drawGraphicsPath(&path, CDrawContext::kPathFilled);
    context.setLineWidth(1);
    context.setFrameColor(frame);
    context.drawGraphicsPath(&path, CDrawContext::kPathStroked);
}

void fillMetal(CDrawContext& context, CGraphicsPath& path, const CRect& area, const CColor& frame) {
    const auto metal = owned(CGradient::create(0, 1, theme::kMetalTop, theme::kMetalBottom));
    context.setDrawMode(kAntiAliasing);
    context.fillLinearGradient(&path, *metal, area.getTopLeft(), area.getBottomLeft());
    context.setLineWidth(1);
    context.setFrameColor(frame);
    context.drawGraphicsPath(&path, CDrawContext::kPathStroked);
}

void styleLabel(CTextLabel& label, const CColor& color, double fontSize, bool bold) {
    label.setTransparency(true);
    label.setFont(theme::font(fontSize, bold));
    label.setFontColor(color);
    label.setHoriAlign(kLeftText);
    label.setMouseEnabled(false);
}

} // namespace

CTextLabel* makeLabel(const CRect& size, const std::string& text, const CColor& color, double fontSize, bool bold) {
    auto* const label = new CTextLabel(size, text.c_str());
    styleLabel(*label, color, fontSize, bold);
    label->setTextTruncateMode(CTextLabel::kTruncateTail);
    return label;
}

CMultiLineTextLabel* makeParagraph(const CRect& size, const std::string& text, const CColor& color,
                                   double fontSize) {
    auto* const label = new CMultiLineTextLabel(size);
    styleLabel(*label, color, fontSize, false);
    label->setLineLayout(CMultiLineTextLabel::LineLayout::wrap);
    label->setText(text.c_str());
    return label;
}

void setLabel(CTextLabel& label, const std::string& text) {
    if (label.getText() != text.c_str())
        label.setText(text.c_str());
}

void Logo::draw(CDrawContext* context) {
    static constexpr std::array<double, 5> kBars{0.28, 0.62, 0.9, 0.5, 0.24};
    const auto area = getViewSize();
    fillMetal(*context, *roundPath(*context, area), area, theme::kGold);
    context->setFrameColor(theme::kCream);
    context->setLineStyle(CLineStyle(CLineStyle::kLineCapRound));
    context->setLineWidth(area.getWidth() * 0.075);
    const double step = area.getWidth() / (kBars.size() + 1);
    for (size_t bar = 0; bar < kBars.size(); ++bar) {
        const double x = area.left + step * static_cast<double>(bar + 1);
        const double half = area.getHeight() * 0.32 * kBars[bar];
        context->drawLine(CPoint(x, area.getCenter().y - half), CPoint(x, area.getCenter().y + half));
    }
    context->setLineStyle(kLineSolid);
}

void Card::draw(CDrawContext* context) {
    fillPath(*context, *roundPath(*context, getViewSize()), theme::kPanel, theme::kBorder);
}

void Button::setText(const std::string& text) {
    if (text == text_)
        return;
    text_ = text;
    invalid();
}

void Button::setEnabled(bool enabled) {
    if (enabled == enabled_)
        return;
    enabled_ = enabled;
    setMouseEnabled(enabled);
    setAlphaValue(enabled ? 1.0f : 0.45f);
}

void Button::draw(CDrawContext* context) {
    const auto area = getViewSize();
    if (style_ == Style::Primary)
        fillMetal(*context, *roundPath(*context, area), area, theme::kGold);
    if (style_ == Style::Secondary)
        fillPath(*context, *roundPath(*context, area), theme::kPanel, theme::kBorder);
    context->setFont(theme::font(style_ == Style::Primary ? 14 : 12, style_ == Style::Primary));
    context->setFontColor(style_ == Style::Primary ? theme::kCream
                          : style_ == Style::Link  ? theme::kGold
                                                   : theme::kText);
    context->drawString(text_.c_str(), area, kCenterText);
}

void Button::onMouseDownEvent(MouseDownEvent& event) {
    event.consumed = event.buttonState.isLeft();
}

/// The action may replace the page and with it this button, so it runs last.
void Button::onMouseUpEvent(MouseUpEvent& event) {
    event.consumed = true;
    if (!getViewSize().pointInside(event.mousePosition))
        return;
    const auto action = action_;
    action();
}

void CheckBox::draw(CDrawContext* context) {
    auto box = getViewSize();
    box.setWidth(box.getHeight());
    box.inset(2, 2);
    fillPath(*context, *roundPath(*context, box, 4), theme::kField, checked_ ? theme::kGold : theme::kBorder);
    if (checked_) {
        context->setFrameColor(theme::kCream);
        context->setLineWidth(2);
        const auto middle = box.getCenter();
        context->drawLine(CPoint(middle.x - 4, middle.y), CPoint(middle.x - 1, middle.y + 3));
        context->drawLine(CPoint(middle.x - 1, middle.y + 3), CPoint(middle.x + 4, middle.y - 4));
    }
    auto label = getViewSize();
    label.left = box.right + 8;
    context->setFont(theme::font(12));
    context->setFontColor(theme::kText);
    context->drawString(text_.c_str(), label, kLeftText);
}

void CheckBox::onMouseDownEvent(MouseDownEvent& event) {
    checked_ = !checked_;
    event.consumed = true;
    invalid();
    changed_(checked_);
}

void ProgressBar::setPercent(int percent) {
    if (percent == percent_)
        return;
    percent_ = percent;
    invalid();
}

void ProgressBar::draw(CDrawContext* context) {
    auto area = getViewSize();
    context->setDrawMode(kAliasing);
    context->setFillColor(theme::kBorder);
    context->drawRect(area, kDrawFilled);
    area.setWidth(area.getWidth() * percent_ / 100.0);
    context->setFillColor(theme::kGold);
    context->drawRect(area, kDrawFilled);
}

} // namespace bridge
