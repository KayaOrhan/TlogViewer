#pragma once

#include "PacketModel.h"
#include "TlogParser.h"

#include <QFutureWatcher>
#include <QGeoCoordinate>
#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QUrl>
#include <QVariantList>

#include <cstdint>
#include <memory>
#include <vector>

class PlaybackController : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(PacketModel* packetModel READ GetPacketModel CONSTANT)
    Q_PROPERTY(bool loaded READ IsLoaded NOTIFY loadedChanged)
    Q_PROPERTY(bool loading READ IsLoading NOTIFY loadingChanged)
    Q_PROPERTY(QString errorMessage READ GetErrorMessage NOTIFY errorMessageChanged)

    Q_PROPERTY(int count READ GetCount NOTIFY loadedChanged)
    Q_PROPERTY(int currentIndex READ GetCurrentIndex NOTIFY currentPacketChanged)
    Q_PROPERTY(qint64 startTimeUs READ GetStartTimeUs NOTIFY loadedChanged)
    Q_PROPERTY(qint64 endTimeUs READ GetEndTimeUs NOTIFY loadedChanged)
    Q_PROPERTY(qint64 currentTimeUs READ GetCurrentTimeUs NOTIFY currentPacketChanged)

    Q_PROPERTY(double durationSec READ GetDurationSec NOTIFY loadedChanged)
    Q_PROPERTY(double elapsedSec READ GetElapsedSec NOTIFY currentPacketChanged)
    Q_PROPERTY(QString durationText READ GetDurationText NOTIFY loadedChanged)
    Q_PROPERTY(QString currentTimeText READ GetCurrentTimeText NOTIFY currentPacketChanged)

    Q_PROPERTY(bool hasPosition READ HasPosition NOTIFY currentPacketChanged)
    Q_PROPERTY(double currentLat READ GetCurrentLat NOTIFY currentPacketChanged)
    Q_PROPERTY(double currentLon READ GetCurrentLon NOTIFY currentPacketChanged)
    Q_PROPERTY(QGeoCoordinate currentCoordinate READ GetCurrentCoordinate NOTIFY currentPacketChanged)
    Q_PROPERTY(QGeoCoordinate routeCenter READ GetRouteCenter NOTIFY loadedChanged)
    Q_PROPERTY(double initialZoomLevel READ GetInitialZoomLevel NOTIFY loadedChanged)
    Q_PROPERTY(QVariantList routePoints READ GetRoutePoints NOTIFY loadedChanged)

public:
    explicit PlaybackController(QObject* parent = nullptr);

    Q_INVOKABLE void LoadFile(const QUrl& fileUrl);
    Q_INVOKABLE void SeekToElapsedSec(double seconds);
    Q_INVOKABLE void SeekToIndex(int index);

    PacketModel* GetPacketModel() const { return packetModel; }
    bool IsLoaded() const { return loaded; }
    bool IsLoading() const { return loading; }
    QString GetErrorMessage() const { return errorMessage; }

    int GetCount() const;
    int GetCurrentIndex() const { return currentIndex; }
    qint64 GetStartTimeUs() const { return static_cast<qint64>(startTimeUs); }
    qint64 GetEndTimeUs() const { return static_cast<qint64>(endTimeUs); }
    qint64 GetCurrentTimeUs() const { return static_cast<qint64>(currentTimeUs); }

    double GetDurationSec() const;
    double GetElapsedSec() const;
    QString GetDurationText() const;
    QString GetCurrentTimeText() const;

    bool HasPosition() const;
    double GetCurrentLat() const;
    double GetCurrentLon() const;
    QGeoCoordinate GetCurrentCoordinate() const;
    QGeoCoordinate GetRouteCenter() const { return routeCenter; }
    double GetInitialZoomLevel() const { return initialZoomLevel; }
    QVariantList GetRoutePoints() const { return routePoints; }

signals:
    void loadedChanged();
    void loadingChanged();
    void errorMessageChanged();
    void currentPacketChanged();

private:
    struct GeoPoint {
        bool valid = false;
        double lat = 0.0;
        double lon = 0.0;
    };

    void OnParseFinished();
    void BuildPositionIndex();
    static QString FormatSeconds(double totalSeconds);

    PacketModel* packetModel = nullptr;
    QFutureWatcher<tlog::ParseResult> parseWatcher;

    std::shared_ptr<const std::vector<tlog::Packet>> packets;
    std::vector<GeoPoint> positionsByPacket;
    QVariantList routePoints;
    QGeoCoordinate routeCenter;
    double initialZoomLevel = 0.0;

    bool loaded = false;
    bool loading = false;
    QString errorMessage;

    int currentIndex = 0;
    std::uint64_t startTimeUs = 0;
    std::uint64_t endTimeUs = 0;
    std::uint64_t currentTimeUs = 0;
};
