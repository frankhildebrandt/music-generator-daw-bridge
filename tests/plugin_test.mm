#import <AppKit/AppKit.h>

#include "check.h"

#include <pluginterfaces/gui/iplugview.h>
#include <pluginterfaces/vst/ivstaudioprocessor.h>
#include <pluginterfaces/vst/ivstcomponent.h>
#include <pluginterfaces/vst/ivsteditcontroller.h>
#include <pluginterfaces/vst/ivstprocesscontext.h>
#include <public.sdk/source/common/memorystream.h>
#include <public.sdk/source/vst/hosting/hostclasses.h>
#include <public.sdk/source/vst/hosting/module.h>
#include <public.sdk/source/vst/hosting/plugprovider.h>

#include <algorithm>
#include <vector>

// Loads the finished plug-in file as a normal effect. Its view gets a parent without a window, so nothing shows up.

using namespace Steinberg;

namespace {

std::string pluginPath;

struct Loaded {
    Loaded() {
        std::string problem;
        module = VST3::Hosting::Module::create(pluginPath, problem);
        if (!module)
            throw std::runtime_error(problem);
        for (const auto& info : module->getFactory().classInfos())
            if (info.category() == kVstAudioEffectClass)
                component = module->getFactory().createInstance<Vst::IComponent>(info.ID());
        if (!component || component->initialize(&host) != kResultOk)
            throw std::runtime_error("plug-in could not be created");
        processor = FUnknownPtr<Vst::IAudioProcessor>(component);
        controller = FUnknownPtr<Vst::IEditController>(component);
    }
    ~Loaded() { component->terminate(); }

    Vst::HostApplication host;
    VST3::Hosting::Module::Ptr module;
    IPtr<Vst::IComponent> component;
    FUnknownPtr<Vst::IAudioProcessor> processor{nullptr};
    FUnknownPtr<Vst::IEditController> controller{nullptr};
};

std::string save(Loaded& plugin) {
    MemoryStream stream;
    CHECK(plugin.component->getState(&stream) == kResultOk);
    return {stream.getData(), static_cast<size_t>(stream.getSize())};
}

} // namespace

TEST("passes audio through without ARA") {
    Loaded plugin;
    Vst::ProcessSetup setup{Vst::kRealtime, Vst::kSample32, 64, 48000};
    CHECK(plugin.processor->setupProcessing(setup) == kResultOk);
    CHECK(plugin.component->setActive(true) == kResultOk);
    std::vector<float> input(64, 0.5f), left(64), right(64);
    float* inputs[]{input.data(), input.data()};
    float* outputs[]{left.data(), right.data()};
    Vst::AudioBusBuffers in, out;
    in.numChannels = out.numChannels = 2;
    in.channelBuffers32 = inputs;
    out.channelBuffers32 = outputs;
    Vst::ProcessContext context{};
    context.state = Vst::ProcessContext::kTempoValid | Vst::ProcessContext::kPlaying;
    context.tempo = 93;
    Vst::ProcessData data;
    data.numSamples = 64;
    data.numInputs = data.numOutputs = 1;
    data.inputs = &in;
    data.outputs = &out;
    data.processContext = &context;
    CHECK(plugin.processor->process(data) == kResultOk);
    CHECK(left == input && right == input);
    data.processContext = nullptr;
    CHECK(plugin.processor->process(data) == kResultOk);
    CHECK(plugin.component->setActive(false) == kResultOk);
} END_TEST

TEST("restores its form and refuses damaged data") {
    const std::string state = R"({"form":{"prompt":"Bäss","style":"Dub","instrumental":false,"seconds":"12"},"takes":[]})";
    Loaded plugin;
    MemoryStream good(const_cast<char*>(state.data()), static_cast<TSize>(state.size()));
    CHECK(plugin.component->setState(&good) == kResultOk);
    const auto saved = save(plugin);
    for (const auto* const part : {"Bäss", "Dub", "\"instrumental\":false", "\"seconds\":\"12\""})
        CHECK(saved.find(part) != std::string::npos);
    MemoryStream damaged(const_cast<char*>("{\"form\":"), 8);
    CHECK(plugin.component->setState(&damaged) != kResultOk);
    CHECK(save(plugin) == saved);
} END_TEST

TEST("opens, updates and closes its window repeatedly") {
    Loaded plugin;
    @autoreleasepool {
        NSView* const parent = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 380, 640)];
        for (int round = 0; round < 3; ++round) {
            const auto view = owned(plugin.controller->createView(Vst::ViewType::kEditor));
            CHECK(view && view->isPlatformTypeSupported(kPlatformTypeNSView) == kResultTrue);
            ViewRect size;
            CHECK(view->getSize(&size) == kResultOk && size.getWidth() == 380 && size.getHeight() == 640);
            CHECK(view->attached((__bridge void*)parent, kPlatformTypeNSView) == kResultOk);
            CHECK(parent.subviews.count == 1);
            [NSRunLoop.mainRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.6]];
            CHECK(view->removed() == kResultOk);
            CHECK(parent.subviews.count == 0);
        }
    }
} END_TEST

int main(int count, char** arguments) {
    if (count != 2)
        return 2;
    pluginPath = arguments[1];
    return check::runAll();
}
