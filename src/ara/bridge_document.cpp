#include "ara/bridge_document.h"

#include "ara/bridge_renderer.h"
#include "ara/bridge_source.h"
#include "ara/bridge_view.h"
#include "platform/user_folders.h"
#include "version.h"

namespace bridge {

using namespace ARA::PlugIn;

namespace {

/// Identifies the format of the saved takes. A new format gets a new ID and lists this one as compatible.
constexpr auto kArchiveId = "de.rabbitfire.musicgenerator.dawbridge.archive.1";

class BridgeFactoryConfig : public FactoryConfig {
public:
    ARA::ARAAPIGeneration getHighestSupportedApiGeneration() const noexcept override {
        return ARA::kARAAPIGeneration_2_3_Final;
    }
    const char* getFactoryID() const noexcept override { return "de.rabbitfire.musicgenerator.dawbridge"; }
    const char* getPlugInName() const noexcept override { return kPlugInName; }
    const char* getManufacturerName() const noexcept override { return kManufacturer; }
    const char* getInformationURL() const noexcept override { return kWebsite; }
    const char* getVersion() const noexcept override { return kVersion; }
    const char* getDocumentArchiveID() const noexcept override { return kArchiveId; }
};

std::string readArchive(const HostArchiveReader& reader) {
    std::string text(reader.getArchiveSize(), '\0');
    if (!reader.readBytesFromArchive(0, text.size(), reinterpret_cast<ARA::ARAByte*>(text.data())))
        throw std::runtime_error("archive not readable");
    return text;
}

} // namespace

const ARA::ARAFactory* araFactory() {
    return PlugInEntry::getPlugInEntry<BridgeFactoryConfig, BridgeDocument>()->getFactory();
}

BridgeDocument::BridgeDocument(const PlugInEntry* entry, const ARA::ARADocumentControllerHostInstance* host)
    : DocumentController(entry, host), session_(userFolders()) {}

// Takes

/// A song whose clip is gone is kept with the project instead of being dropped.
void BridgeDocument::collectFinished() noexcept {
    if (isHostEditingDocument() || !getDocument())
        return;
    for (auto& song : session_.takeFinished()) {
        if (auto* const modification = findModification(song.modification)) {
            modification->add(std::move(song.take));
            soundChanged(*modification);
        } else {
            loose_.push_back(std::move(song.take));
            notifyDocumentDataChanged();
        }
    }
}

void BridgeDocument::choose(BridgeModification& modification, int take) {
    modification.choose(take);
    soundChanged(modification);
}

BridgeModification* BridgeDocument::findModification(const std::string& persistentId) const {
    for (const auto* const source : getDocument()->getAudioSources())
        for (auto* const modification : source->getAudioModifications<BridgeModification>())
            if (modification->getPersistentID() == persistentId)
                return modification;
    return nullptr;
}

/// Play the change and tell the DAW, which marks the project as changed and redraws the clip.
void BridgeDocument::soundChanged(BridgeModification& modification) {
    rebuildRenderers();
    notifyAudioModificationContentChanged(&modification, ARA::ContentUpdateScopes::samplesAreAffected());
    for (auto* const region : modification.getPlaybackRegions())
        notifyPlaybackRegionContentChanged(region, ARA::ContentUpdateScopes::samplesAreAffected());
}

void BridgeDocument::rebuildRenderers() {
    for (auto* const renderer : getPlaybackRenderers<BridgeRenderer>())
        renderer->rebuild();
}

// Editing

void BridgeDocument::didEndEditing() noexcept {
    rebuildRenderers();
}

/// The copied samples no longer fit when the DAW changes their format.
void BridgeDocument::willUpdateAudioSourceProperties(
    AudioSource* source, PropertiesPtr<ARA::ARAAudioSourceProperties> properties) noexcept {
    if (properties->sampleCount != source->getSampleCount() || properties->sampleRate != source->getSampleRate() ||
        properties->channelCount != source->getChannelCount())
        static_cast<BridgeSource*>(source)->forgetAudio();
}

void BridgeDocument::doUpdateAudioSourceContent(AudioSource* source, const ARA::ARAContentTimeRange*,
                                                ARA::ContentUpdateScopes scopes) noexcept {
    if (scopes.affectSamples())
        static_cast<BridgeSource*>(source)->forgetAudio();
}

void BridgeDocument::didEnableAudioSourceSamplesAccess(AudioSource*, bool enable) noexcept {
    if (enable && !isHostEditingDocument())
        rebuildRenderers();
}

bool BridgeDocument::doIsAudioModificationPreservingAudioSourceSignal(AudioModification* modification) noexcept {
    return !static_cast<BridgeModification*>(modification)->activeTake();
}

// Saving

bool BridgeDocument::doStoreObjectsToArchive(HostArchiveWriter* writer, const StoreObjectsFilter* filter) noexcept {
    collectFinished();
    try {
        auto modifications = nlohmann::json::object();
        for (const auto* const modification : filter->getAudioModificationsToStore<BridgeModification>())
            modifications[modification->getPersistentID()] = modification->save();
        nlohmann::json archive{{"modifications", modifications}};
        if (filter->shouldStoreDocumentData())
            archive["loose"] = loose_;
        const auto text = archive.dump();
        return writer->writeBytesToArchive(0, text.size(), reinterpret_cast<const ARA::ARAByte*>(text.data()));
    } catch (const std::exception&) {
        return false;
    }
}

bool BridgeDocument::doRestoreObjectsFromArchive(HostArchiveReader* reader,
                                                 const RestoreObjectsFilter* filter) noexcept {
    try {
        const auto archive = nlohmann::json::parse(readArchive(*reader));
        for (const auto& [id, state] : archive.at("modifications").items())
            if (auto* const modification =
                    filter->getAudioModificationToRestoreStateWithID<BridgeModification>(id.c_str()))
                modification->restore(state);
        if (filter->shouldRestoreDocumentData() && archive.contains("loose"))
            loose_ = archive["loose"].get<std::vector<Take>>();
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

// Object creation

Document* BridgeDocument::doCreateDocument() noexcept {
    return new Document(this);
}

MusicalContext* BridgeDocument::doCreateMusicalContext(Document* document,
                                                       ARA::ARAMusicalContextHostRef host) noexcept {
    return new MusicalContext(document, host);
}

RegionSequence* BridgeDocument::doCreateRegionSequence(Document* document,
                                                       ARA::ARARegionSequenceHostRef host) noexcept {
    return new RegionSequence(document, host);
}

AudioSource* BridgeDocument::doCreateAudioSource(Document* document, ARA::ARAAudioSourceHostRef host) noexcept {
    return new BridgeSource(document, host);
}

AudioModification* BridgeDocument::doCreateAudioModification(AudioSource* source,
                                                             ARA::ARAAudioModificationHostRef host,
                                                             const AudioModification* original) noexcept {
    return new BridgeModification(source, host, original);
}

PlaybackRegion* BridgeDocument::doCreatePlaybackRegion(AudioModification* modification,
                                                       ARA::ARAPlaybackRegionHostRef host) noexcept {
    return new PlaybackRegion(modification, host);
}

PlaybackRenderer* BridgeDocument::doCreatePlaybackRenderer() noexcept {
    return new BridgeRenderer(this);
}

EditorRenderer* BridgeDocument::doCreateEditorRenderer() noexcept {
    return new EditorRenderer(this);
}

EditorView* BridgeDocument::doCreateEditorView() noexcept {
    return new BridgeView(this);
}

} // namespace bridge
