#include "PlaybackController.h"

#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>

PlaybackController::PlaybackController(QObject* parent)
    : QObject(parent),
      packetModel(new PacketModel(this)) {
    connect(&parseWatcher, &QFutureWatcher<tlog::ParseResult>::finished,
            this, &PlaybackController::OnParseFinished);
}

void PlaybackController::LoadFile(const QUrl& fileUrl) {
    if (loading) {
        return;
    }

    const QString localPath = fileUrl.isLocalFile() ? fileUrl.toLocalFile() : fileUrl.toString();
    if (localPath.isEmpty()) {
        errorMessage = QStringLiteral("No file selected.");
        emit errorMessageChanged();
        return;
    }

    errorMessage.clear();
    emit errorMessageChanged();

    loading = true;
    emit loadingChanged();

    const std::filesystem::path fsPath = localPath.toStdWString();
    parseWatcher.setFuture(QtConcurrent::run([fsPath]() {
        return tlog::ParseFile(fsPath);
    }));
}

void PlaybackController::OnParseFinished() {
    tlog::ParseResult result = parseWatcher.result();

    loading = false;
    emit loadingChanged();

    if (!result.Ok()) {
        errorMessage = QString::fromStdString(result.error);
        emit errorMessageChanged();
        return;
    }

    if (result.packets.empty()) {
        errorMessage = QStringLiteral("No valid MAVLink packets found in this file.");
        emit errorMessageChanged();
        return;
    }

    packets = std::make_shared<std::vector<tlog::Packet>>(std::move(result.packets));

    startTimeUs = packets->front().timestampUs;
    endTimeUs = packets->back().timestampUs;
    currentIndex = 0;
    currentTimeUs = startTimeUs;

    BuildPositionIndex();
    packetModel->SetPackets(packets, startTimeUs);

    loaded = true;
    emit loadedChanged();
    emit currentPacketChanged();
}

void PlaybackController::BuildPositionIndex() {
    positionsByPacket.clear();
    routePoints.clear();

    if (!packets || packets->empty()) {
        return;
    }

    positionsByPacket.resize(packets->size());

    GeoPoint lastKnown;
    GeoPoint firstValid;
    double lastRouteLat = 0.0;
    double lastRouteLon = 0.0;
    bool hasRoutePoint = false;

    double minLat = std::numeric_limits<double>::max();
    double maxLat = std::numeric_limits<double>::lowest();
    double minLon = std::numeric_limits<double>::max();
    double maxLon = std::numeric_limits<double>::lowest();

    for (std::size_t i = 0; i < packets->size(); ++i) {
        const auto& pkt = (*packets)[i];
        if (pkt.msg.msgid == MAVLINK_MSG_ID_GLOBAL_POSITION_INT) {
            mavlink_global_position_int_t pos{};
            mavlink_msg_global_position_int_decode(&pkt.msg, &pos);

            if (pos.lat != 0 || pos.lon != 0) {
                lastKnown.valid = true;
                lastKnown.lat = static_cast<double>(pos.lat) / 1e7;
                lastKnown.lon = static_cast<double>(pos.lon) / 1e7;

                if (!firstValid.valid) {
                    firstValid = lastKnown;
                }

                minLat = std::min(minLat, lastKnown.lat);
                maxLat = std::max(maxLat, lastKnown.lat);
                minLon = std::min(minLon, lastKnown.lon);
                maxLon = std::max(maxLon, lastKnown.lon);

                if (!hasRoutePoint ||
                    std::abs(lastKnown.lat - lastRouteLat) > 1e-6 ||
                    std::abs(lastKnown.lon - lastRouteLon) > 1e-6) {
                    routePoints.append(QVariant::fromValue(QGeoCoordinate(lastKnown.lat, lastKnown.lon)));
                    lastRouteLat = lastKnown.lat;
                    lastRouteLon = lastKnown.lon;
                    hasRoutePoint = true;
                }
            }
        }
        positionsByPacket[i] = lastKnown;
    }

    if (firstValid.valid) {
        for (std::size_t i = 0; i < positionsByPacket.size() && !positionsByPacket[i].valid; ++i) {
            positionsByPacket[i] = firstValid;
        }
    }

    if (hasRoutePoint) {
        routeCenter = QGeoCoordinate((minLat + maxLat) * 0.5, (minLon + maxLon) * 0.5);
        const double spanDeg = std::max({maxLat - minLat, maxLon - minLon, 1e-4});
        const double rawZoom = std::log2(360.0 / (spanDeg * 2.2));
        initialZoomLevel = std::clamp(rawZoom, 4.0, 17.0);
    }
}

