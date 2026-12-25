#include "ara_fixture.h"

using namespace bridge;

namespace {

constexpr auto kRoles = ARA::kARAPlaybackRendererRole | ARA::kARAEditorRendererRole | ARA::kARAEditorViewRole;

/// Connects the test host to the plug-in code of this program instead of a plug-in file.
class LinkedEntry : public PlugInEntry {
public:
    LinkedEntry() : PlugInEntry("linked bridge") {
        validateAndSetFactory(araFactory());
        static ARA::ARAAssertFunction assertFunction = &ARA::ARAInterfaceAssert;
        initializeARA(&assertFunction);
    }
    ~LinkedEntry() override { uninitializeARA(); }

    std::unique_ptr<PlugInInstance> createPlugInInstance() override { return nullptr; }
};

} // namespace

AraProject::AraProject() : entry_(std::make_unique<LinkedEntry>()) {
    document_ = host_.addDocument("Projekt", entry_.get());
    auto& control = controller();
    control.beginEditing();
    context_ = host_.addMusicalContext(document_, "Takt", {1, 0, 0});
    auto* const track = host_.addRegionSequence(document_, "Gitarre", context_, {0, 1, 0});
    auto* const source = host_.addAudioSource(document_, &file_, "source");
    modification = host_.addAudioModification(document_, source, "Aufnahme", "modification");
    const auto none = ARA::kARAPlaybackTransformationNoChanges;
    first = host_.addPlaybackRegion(document_, modification, none, 0, 5, 2, 5, track, "Strophe", {0, 0, 1});
    second = host_.addPlaybackRegion(document_, modification, none, 1, 3, 10, 3, track, "Refrain", {0, 0, 1});
    control.endEditing();
    control.enableAudioSourceSamplesAccess(source, true);

    extension_ = std::make_unique<ARA::PlugIn::PlugInExtension>();
    instance_ = extension_->bindToARA(control.getDocumentController()->getRef(), kRoles, kRoles);
    extension_->getEditorView()->setEditorOpen(true);
    ARA::Host::PlaybackRenderer renderer(instance_);
    renderer.addPlaybackRegion(control.getRef(first));
    renderer.addPlaybackRegion(control.getRef(second));
    extension_->getPlaybackRenderer<BridgeRenderer>()->prepare(48000);
    workspace_ = std::make_unique<AraWorkspace>(*extension_->getDocumentController<BridgeDocument>(),
                                                extension_->getPlaybackRenderer<BridgeRenderer>(),
                                                extension_->getEditorView<BridgeView>(), transport_);
}

AraProject::~AraProject() {
    workspace_.reset();
    ARA::Host::PlaybackRenderer renderer(instance_);
    for (auto* const region : {first, second})
        renderer.removePlaybackRegion(controller().getRef(region));
    extension_.reset();
    host_.destroyDocument(document_);
}

void AraProject::shareMusic() {
    context_->setTempoEntries({{0, 0}, {4, 8}, {5, 9}});
    context_->setBarSignatures({{3, 4, 0}});
    ARA::ARAContentKeySignature minor{3, {}, nullptr, 0};
    for (const int step : {0, 2, 3, 5, 7, 8, 10})
        minor.intervals[step] = ARA::kARAKeySignatureIntervalUsed;
    context_->setKeySignatures({minor});
    ARA::ARAContentChord a{3, 3, {}, "Am", 0};
    ARA::ARAContentChord f{-1, -1, {}, "F", 6};
    a.intervals[0] = a.intervals[3] = a.intervals[7] = 1;
    f.intervals[0] = f.intervals[4] = f.intervals[7] = 1;
    context_->setChords({a, f});
    controller().beginEditing();
    controller().updateMusicalContextContent(context_, nullptr, ARA::ContentUpdateScopes::everythingIsAffected());
    controller().endEditing();
}

void AraProject::select(PlaybackRegion* region, const ARA::ARAContentTimeRange* range) {
    std::vector<ARA::ARAPlaybackRegionRef> regions;
    if (region)
        regions.push_back(controller().getRef(region));
    const ARA::SizedStruct<ARA_STRUCT_MEMBER(ARAViewSelection, timeRange)> selection{
        regions.size(), regions.data(), 0U, nullptr, range};
    ARA::Host::EditorView(instance_).notifySelection(&selection);
}

std::vector<float> AraProject::render(int64_t position, int count, bool playing) {
    std::vector<float> left(static_cast<size_t>(count)), right(left);
    float* const output[]{left.data(), right.data()};
    extension_->getPlaybackRenderer<BridgeRenderer>()->render(output, 2, position, count, playing);
    return left;
}
