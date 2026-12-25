#include "panel/panel.h"

#include "panel/report_page.h"
#include "panel/setup_page.h"
#include "panel/theme.h"

namespace bridge {

using namespace VSTGUI;

namespace {

constexpr double kMargin = 14;
constexpr double kHeaderHeight = 64;
constexpr double kFooterHeight = 34;

std::string statusText(const SessionState& state) {
    if (!state.configured)
        return "Noch nicht verbunden";
    return state.connected ? "Verbunden  ·  " + state.model : "Music Generator antwortet nicht";
}

} // namespace

Panel::Panel(Workspace& workspace, Form& form, std::function<void()> formChanged)
    : CViewContainer(CRect(0, 0, kPanelWidth, kPanelHeight)), workspace_(workspace), form_(form),
      formChanged_(std::move(formChanged)) {
    setBackgroundColor(theme::kBackground);
    addHeader();
    addFooter();
    if (workspace_.session().state().configured)
        workspace_.session().refresh();
    show(workspace_.session().state().configured ? Page::Main : Page::Setup);
}

void Panel::addHeader() {
    addView(new Logo(CRect(CPoint(kMargin, 12), CPoint(38, 38))));
    addView(makeLabel(CRect(CPoint(62, 11), CPoint(300, 21)), "Music Generator", theme::kText, 15, true));
    status_ = makeLabel(CRect(CPoint(62, 32), CPoint(300, 18)), "", theme::kMuted, 11);
    addView(status_);
}

void Panel::addFooter() {
    const double top = kPanelHeight - kFooterHeight + 6;
    setup_ = new Button(CRect(CPoint(kMargin, top), CPoint(90, 22)), "Verbindung", Button::Style::Link,
                        [this] { show(page_ == Page::Setup ? Page::Main : Page::Setup); });
    report_ = new Button(CRect(CPoint(kPanelWidth - kMargin - 150, top), CPoint(150, 22)), "", Button::Style::Link,
                         [this] { show(page_ == Page::Report ? Page::Main : Page::Report); });
    addView(setup_);
    addView(report_);
}

void Panel::show(Page page) {
    page_ = page;
    main_ = nullptr;
    if (content_)
        removeView(content_);
    const CRect area(CPoint(0, kHeaderHeight), CPoint(kPanelWidth, kPanelHeight - kHeaderHeight - kFooterHeight));
    if (page == Page::Main)
        content_ = main_ = new MainPage(area, workspace_, form_, formChanged_);
    else if (page == Page::Setup)
        content_ = new SetupPage(area, workspace_.session(), [this] { show(Page::Main); });
    else
        content_ = new ReportPage(area, workspace_);
    addView(content_);
    setup_->setText(page == Page::Setup ? "Zurück" : "Verbindung");
    report_->setText(page == Page::Report ? "Zurück" : "Was teilt diese DAW?");
    update();
}

void Panel::update() {
    setLabel(*status_, statusText(workspace_.session().state()));
    if (main_)
        main_->update();
    else
        workspace_.poll();
}

} // namespace bridge
