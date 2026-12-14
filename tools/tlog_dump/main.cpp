#include "TlogParser.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: tlog_dump <path-to-file.tlog>\n";
        return 1;
    }

    const auto result = tlog::ParseFile(argv[1]);
    if (!result.Ok()) {
        std::cerr << "Error: " << result.error << '\n';
        return 1;
    }

    std::cout << "Packets parsed : " << result.packets.size() << '\n';
    std::cout << "Skipped bytes  : " << result.skippedBytes << '\n';

    if (result.packets.empty()) {
        return 0;
    }

    const std::uint64_t startUs = result.packets.front().timestampUs;
    const std::uint64_t endUs = result.packets.back().timestampUs;
    const double durationSec = (endUs >= startUs)
        ? static_cast<double>(endUs - startUs) / 1e6
        : 0.0;

    std::cout << std::fixed << std::setprecision(2)
              << "Duration       : " << durationSec << " s\n";

    std::unordered_map<std::string, std::size_t> counts;
    std::size_t gpsCount = 0;
    bool hasFirstGps = false;
    double firstLat = 0.0, firstLon = 0.0;
    double lastLat = 0.0, lastLon = 0.0;

    for (const auto& pkt : result.packets) {
        const mavlink_message_info_t* info = mavlink_get_message_info(&pkt.msg);
        const std::string name = info ? info->name : ("MSG_" + std::to_string(pkt.msg.msgid));
        ++counts[name];

        if (pkt.msg.msgid == MAVLINK_MSG_ID_GLOBAL_POSITION_INT) {
            mavlink_global_position_int_t pos{};
            mavlink_msg_global_position_int_decode(&pkt.msg, &pos);
            const double lat = static_cast<double>(pos.lat) / 1e7;
            const double lon = static_cast<double>(pos.lon) / 1e7;
            if (!hasFirstGps) {
                firstLat = lat;
                firstLon = lon;
                hasFirstGps = true;
            }
            lastLat = lat;
            lastLon = lon;
            ++gpsCount;
        }
    }

    std::vector<std::pair<std::string, std::size_t>> sorted(counts.begin(), counts.end());
    std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) {
        return a.second > b.second;
    });

    std::cout << "\nTop message types:\n";
    const std::size_t limit = std::min<std::size_t>(sorted.size(), 10);
    for (std::size_t i = 0; i < limit; ++i) {
        std::cout << "  " << std::left << std::setw(28) << sorted[i].first
                  << sorted[i].second << '\n';
    }

    std::cout << "\nGLOBAL_POSITION_INT count: " << gpsCount << '\n';
    if (hasFirstGps) {
        std::cout << std::setprecision(7)
                  << "  First: (" << firstLat << ", " << firstLon << ")\n"
                  << "  Last : (" << lastLat << ", " << lastLon << ")\n";
    }

    return 0;
}
