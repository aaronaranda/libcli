#pragma once

// Compatibility shim. Earlier prototypes of libcli put everything in this
// header. The implementation has been split across annotations.hpp /
// validators.hpp / concepts.hpp / error.hpp / help.hpp / parse.hpp; the
// umbrella `cli/cli.hpp` includes them all.
//
// Prefer `#include <cli/cli.hpp>`. This header is kept so older translation
// units (and the original demo) still compile.

#include <cli/cli.hpp>
