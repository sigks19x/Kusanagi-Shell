#pragma once

#include "core/application_identity.h"

// The shell's library identity: ~/.config/kusanagi, kusanagi.log, KUSANAGI_* environment variables.
inline ApplicationIdentity shellApplicationIdentity() { return {.name = "kusanagi", .envPrefix = "KUSANAGI"}; }
