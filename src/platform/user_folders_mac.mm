#import <Foundation/Foundation.h>

#include "platform/user_folders.h"

namespace bridge {
namespace {

std::filesystem::path userFolder(NSSearchPathDirectory kind) {
    NSURL* const folder = [NSFileManager.defaultManager URLsForDirectory:kind
                                                               inDomains:NSUserDomainMask].firstObject;
    return folder.fileSystemRepresentation;
}

} // namespace

Folders userFolders() {
    @autoreleasepool {
        return {userFolder(NSApplicationSupportDirectory) / "MusicGeneratorDAW",
                userFolder(NSMusicDirectory) / "Music Generator DAW Bridge"};
    }
}

} // namespace bridge
