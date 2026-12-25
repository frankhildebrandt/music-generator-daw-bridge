#include "vst3/plugin_editor.h"

#include "vst3/bridge_plugin.h"

namespace bridge {

using namespace VSTGUI;

namespace {

constexpr int kUpdateInterval = 250;

Steinberg::ViewRect panelSize() {
    return {0, 0, static_cast<Steinberg::int32>(kPanelWidth), static_cast<Steinberg::int32>(kPanelHeight)};
}

} // namespace

PluginEditor::PluginEditor(BridgePlugin& plugin) : VSTGUIEditor(&plugin), plugin_(plugin) {
    auto size = panelSize();
    setRect(size);
    setIdleRate(kUpdateInterval);
}

bool PLUGIN_API PluginEditor::open(void* parent, const PlatformType& platform) {
    frame = new CFrame(CRect(0, 0, kPanelWidth, kPanelHeight), this);
    plugin_.setEditorOpen(true);
    panel_ = new Panel(plugin_.workspace(), plugin_.form(), [this] { plugin_.changed(); });
    frame->addView(panel_);
    if (frame->open(parent, platform))
        return true;
    close();
    return false;
}

void PLUGIN_API PluginEditor::close() {
    if (!frame)
        return;
    panel_ = nullptr;
    frame->forget();
    frame = nullptr;
    plugin_.setEditorOpen(false);
}

CMessageResult PluginEditor::notify(CBaseObject* sender, const char* message) {
    if (message == CVSTGUITimer::kMsgTimer && panel_)
        panel_->update();
    return VSTGUIEditor::notify(sender, message);
}

} // namespace bridge
