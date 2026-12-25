#include "vst3/bridge_plugin.h"

#include "panel/form_json.h"
#include "platform/user_folders.h"
#include "vst3/plugin_editor.h"
#include "vst3/transport_reader.h"

#include <pluginterfaces/base/ibstream.h>
#include <public.sdk/source/vst/utility/stringconvert.h>

#include <algorithm>

namespace bridge {

using namespace Steinberg;

namespace {

constexpr size_t kLargestState = 4 << 20;

std::string readAll(IBStream& stream) {
    std::string text;
    char part[4096];
    for (int32 read = 0; stream.read(part, sizeof part, &read) == kResultOk && read > 0; read = 0) {
        text.append(part, static_cast<size_t>(read));
        if (text.size() > kLargestState)
            throw std::length_error("state too large");
    }
    return text;
}

/// Without ARA the track sounds as if the plug-in were not there.
void passThrough(Vst::ProcessData& data) noexcept {
    auto& output = data.outputs[0];
    for (int32 channel = 0; channel < output.numChannels; ++channel) {
        const bool hasInput = data.numInputs > 0 && channel < data.inputs[0].numChannels;
        float* const target = output.channelBuffers32[channel];
        if (!hasInput)
            std::fill_n(target, data.numSamples, 0.0f);
        else if (target != data.inputs[0].channelBuffers32[channel])
            std::copy_n(data.inputs[0].channelBuffers32[channel], data.numSamples, target);
    }
    output.silenceFlags = data.numInputs > 0 ? data.inputs[0].silenceFlags : 0;
}

} // namespace

const FUID BridgePlugin::kId(0x6D2B8C1E, 0x4F0A4E57, 0x9A3D71C5, 0x2E84B6F9);

FUnknown* BridgePlugin::create(void*) {
    return static_cast<IAudioProcessor*>(new BridgePlugin);
}

BridgePlugin::BridgePlugin() : plain_(userFolders(), transport_, [this] { changed(); }) {
    processContextRequirements.needTempo().needTimeSignature().needCycleMusic().needChord().needTransportState();
}

void BridgePlugin::setEditorOpen(bool open) {
    if (auto* const view = extension_.getEditorView())
        view->setEditorOpen(open);
}

tresult PLUGIN_API BridgePlugin::initialize(FUnknown* context) {
    const auto result = SingleComponentEffect::initialize(context);
    if (result != kResultOk)
        return result;
    addAudioInput(STR16("Input"), Vst::SpeakerArr::kStereo);
    addAudioOutput(STR16("Output"), Vst::SpeakerArr::kStereo);
    return kResultOk;
}

tresult PLUGIN_API BridgePlugin::setBusArrangements(Vst::SpeakerArrangement* inputs, int32 inputCount,
                                                    Vst::SpeakerArrangement* outputs, int32 outputCount) {
    if (inputCount != 1 || outputCount != 1 || inputs[0] != outputs[0] ||
        Vst::SpeakerArr::getChannelCount(outputs[0]) == 0)
        return kResultFalse;
    return SingleComponentEffect::setBusArrangements(inputs, inputCount, outputs, outputCount);
}

tresult PLUGIN_API BridgePlugin::setActive(TBool active) {
    if (auto* const renderer = extension_.getPlaybackRenderer<BridgeRenderer>(); renderer && active)
        renderer->prepare(processSetup.sampleRate);
    return SingleComponentEffect::setActive(active);
}

tresult PLUGIN_API BridgePlugin::process(Vst::ProcessData& data) {
    if (data.processContext)
        readTransport(*data.processContext, transport_);
    if (data.numOutputs == 0 || data.numSamples == 0)
        return kResultOk;
    auto* const renderer = extension_.getPlaybackRenderer<BridgeRenderer>();
    if (!renderer || !data.processContext) {
        passThrough(data);
        return kResultOk;
    }
    const auto& context = *data.processContext;
    renderer->render(data.outputs[0].channelBuffers32, data.outputs[0].numChannels, context.projectTimeSamples,
                     data.numSamples, (context.state & Vst::ProcessContext::kPlaying) != 0);
    data.outputs[0].silenceFlags = 0;
    return kResultOk;
}

/// Holds the form and songs made without ARA. The connection is never part of a project.
tresult PLUGIN_API BridgePlugin::getState(IBStream* stream) {
    if (!stream)
        return kInvalidArgument;
    plain_.poll();
    const auto text = nlohmann::json{{"form", form_}, {"takes", plain_.savedTakes()}}.dump(
        -1, ' ', false, nlohmann::json::error_handler_t::replace);
    return stream->write(const_cast<char*>(text.data()), static_cast<int32>(text.size()));
}

tresult PLUGIN_API BridgePlugin::setState(IBStream* stream) {
    if (!stream)
        return kInvalidArgument;
    try {
        const auto text = readAll(*stream);
        if (text.empty())
            return kResultOk;
        const auto state = nlohmann::json::parse(text);
        form_ = state.value("form", Form{});
        plain_.restoreTakes(state.value("takes", std::vector<Take>{}));
        return kResultOk;
    } catch (const std::exception&) {
        return kResultFalse;
    }
}

IPlugView* PLUGIN_API BridgePlugin::createView(FIDString name) {
    return FIDStringsEqual(name, Vst::ViewType::kEditor) ? new PluginEditor(*this) : nullptr;
}

tresult PLUGIN_API BridgePlugin::setChannelContextInfos(Vst::IAttributeList* list) {
    Vst::String128 name{};
    if (list && list->getString(Vst::ChannelContext::kChannelNameKey, name, sizeof name) == kResultOk)
        plain_.setTrackName(Vst::StringConvert::convert(name));
    return kResultOk;
}

/// Only ARA 1 hosts call this, and ARA 1 is not supported.
const ARA::ARAPlugInExtensionInstance* PLUGIN_API
BridgePlugin::bindToDocumentController(ARA::ARADocumentControllerRef) {
    return nullptr;
}

const ARA::ARAPlugInExtensionInstance* PLUGIN_API BridgePlugin::bindToDocumentControllerWithRoles(
    ARA::ARADocumentControllerRef document, ARA::ARAPlugInInstanceRoleFlags knownRoles,
    ARA::ARAPlugInInstanceRoleFlags assignedRoles) {
    const auto* const instance = extension_.bindToARA(document, knownRoles, assignedRoles);
    if (instance)
        ara_ = std::make_unique<AraWorkspace>(*extension_.getDocumentController<BridgeDocument>(),
                                              extension_.getPlaybackRenderer<BridgeRenderer>(),
                                              extension_.getEditorView<BridgeView>(), transport_);
    return instance;
}

} // namespace bridge
