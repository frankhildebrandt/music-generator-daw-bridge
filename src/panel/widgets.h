#pragma once

#include <vstgui/vstgui.h>

#include <functional>
#include <string>

namespace bridge {

/// A line of text. Long lines end with an ellipsis.
VSTGUI::CTextLabel* makeLabel(const VSTGUI::CRect& size, const std::string& text, const VSTGUI::CColor& color,
                              double fontSize = 12, bool bold = false);
/// Text that wraps inside its area.
VSTGUI::CMultiLineTextLabel* makeParagraph(const VSTGUI::CRect& size, const std::string& text,
                                           const VSTGUI::CColor& color, double fontSize = 12);
/// Change a label only if needed, so an idle panel does not redraw.
void setLabel(VSTGUI::CTextLabel& label, const std::string& text);

/// The app's wave mark on a metal tile.
class Logo : public VSTGUI::CView {
public:
    using CView::CView;
    void draw(VSTGUI::CDrawContext* context) override;
};

/// A rounded area behind a group of views.
class Card : public VSTGUI::CView {
public:
    using CView::CView;
    void draw(VSTGUI::CDrawContext* context) override;
};

class Button : public VSTGUI::CView {
public:
    enum class Style { Primary, Secondary, Link };

    Button(const VSTGUI::CRect& size, std::string text, Style style, std::function<void()> action)
        : CView(size), text_(std::move(text)), style_(style), action_(std::move(action)) {}

    void setText(const std::string& text);
    void setEnabled(bool enabled);

    void draw(VSTGUI::CDrawContext* context) override;
    void onMouseDownEvent(VSTGUI::MouseDownEvent& event) override;
    void onMouseUpEvent(VSTGUI::MouseUpEvent& event) override;

private:
    std::string text_;
    Style style_;
    std::function<void()> action_;
    bool enabled_ = true;
};

class CheckBox : public VSTGUI::CView {
public:
    CheckBox(const VSTGUI::CRect& size, std::string text, bool checked, std::function<void(bool)> changed)
        : CView(size), text_(std::move(text)), checked_(checked), changed_(std::move(changed)) {}

    void draw(VSTGUI::CDrawContext* context) override;
    void onMouseDownEvent(VSTGUI::MouseDownEvent& event) override;

private:
    std::string text_;
    bool checked_;
    std::function<void(bool)> changed_;
};

class ProgressBar : public VSTGUI::CView {
public:
    using CView::CView;
    void setPercent(int percent);
    void draw(VSTGUI::CDrawContext* context) override;

private:
    int percent_ = 0;
};

} // namespace bridge
