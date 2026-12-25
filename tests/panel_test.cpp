#include "ara_fixture.h"
#include "desktop_stub.h"
#include "fake_app.h"

#include "panel/panel.h"
#include "panel/plain_workspace.h"
#include "platform/user_folders.h"

#include <vstgui/lib/coffscreencontext.h>
#include <vstgui/lib/platform/platformfactory.h>
#include <vstgui/lib/vstguiinit.h>

#include <CoreFoundation/CoreFoundation.h>

#include <fstream>

// Draws every page into an image, without opening a window.

using namespace bridge;
using namespace VSTGUI;

namespace {

bool save(Panel& panel, const std::filesystem::path& file) {
    const auto bitmap = renderBitmapOffscreen(CPoint(kPanelWidth, kPanelHeight), 2, [&](CDrawContext& context) {
        panel.drawRect(&context, panel.getViewSize());
    });
    const auto png = getPlatformFactory().createBitmapMemoryPNGRepresentation(bitmap->getPlatformBitmap());
    std::ofstream(file, std::ios::binary).write(reinterpret_cast<const char*>(png.data()),
                                                static_cast<std::streamsize>(png.size()));
    std::printf("%s: %zu bytes\n", file.c_str(), png.size());
    return png.size() > 10000;
}

bool drawPages(Workspace& workspace, const std::string& name, const std::filesystem::path& folder) {
    Form form{"Treibende Bassline mit offenem Hi-Hat und warmem Pad, nach acht Takten mehr Energie",
              "Synthwave, warm, 80er", true, ""};
    const auto panel = makeOwned<Panel>(workspace, form, [] {});
    bool good = true;
    for (const auto& [page, suffix] : {std::pair{Panel::Page::Main, "main"}, {Panel::Page::Setup, "setup"},
                                       {Panel::Page::Report, "report"}}) {
        panel->show(page);
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        panel->update();
        good = save(*panel, folder / (name + "-" + suffix + ".png")) && good;
    }
    return good;
}

void settle(Workspace& workspace) {
    for (int step = 0; step < 500 && workspace.session().state().busy; ++step)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    workspace.poll();
}

/// Press and release the left button, as the DAW window would report it.
void click(Panel& panel, double x, double y) {
    const CPoint where(x, y);
    MouseDownEvent down(where, MouseButton::Left);
    panel.dispatchEvent(down);
    MouseUpEvent up(where, MouseButton::Left);
    panel.dispatchEvent(up);
}

/// Buttons that replace their own page or list must survive their own click.
bool clicksWork(Workspace& workspace) {
    Form form;
    form.prompt = "Bass";
    int changes = 0;
    const auto panel = makeOwned<Panel>(workspace, form, [&] { ++changes; });
    const auto frame = makeOwned<CFrame>(CRect(0, 0, kPanelWidth, kPanelHeight), nullptr);
    panel->attached(frame);
    const auto expect = [](bool holds, const char* what) {
        if (!holds)
            std::printf("click failed: %s\n", what);
        return holds;
    };
    const auto activeRow = [&] {
        const auto rows = workspace.takes();
        return std::find_if(rows.begin(), rows.end(), [](const TakeRow& row) { return row.active; }) - rows.begin();
    };
    const double list = 64 + 394 + 4 + 14;
    click(*panel, 60, 64 + 240);
    bool good = expect(changes == 1 && !form.instrumental, "instrumental");
    click(*panel, 60, list);
    good = expect(activeRow() == static_cast<long>(workspace.takes().size()), "original") && good;
    click(*panel, 60, list + 3 * 28);
    good = expect(activeRow() == 2, "third song") && good;
    for (const double link : {300.0, 60.0, 60.0})
        click(*panel, link, kPanelHeight - 16);
    const auto before = workspace.takes().size();
    click(*panel, kPanelWidth / 2, 64 + 286);
    good = expect(workspace.session().state().busy, "generate") && good;
    settle(workspace);
    good = expect(workspace.takes().size() == before + 1, "new song") && good;
    panel->removed(frame);
    return good;
}

} // namespace

int main(int count, char** arguments) {
    if (count != 2)
        return 2;
    const std::filesystem::path folder = arguments[1];
    std::filesystem::create_directories(folder);
    VSTGUI::init(CFBundleGetMainBundle());
    bool good = true;
    {
        FakeApp app;
        app.songFile = testFolder() / "song.wav";
        writeWav(app.songFile, 48000, 96000, 0.2f);
        Transport transport;
        PlainWorkspace plain(userFolders(), transport, [] {});
        good = drawPages(plain, "plain", folder);

        AraProject project;
        project.shareMusic();
        project.select(project.first);
        project.workspace().session().connect(app.configuration());
        for (int song = 0; song < 3; ++song) {
            Form form;
            form.prompt = "Bass";
            project.workspace().generate(form);
            settle(project.workspace());
        }
        project.workspace().choose(1);
        std::filesystem::remove(project.workspace().takes().at(0).file);
        good = drawPages(project.workspace(), "ara", folder) && good;
        good = clicksWork(project.workspace()) && good;
    }
    VSTGUI::exit();
    return good ? 0 : 1;
}
