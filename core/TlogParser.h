#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include <ardupilotmega/mavlink.h>

namespace tlog {

struct Packet {
    std::uint64_t timestampUs = 0;
    mavlink_message_t msg{};
};

struct ParseResult {
    std::vector<Packet> packets;
    std::size_t skippedBytes = 0;
    std::string error;

    bool Ok() const { return error.empty(); }
};

ParseResult ParseBuffer(const std::vector<std::uint8_t>& data);
ParseResult ParseFile(const std::filesystem::path& filePath);

}
