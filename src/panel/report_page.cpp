#include "panel/report_page.h"

#include "panel/theme.h"
#include "platform/desktop.h"
#include "version.h"

#include <vstgui/lib/cclipboard.h>

namespace bridge {

using namespace VSTGUI;

namespace {

constexpr double kMargin = 14;

} // namespace

ReportPage::ReportPage(const CRect& size, Workspace& workspace)
    : CViewContainer(size),
      text_("DAW: " + hostProgram() + "\nBridge: " + kVersion + "\n" + workspace.report()) {
    setTransparency(true);
    const double width = getWidth() - 2 * kMargin;
    addView(makeLabel(CRect(CPoint(kMargin, 0), CPoint(width, 24)), "Was teilt diese DAW?", theme::kText, 15, true));
    addView(makeParagraph(CRect(CPoint(kMargin, 28), CPoint(width, 34)),
                          "Ohne Audio, Namen, Pfade und Schlüssel. Nichts davon wird gesendet.", theme::kMuted, 11));
    addView(new Card(CRect(CPoint(kMargin, 64), CPoint(width, getHeight() - 116))));
    addView(makeParagraph(CRect(CPoint(kMargin + 8, 70), CPoint(width - 16, getHeight() - 128)), text_,
                          theme::kText, 11));
    copy_ = new Button(CRect(CPoint(kMargin, getHeight() - 44), CPoint(width, 34)), "Kopieren",
                       Button::Style::Secondary, [this] {
                           CClipboard::setString(text_.c_str());
                           copy_->setText("Kopiert");
                       });
    addView(copy_);
}

} // namespace bridge
