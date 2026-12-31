#ifndef H_SHARED_MUTEX
#define H_SHARED_MUTEX

#include <shared_mutex>

namespace nonstd
{
#if defined(__cpp_lib_shared_mutex) && (__cpp_lib_shared_mutex >= 201505L) || defined(_MSC_FULL_VER) && _MSC_FULL_VER >= 190023918 && !defined(_USING_V110_SDK71_)
    using shared_mutex = std::shared_mutex;
#else
    using shared_mutex = std::shared_timed_mutex;
#endif
}

#endif