#include "panel/setup_page.h"

#include "panel/theme.h"

#include <vstgui/lib/cclipboard.h>

namespace bridge {

using namespace VSTGUI;

namespace {

constexpr double kMargin = 14;
constexpr auto kSteps = "1. In Music Generator „Einstellungen → MCP“ öffnen und den Dienst für „diesen Rechner“ "
                        "einschalten.\n\n"
                        "2. Dort die HTTP-Client-Konfiguration kopieren.\n\n"
                        "3. Hier einfügen. Die Bridge merkt sich Adresse und Schlüssel in einer Datei, die nur "
                        "dein Benutzer lesen kann. Im DAW-Projekt landet der Schlüssel nicht.";

} // namespace

SetupPage::SetupPage(const CRect& size, Session& session, std::function<void()> connected)
    : CViewContainer(size), session_(session), connected_(std::move(connected)) {
    setTransparency(true);
    const double width = getWidth() - 2 * kMargin;
    addView(makeLabel(CRect(CPoint(kMargin, 0), CPoint(width, 24)), "Verbindung", theme::kText, 15, true));
    addView(makeParagraph(CRect(CPoint(kMargin, 32), CPoint(width, 170)), kSteps, theme::kText));
    addView(new Button(CRect(CPoint(kMargin, 212), CPoint(width, 40)), "Kopierte Verbindung einfügen",
                       Button::Style::Primary, [this] { paste(); }));
    problem_ = makeParagraph(CRect(CPoint(kMargin, 262), CPoint(width, 80)), "", theme::kError);
    addView(problem_);
}

/// The key goes from the clipboard straight into the private file and is never shown.
void SetupPage::paste() {
    try {
        auto text = CClipboard::getString();
        session_.connect(text ? text->getString() : std::string());
    } catch (const std::exception& error) {
        setLabel(*problem_, error.what());
        return;
    }
    const auto connected = connected_;
    connected();
}

} // namespace bridge
