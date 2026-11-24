#pragma once

#include <string>
#include <cstdint>

namespace app {
    int runServer(uint64_t port, bool is_ssl = true);
}