#include "panel/theme.h"

namespace bridge::theme {

VSTGUI::SharedPointer<VSTGUI::CFontDesc> font(double size, bool bold) {
    return VSTGUI::makeOwned<VSTGUI::CFontDesc>(VSTGUI::kSystemFont->getName(), size,
                                                bold ? VSTGUI::kBoldFace : VSTGUI::kNormalFace);
}

} // namespace bridge::theme