void PlaybackController::SeekToElapsedSec(double seconds) {
    if (!packets || packets->empty()) {
        return;
    }

    const double clamped = std::clamp(seconds, 0.0, GetDurationSec());
    const std::uint64_t targetUs = startTimeUs + static_cast<std::uint64_t>(clamped * 1e6);

    const auto it = std::upper_bound(
        packets->begin(),
        packets->end(),
        targetUs,
        [](std::uint64_t value, const tlog::Packet& pkt) {
            return value < pkt.timestampUs;
        });

    int newIndex = 0;
    if (it == packets->begin()) {
        newIndex = 0;
    } else {
        newIndex = static_cast<int>(std::distance(packets->begin(), it) - 1);
    }

    currentTimeUs = targetUs;
    currentIndex = newIndex;
    emit currentPacketChanged();
}

void PlaybackController::SeekToIndex(int index) {
    if (!packets || packets->empty()) {
        return;
    }

    const int clamped = std::clamp(index, 0, static_cast<int>(packets->size()) - 1);
    if (clamped == currentIndex && currentTimeUs == (*packets)[static_cast<std::size_t>(clamped)].timestampUs) {
        return;
    }

    currentIndex = clamped;
    currentTimeUs = (*packets)[static_cast<std::size_t>(clamped)].timestampUs;
    emit currentPacketChanged();
}

int PlaybackController::GetCount() const {
    return packets ? static_cast<int>(packets->size()) : 0;
}

double PlaybackController::GetDurationSec() const {
    if (endTimeUs <= startTimeUs) {
        return 0.0;
    }
    return static_cast<double>(endTimeUs - startTimeUs) / 1e6;
}

double PlaybackController::GetElapsedSec() const {
    if (currentTimeUs <= startTimeUs) {
        return 0.0;
    }
    return static_cast<double>(currentTimeUs - startTimeUs) / 1e6;
}

QString PlaybackController::GetDurationText() const {
    return FormatSeconds(GetDurationSec());
}

QString PlaybackController::GetCurrentTimeText() const {
    return FormatSeconds(GetElapsedSec());
}

bool PlaybackController::HasPosition() const {
    if (currentIndex < 0 || currentIndex >= static_cast<int>(positionsByPacket.size())) {
        return false;
    }
    return positionsByPacket[static_cast<std::size_t>(currentIndex)].valid;
}

double PlaybackController::GetCurrentLat() const {
    if (!HasPosition()) {
        return 0.0;
    }
    return positionsByPacket[static_cast<std::size_t>(currentIndex)].lat;
}

double PlaybackController::GetCurrentLon() const {
    if (!HasPosition()) {
        return 0.0;
    }
    return positionsByPacket[static_cast<std::size_t>(currentIndex)].lon;
}

QGeoCoordinate PlaybackController::GetCurrentCoordinate() const {
    if (!HasPosition()) {
        return {};
    }
    return QGeoCoordinate(GetCurrentLat(), GetCurrentLon());
}

QString PlaybackController::FormatSeconds(double totalSeconds) {
    const int secs = std::max(0, static_cast<int>(totalSeconds));
    const int minutes = secs / 60;
    const int remSeconds = secs % 60;
    return QStringLiteral("%1:%2")
        .arg(minutes, 2, 10, QLatin1Char('0'))
        .arg(remSeconds, 2, 10, QLatin1Char('0'));
}
