#pragma once

#include <vstgui/vstgui.h>

#include <functional>
#include <string>

namespace bridge {

/// A text field in the look of the app. Text wraps while it is not being edited.
class TextField : public VSTGUI::CTextEdit, public VSTGUI::IControlListener {
public:
    TextField(const VSTGUI::CRect& size, const std::string& text, const std::string& placeholder,
              std::function<void(const std::string&)> changed);

    using CTextEdit::valueChanged;

    void draw(VSTGUI::CDrawContext* context) override;
    void valueChanged(VSTGUI::CControl*) override { changed_(getText().getString()); }

private:
    std::function<void(const std::string&)> changed_;
    VSTGUI::SharedPointer<VSTGUI::CMultiLineTextLabel> wrapped_;
};

} // namespace bridge
