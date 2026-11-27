#include "core/version.hpp"

#ifndef HSCORE_VERSION
#error "HSCORE_VERSION must be defined by the build"
#endif

namespace hscore {

const char *core_version()
{
	return HSCORE_VERSION;
}

} // namespace hscore
