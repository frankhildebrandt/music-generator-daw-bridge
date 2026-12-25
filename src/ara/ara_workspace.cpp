#include "ara/ara_workspace.h"

#include "ara/bridge_source.h"
#include "ara/music_reader.h"
#include "panel/text.h"

#include <algorithm>

namespace bridge {

using namespace ARA::PlugIn;

namespace {

std::string nameOf(const OptionalProperty<ARA::ARAUtf8String>& name) {
    return name ? static_cast<const char*>(name) : "";
}

template <typename Objects>
std::string countWithNames(const char* label, const Objects& objects) {
    const auto named = std::count_if(objects.begin(), objects.end(),
                                     [](const auto* object) { return !nameOf(object->getName()).empty(); });
    return std::string(label) + ": " + std::to_string(objects.size()) + ", davon " + std::to_string(named) +
           " mit Namen\n";
}

std::vector<PlaybackRegion*> allRegions(const Document& document) {
    std::vector<PlaybackRegion*> regions;
    for (const auto* const source : document.getAudioSources())
        for (const auto* const modification : source->getAudioModifications())
            regions.insert(regions.end(), modification->getPlaybackRegions().begin(),
                           modification->getPlaybackRegions().end());
    return regions;
}

std::string versionText(ARA::ARAAPIGeneration generation) {
    if (generation >= ARA::kARAAPIGeneration_2_3_Final)
        return "ARA 2.3";
    return generation == ARA::kARAAPIGeneration_2_X_Draft ? "ARA 2.x" : "ARA 2.0";
}

std::string describe(const Document& document) {
    return std::to_string(document.getRegionSequences().size()) + " Spuren, " +
           std::to_string(allRegions(document).size()) + " Clips sichtbar";
}

} // namespace

/// Only an open window receives the selection.
const ViewSelection* AraWorkspace::selection() const {
    return view_ && view_->selectionShared() ? &view_->getViewSelection() : nullptr;
}

/// The clips this instance plays, or all of them if it plays none.
std::vector<PlaybackRegion*> AraWorkspace::ownRegions() const {
    if (renderer_ && !renderer_->getPlaybackRegions().empty())
        return renderer_->getPlaybackRegions();
    return allRegions(*document_.getDocument());
}

/// The selection of the DAW wins. Without one it is the clip of this instance.
AraWorkspace::Span AraWorkspace::span() const {
    if (!document_.getDocument())
        return {};
    if (const auto* const selected = selection()) {
        if (const auto regions = selected->getEffectivePlaybackRegions(); !regions.empty()) {
            const auto& region = *regions.front();
            const auto range = selected->getEffectiveTimeRange();
            const double start = std::max(region.getStartInPlaybackTime(), range.start);
            const double end = std::min(region.getEndInPlaybackTime(), range.start + range.duration);
            if (end > start)
                return {&region, start, end};
            return {&region, region.getStartInPlaybackTime(), region.getEndInPlaybackTime()};
        }
    }
    const auto regions = ownRegions();
    if (regions.empty())
        return {};
    const auto& region = *regions[pick_ % regions.size()];
    return {&region, region.getStartInPlaybackTime(), region.getEndInPlaybackTime()};
}

HostView AraWorkspace::view() {
    const auto [region, start, end] = span();
    auto view = region ? HostView{} : transport_.view();
    if (document_.getDocument())
        view.scope = describe(*document_.getDocument());
    if (!region)
        return view;
    view.clip = nameOf(region->getEffectiveName());
    view.start = start;
    view.seconds = end - start;
    if (const auto* const track = region->getRegionSequence()) {
        view.track = nameOf(track->getName());
        readMusic(*track->getMusicalContext(), start, end, view);
    }
    const auto transport = transport_.view();
    view.bpm = view.bpm ? view.bpm : transport.bpm;
    view.meter = view.meter ? view.meter : transport.meter;
    return view;
}

Target AraWorkspace::target() {
    const auto [region, start, end] = span();
    if (!region)
        return {};
    return {region->getAudioModification()->getPersistentID(),
            region->getStartInAudioModificationTime() + start - region->getStartInPlaybackTime(), end - start};
}

std::vector<TakeRow> AraWorkspace::takes() {
    std::vector<TakeRow> rows;
    if (const auto* const region = span().region) {
        const auto& modification = *region->getAudioModification<BridgeModification>();
        for (const auto& take : modification.takes())
            rows.push_back({take->take().title, take->take().file, take == modification.activeTake(),
                            take->missing(), take->unreadable()});
        return rows;
    }
    for (const auto& take : document_.looseTakes())
        rows.push_back({take.title, take.file, false, !std::filesystem::exists(take.file)});
    return rows;
}

void AraWorkspace::choose(int take) {
    if (const auto* const region = span().region)
        document_.choose(*region->getAudioModification<BridgeModification>(), take);
}

bool AraWorkspace::needsClipChoice() {
    if (!document_.getDocument())
        return false;
    const auto* const selected = selection();
    return (!selected || selected->getEffectivePlaybackRegions().empty()) && ownRegions().size() > 1;
}

std::string AraWorkspace::report() {
    std::string text = "Betriebsart: " + versionText(document_.getUsedApiGeneration()) + "\n";
    if (const auto* const document = document_.getDocument()) {
        const auto& sources = document->getAudioSources<BridgeSource>();
        const auto readable = std::count_if(sources.begin(), sources.end(), [](const BridgeSource* source) {
            return source->isSampleAccessEnabled() && !source->readFailed();
        });
        text += countWithNames("Spuren", document->getRegionSequences()) +
                countWithNames("Clips", allRegions(*document)) +
                "Audioquellen: " + std::to_string(sources.size()) + ", davon " + std::to_string(readable) +
                " lesbar\n" + "Diesem Plug-in zugeordnete Clips: " +
                std::to_string(renderer_ ? renderer_->getPlaybackRegions().size() : 0) + "\n" +
                "Auswahl: " + yesNo(view_ && view_->selectionShared()) + "\n" +
                "Zeitbereich der Auswahl: " + yesNo(view_ && view_->timeRangeShared()) + "\n" +
                "Musikalische Kontexte: " + std::to_string(document->getMusicalContexts().size()) + "\n";
        for (const auto* const context : document->getMusicalContexts())
            text += reportMusic(*context);
    }
    return text + transport_.report();
}

} // namespace bridge
