#pragma once

#include "ara/ara_workspace.h"
#include "panel/plain_workspace.h"

#include <ARA_API/ARAVST3.h>
#include <pluginterfaces/vst/ivstchannelcontextinfo.h>
#include <public.sdk/source/vst/vstsinglecomponenteffect.h>

#include <memory>

namespace bridge {

/// The VST3 effect. Passes audio through, or plays the clips of the project once a DAW binds it to ARA.
class BridgePlugin : public Steinberg::Vst::SingleComponentEffect,
                     public Steinberg::Vst::ChannelContext::IInfoListener,
                     public ARA::IPlugInEntryPoint,
                     public ARA::IPlugInEntryPoint2 {
public:
    static const Steinberg::FUID kId;
    static Steinberg::FUnknown* create(void*);

    BridgePlugin();

    Workspace& workspace() { return ara_ ? static_cast<Workspace&>(*ara_) : plain_; }
    Form& form() { return form_; }
    /// Tell the DAW that the project has unsaved changes.
    void changed() { setDirty(true); }
    /// ARA shares the selection with open windows only.
    void setEditorOpen(bool open);

    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) override;
    Steinberg::tresult PLUGIN_API setBusArrangements(Steinberg::Vst::SpeakerArrangement* inputs,
                                                     Steinberg::int32 inputCount,
                                                     Steinberg::Vst::SpeakerArrangement* outputs,
                                                     Steinberg::int32 outputCount) override;
    Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool active) override;
    Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data) override;
    Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* stream) override;
    Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* stream) override;
    Steinberg::IPlugView* PLUGIN_API createView(Steinberg::FIDString name) override;

    Steinberg::tresult PLUGIN_API setChannelContextInfos(Steinberg::Vst::IAttributeList* list) override;

    const ARA::ARAFactory* PLUGIN_API getFactory() override { return araFactory(); }
    const ARA::ARAPlugInExtensionInstance* PLUGIN_API
    bindToDocumentController(ARA::ARADocumentControllerRef document) override;
    const ARA::ARAPlugInExtensionInstance* PLUGIN_API
    bindToDocumentControllerWithRoles(ARA::ARADocumentControllerRef document,
                                      ARA::ARAPlugInInstanceRoleFlags knownRoles,
                                      ARA::ARAPlugInInstanceRoleFlags assignedRoles) override;

    OBJ_METHODS(BridgePlugin, SingleComponentEffect)
    DEFINE_INTERFACES
        DEF_INTERFACE(Steinberg::Vst::ChannelContext::IInfoListener)
        DEF_INTERFACE(ARA::IPlugInEntryPoint)
        DEF_INTERFACE(ARA::IPlugInEntryPoint2)
    END_DEFINE_INTERFACES(SingleComponentEffect)
    REFCOUNT_METHODS(SingleComponentEffect)

private:
    Form form_;
    Transport transport_;
    PlainWorkspace plain_;
    ARA::PlugIn::PlugInExtension extension_;
    std::unique_ptr<AraWorkspace> ara_;
};

} // namespace bridge
