#include "panel/plain_workspace.h"

namespace bridge {

HostView PlainWorkspace::view() {
    auto view = transport_.view();
    view.track = track_;
    return view;
}

std::vector<TakeRow> PlainWorkspace::takes() {
    std::vector<TakeRow> rows;
    for (const auto& take : takes_)
        rows.push_back({take.title, take.file, false, !std::filesystem::exists(take.file)});
    return rows;
}

void PlainWorkspace::poll() {
    auto songs = session_.takeFinished();
    for (auto& song : songs)
        takes_.push_back(std::move(song.take));
    if (!songs.empty())
        changed_();
}

} // namespace bridge
