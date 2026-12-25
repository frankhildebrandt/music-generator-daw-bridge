#pragma once

#include "panel/panel.h"

#include <public.sdk/source/vst/vstguieditor.h>

namespace bridge {

class BridgePlugin;

/// Puts the panel into the window of the DAW and keeps it up to date.
class PluginEditor : public Steinberg::Vst::VSTGUIEditor {
public:
    explicit PluginEditor(BridgePlugin& plugin);

    bool PLUGIN_API open(void* parent, const VSTGUI::PlatformType& platform) override;
    void PLUGIN_API close() override;
    VSTGUI::CMessageResult notify(VSTGUI::CBaseObject* sender, const char* message) override;

private:
    BridgePlugin& plugin_;
    Panel* panel_ = nullptr;
};

} // namespace bridge
