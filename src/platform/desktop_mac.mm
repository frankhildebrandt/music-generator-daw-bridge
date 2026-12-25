#import <AppKit/AppKit.h>

#include "platform/desktop.h"

namespace bridge {

void revealFile(const std::filesystem::path& file) {
    @autoreleasepool {
        NSURL* const url = [NSURL fileURLWithFileSystemRepresentation:file.c_str() isDirectory:NO relativeToURL:nil];
        [NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:@[ url ]];
    }
}

std::string hostProgram() {
    @autoreleasepool {
        NSDictionary* const info = NSBundle.mainBundle.infoDictionary;
        NSString* const name = info[@"CFBundleName"] ?: NSProcessInfo.processInfo.processName;
        NSString* const version = info[@"CFBundleShortVersionString"] ?: @"ohne Versionsangabe";
        return [NSString stringWithFormat:@"%@ %@", name, version].UTF8String;
    }
}

} // namespace bridge
