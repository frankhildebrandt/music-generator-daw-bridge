#pragma once

#include <stdexcept>

namespace bridge {

/// A problem the user can act on. The text is German and shown as is.
class UserError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

} // namespace bridge
