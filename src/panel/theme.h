#pragma once

#include <vstgui/lib/ccolor.h>
#include <vstgui/lib/cfont.h>

/// Colors and fonts of the Music Generator app.
namespace bridge::theme {

inline const VSTGUI::CColor kBackground{0x14, 0x16, 0x19};
inline const VSTGUI::CColor kPanel{0x20, 0x23, 0x29};
inline const VSTGUI::CColor kField{0x19, 0x1b, 0x20};
inline const VSTGUI::CColor kBorder{0x34, 0x38, 0x41};
inline const VSTGUI::CColor kText{0xee, 0xf0, 0xf4};
inline const VSTGUI::CColor kMuted{0x9a, 0xa0, 0xb0};
inline const VSTGUI::CColor kGold{0xd1, 0xa7, 0x5c};
inline const VSTGUI::CColor kCream{0xf0, 0xdc, 0xba};
inline const VSTGUI::CColor kMetalTop{0x43, 0x44, 0x45};
inline const VSTGUI::CColor kMetalBottom{0x2b, 0x2c, 0x2c};
inline const VSTGUI::CColor kError{0xff, 0x6b, 0x6b};

VSTGUI::SharedPointer<VSTGUI::CFontDesc> font(double size, bool bold = false);

} // namespace bridge::theme
