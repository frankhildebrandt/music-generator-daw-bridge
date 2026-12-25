#pragma once

#include <string>

namespace bridge {

/// A number without needless decimals, with a German comma.
std::string number(double value);
/// Minutes and seconds, such as "1:03,5".
std::string clock(double seconds);
std::string yesNo(bool value);

} // namespace bridge
