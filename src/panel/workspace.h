#pragma once

#include "app/session.h"

#include <optional>
#include <string>
#include <vector>

namespace bridge {

/// What the DAW shares about the place a song is made for. Anything it does not share stays empty.
struct HostView {
    std::string track;
    std::string clip;
    std::optional<double> start;
    std::optional<double> seconds;
    std::optional<double> bpm;
    std::optional<Meter> meter;
    std::string key;    ///< As shown to the user, any scale.
    std::string appKey; ///< In the spelling of the app, major and minor only.
    std::string chords;
    std::string scope;  ///< How much of the project is visible.
};

struct TakeRow {
    std::string title;
    std::filesystem::path file;
    bool active = false;
    bool missing = false;
    bool unplayable = false; ///< The file is there, but cannot sound in place of a clip.

    bool operator==(const TakeRow& other) const {
        return title == other.title && file == other.file && active == other.active && missing == other.missing &&
               unplayable == other.unplayable;
    }
};

/// The user's input, saved with the plug-in instance.
struct Form {
    std::string prompt;
    std::string style;
    bool instrumental = true;
    std::string seconds; ///< Empty for the length of the selection.
};

/// One panel, two ways of working: as a plain effect or bound to clips through ARA. Main thread only.
class Workspace {
public:
    virtual ~Workspace() = default;

    virtual Session& session() = 0;
    virtual HostView view() = 0;
    virtual std::vector<TakeRow> takes() = 0;
    /// Collect finished songs. Called regularly while the panel is open.
    virtual void poll() = 0;
    /// Readable list of what this DAW shares, without names, paths, audio or keys.
    virtual std::string report() = 0;

    /// Whether a song can sound in place of the selected clip.
    virtual bool replacesClips() const { return false; }
    /// Let the clip play a take, or its original audio for a negative index.
    virtual void choose(int /*take*/) {}
    /// Go to the next clip in DAWs that do not share their selection.
    virtual void nextClip() {}
    virtual bool needsClipChoice() { return false; }

    void generate(const Form& form);

protected:
    virtual Target target() = 0;
};

/// Seconds for the next song: the user's value, the selection, or half a minute.
double wantedSeconds(const Form& form, const HostView& view);

} // namespace bridge
