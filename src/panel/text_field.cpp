#include "panel/text_field.h"

#include "panel/theme.h"
#include "panel/widgets.h"

namespace bridge {

using namespace VSTGUI;

TextField::TextField(const CRect& size, const std::string& text, const std::string& placeholder,
                     std::function<void(const std::string&)> changed)
    : CTextEdit(size, nullptr, -1, text.c_str(), nullptr, kRoundRectStyle), changed_(std::move(changed)) {
    setListener(this);
    setImmediateTextChange(true);
    setPlaceholderString(placeholder.c_str());
    setFont(theme::font(12));
    setFontColor(theme::kText);
    setBackColor(theme::kField);
    setFrameColor(theme::kBorder);
    setRoundRectRadius(6);
    setTextInset(CPoint(8, 0));
    setHoriAlign(kLeftText);
}

/// The native field is a single line, so the finished text is drawn by a wrapping label.
void TextField::draw(CDrawContext* context) {
    if (getPlatformTextEdit() || getText().empty()) {
        CTextEdit::draw(context);
        return;
    }
    drawBack(context);
    auto area = getViewSize();
    area.inset(6, 4);
    wrapped_ = owned(makeParagraph(area, getText().getString(), theme::kText));
    wrapped_->setVerticalCentered(true);
    wrapped_->drawRect(context, area);
    setDirty(false);
}

} // namespace bridge
