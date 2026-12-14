#pragma once

#include "TlogParser.h"

#include <QAbstractListModel>
#include <QQmlEngine>

#include <cstdint>
#include <memory>
#include <vector>

class PacketModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT

public:
    enum Roles {
        TimestampTextRole = Qt::UserRole + 1,
        MessageNameRole,
        PayloadTextRole
    };

    explicit PacketModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void SetPackets(std::shared_ptr<const std::vector<tlog::Packet>> newPackets,
                    std::uint64_t newStartTimeUs);
    void Clear();

private:
    static QString FormatTimestamp(std::uint64_t timestampUs, std::uint64_t startUs);
    static QString FormatPayload(const mavlink_message_t& msg);

    std::shared_ptr<const std::vector<tlog::Packet>> packets;
    std::uint64_t startTimeUs = 0;
};
