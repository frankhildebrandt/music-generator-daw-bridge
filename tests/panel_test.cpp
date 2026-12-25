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
    }
    VSTGUI::exit();
    return good ? 0 : 1;
}
