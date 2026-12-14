#include "TlogParser.h"

#include <fstream>
#include <limits>

namespace tlog {
namespace {

constexpr std::size_t TIMESTAMP_BYTES = 8;
constexpr std::uint8_t MAVLINK_V1_STX = 0xFE;
constexpr std::uint8_t MAVLINK_V2_STX = 0xFD;
constexpr std::uint8_t MAVLINK_V2_SIGNED_FLAG = 0x01;
constexpr std::size_t MAVLINK_V2_SIGNATURE_BYTES = 13;

std::uint64_t ReadBigEndianU64(const std::vector<std::uint8_t>& data, std::size_t offset) {
    return (static_cast<std::uint64_t>(data[offset + 0]) << 56) |
           (static_cast<std::uint64_t>(data[offset + 1]) << 48) |
           (static_cast<std::uint64_t>(data[offset + 2]) << 40) |
           (static_cast<std::uint64_t>(data[offset + 3]) << 32) |
           (static_cast<std::uint64_t>(data[offset + 4]) << 24) |
           (static_cast<std::uint64_t>(data[offset + 5]) << 16) |
           (static_cast<std::uint64_t>(data[offset + 6]) << 8)  |
           (static_cast<std::uint64_t>(data[offset + 7]));
}

std::size_t ExpectedFrameLength(const std::vector<std::uint8_t>& data, std::size_t frameOffset) {
    const std::size_t remaining = data.size() - frameOffset;
    if (remaining < 2) {
        return 0;
    }

    const std::uint8_t stx = data[frameOffset];
    const std::size_t payloadLen = data[frameOffset + 1];

    if (stx == MAVLINK_V1_STX) {
        return 6 + payloadLen + 2;
    }

    if (stx == MAVLINK_V2_STX) {
        if (remaining < 3) {
            return 0;
        }
        const std::uint8_t incompatFlags = data[frameOffset + 2];
        const std::size_t sigLen = (incompatFlags & MAVLINK_V2_SIGNED_FLAG) ? MAVLINK_V2_SIGNATURE_BYTES : 0;
        return 10 + payloadLen + 2 + sigLen;
    }

    return 0;
}

}

ParseResult ParseBuffer(const std::vector<std::uint8_t>& data) {
    ParseResult result;
    result.packets.reserve(data.size() / 40);

    std::size_t pos = 0;
    while (pos + TIMESTAMP_BYTES < data.size()) {
        const std::size_t frameOffset = pos + TIMESTAMP_BYTES;
        const std::size_t frameLen = ExpectedFrameLength(data, frameOffset);

        if (frameLen == 0 || frameOffset + frameLen > data.size()) {
            ++pos;
            ++result.skippedBytes;
            continue;
        }

        mavlink_message_t rxMsg{};
        mavlink_status_t rxStatus{};
        mavlink_message_t parsedMsg{};
        mavlink_status_t parsedStatus{};

        std::uint8_t framingState = MAVLINK_FRAMING_INCOMPLETE;
        for (std::size_t i = 0; i < frameLen; ++i) {
            framingState = mavlink_frame_char_buffer(
                &rxMsg, &rxStatus, data[frameOffset + i], &parsedMsg, &parsedStatus);
        }

        if (framingState == MAVLINK_FRAMING_OK) {
            Packet pkt;
            pkt.timestampUs = ReadBigEndianU64(data, pos);
            pkt.msg = parsedMsg;
            result.packets.push_back(pkt);
            pos = frameOffset + frameLen;
        } else {
            ++pos;
            ++result.skippedBytes;
        }
    }

    if (pos < data.size()) {
        result.skippedBytes += (data.size() - pos);
    }

    return result;
}

ParseResult ParseFile(const std::filesystem::path& filePath) {
    ParseResult result;

    std::error_code ec;
    if (!std::filesystem::exists(filePath, ec) || ec) {
        result.error = "File does not exist: " + filePath.string();
        return result;
    }

    const auto fileSize = std::filesystem::file_size(filePath, ec);
    if (ec) {
        result.error = "Unable to determine file size: " + filePath.string();
        return result;
    }

    if (fileSize == 0) {
        result.error = "File is empty: " + filePath.string();
        return result;
    }

    if (fileSize > static_cast<std::uintmax_t>(std::numeric_limits<std::streamsize>::max())) {
        result.error = "File is too large to read into memory.";
        return result;
    }

    std::ifstream file(filePath, std::ios::binary);
    if (!file) {
        result.error = "Failed to open file: " + filePath.string();
        return result;
    }

    std::vector<std::uint8_t> buffer(static_cast<std::size_t>(fileSize));
    if (!file.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()))) {
        result.error = "Failed to read file contents: " + filePath.string();
        return result;
    }

    return ParseBuffer(buffer);
}

}
