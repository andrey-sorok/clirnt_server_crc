#pragma once

#include <string>
#include <cstdint>

namespace app 
{
    int runClient(const std::string& host, uint16_t port, const std::string& file, size_t chunk = 1024, bool is_ssl = true);
}