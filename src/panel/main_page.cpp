#include "panel/main_page.h"

#include "panel/take_row.h"
#include "panel/text.h"
#include "panel/theme.h"

namespace bridge {

using namespace VSTGUI;

namespace {

constexpr double kMargin = 14;
constexpr double kRowHeight = 28;

/// The clip or track a song is made for.
std::string clipText(const HostView& view, bool replacesClips) {
    if (view.clip.empty() && replacesClips)
        return "Kein Clip gewählt";
    if (view.clip.empty())
        return view.track.empty() ? "Für die Timeline" : "Spur: " + view.track;
    return view.track.empty() ? view.clip : view.clip + "  ·  " + view.track;
}

/// Only what the DAW shares, separated by dots.
std::string musicText(const HostView& view) {
    std::string text;
    const auto add = [&](const std::string& part) { text += (text.empty() ? "" : "  ·  ") + part; };
    if (view.seconds)
        add(clock(*view.seconds));
    if (view.bpm)
        add(number(*view.bpm) + " BPM");
    if (view.meter)
        add(std::to_string(view.meter->numerator) + "/" + std::to_string(view.meter->denominator));
    if (!view.key.empty())
        add(view.key);
    return text.empty() ? "Tempo und Länge kommen, sobald die DAW sie liefert." : text;
}

} // namespace

MainPage::MainPage(const CRect& size, Workspace& workspace, Form& form, std::function<void()> formChanged)
    : CViewContainer(size), workspace_(workspace), form_(form), formChanged_(std::move(formChanged)) {
    setTransparency(true);
    addClipCard();
    addForm();
    addTakes();
    update();
}

void MainPage::addClipCard() {
    const double width = getWidth() - 2 * kMargin;
    addView(new Card(CRect(CPoint(kMargin, 0), CPoint(width, 76))));
    clip_ = makeLabel(CRect(CPoint(kMargin + 10, 8), CPoint(width - 110, 20)), "", theme::kText, 13, true);
    music_ = makeLabel(CRect(CPoint(kMargin + 10, 29), CPoint(width - 20, 18)), "", theme::kCream);
    chords_ = makeLabel(CRect(CPoint(kMargin + 10, 49), CPoint(width - 20, 18)), "", theme::kMuted);
    nextClip_ = new Button(CRect(CPoint(kMargin + width - 96, 8), CPoint(90, 20)), "Nächster Clip",
                           Button::Style::Link, [this] {
                               workspace_.nextClip();
                               update();
                           });
    for (CView* const view : {static_cast<CView*>(clip_), static_cast<CView*>(music_),
                              static_cast<CView*>(chords_), static_cast<CView*>(nextClip_)})
        addView(view);
}

void MainPage::addForm() {
    const double width = getWidth() - 2 * kMargin;
    addView(makeLabel(CRect(CPoint(kMargin, 86), CPoint(width, 16)), "Beschreibung", theme::kMuted, 11));
    addView(new TextField(CRect(CPoint(kMargin, 104), CPoint(width, 58)), form_.prompt,
                          "z. B. treibende Bassline für den Refrain", [this](const std::string& text) {
                              form_.prompt = text;
                              formChanged_();
                          }));
    addView(makeLabel(CRect(CPoint(kMargin, 170), CPoint(width, 16)), "Stil", theme::kMuted, 11));
    addView(new TextField(CRect(CPoint(kMargin, 188), CPoint(width, 30)), form_.style, "z. B. Synthwave, warm",
                          [this](const std::string& text) {
                              form_.style = text;
                              formChanged_();
                          }));
    addView(new CheckBox(CRect(CPoint(kMargin, 230), CPoint(150, 20)), "Nur instrumental", form_.instrumental,
                         [this](bool checked) {
                             form_.instrumental = checked;
                             formChanged_();
                         }));
    addView(makeLabel(CRect(CPoint(getWidth() - 200, 230), CPoint(110, 20)), "Länge in Sekunden", theme::kMuted, 11));
    seconds_ = new TextField(CRect(CPoint(getWidth() - kMargin - 76, 226), CPoint(76, 28)), form_.seconds, "",
                             [this](const std::string& text) {
                                 form_.seconds = text;
                                 formChanged_();
                             });
    addView(seconds_);
    generate_ = new Button(CRect(CPoint(kMargin, 266), CPoint(width, 40)), "Generieren", Button::Style::Primary,
                           [this] { toggleJob(); });
    addView(generate_);
    progress_ = new ProgressBar(CRect(CPoint(kMargin, 314), CPoint(width, 3)));
    addView(progress_);
    message_ = makeParagraph(CRect(CPoint(kMargin, 320), CPoint(width, 48)), "", theme::kMuted, 11);
    addView(message_);
}

void MainPage::addTakes() {
    const double width = getWidth() - 2 * kMargin;
    addView(makeLabel(CRect(CPoint(kMargin, 372), CPoint(60, 18)), "Songs", theme::kText, 13, true));
    addView(makeLabel(CRect(CPoint(kMargin + 60, 373), CPoint(width - 60, 18)),
                      workspace_.replacesClips() ? "Klicken = im Clip hören, ziehen = in die Timeline"
                                                 : "In die Timeline ziehen",
                      theme::kMuted, 11));
    const CRect area(CPoint(kMargin, 394), CPoint(width, getHeight() - 394));
    addView(new Card(area));
    auto inside = area;
    inside.inset(4, 4);
    takes_ = new CScrollView(inside, CRect(0, 0, inside.getWidth(), 0),
                             CScrollView::kVerticalScrollbar | CScrollView::kDontDrawFrame |
                                 CScrollView::kOverlayScrollbars | CScrollView::kAutoHideScrollbars,
                             8);
    takes_->setBackgroundColor(kTransparentCColor);
    addView(takes_);
}

void MainPage::update() {
    workspace_.poll();
    updateClip();
    updateJob();
    updateTakes();
}

void MainPage::updateClip() {
    const auto view = workspace_.view();
    setLabel(*clip_, clipText(view, workspace_.replacesClips()));
    setLabel(*music_, musicText(view));
    setLabel(*chords_, view.chords.empty() ? view.scope : view.chords);
    nextClip_->setVisible(workspace_.needsClipChoice());
    seconds_->setPlaceholderString(number(wantedSeconds({}, view)).c_str());
}

void MainPage::updateJob() {
    const auto state = workspace_.session().state();
    generate_->setText(state.busy ? "Abbrechen" : "Generieren");
    progress_->setVisible(state.busy);
    progress_->setPercent(state.percent);
    message_->setFontColor(state.failed ? theme::kError : theme::kMuted);
    setLabel(*message_, state.message);
}

/// With ARA the original audio of the clip is the first choice in the list.
void MainPage::updateTakes() {
    auto rows = workspace_.takes();
    const bool choosable = workspace_.replacesClips() && !workspace_.view().clip.empty();
    if (choosable) {
        const bool replaced = std::any_of(rows.begin(), rows.end(), [](const TakeRow& row) { return row.active; });
        rows.insert(rows.begin(), TakeRow{"Original", {}, !replaced});
    }
    if (rows == rows_)
        return;
    rows_ = rows;
    takes_->removeAll();
    const double width = takes_->getWidth();
    for (size_t index = 0; index < rows.size(); ++index) {
        std::function<void()> choose;
        if (choosable)
            choose = [this, take = static_cast<int>(index) - 1] {
                workspace_.choose(take);
                update();
            };
        takes_->addView(new TakeRowView(CRect(CPoint(0, kRowHeight * static_cast<double>(index)),
                                              CPoint(width, kRowHeight)),
                                        rows[index], std::move(choose)));
    }
    takes_->setContainerSize(CRect(0, 0, width, kRowHeight * static_cast<double>(rows.size())), true);
    takes_->invalid();
}

void MainPage::toggleJob() {
    if (workspace_.session().state().busy)
        workspace_.session().cancel();
    else
        workspace_.generate(form_);
    update();
}

} // namespace bridge
