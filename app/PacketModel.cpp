#include "PacketModel.h"

#include <QStringList>

#include <cstring>

namespace {

template <typename T>
T ReadFieldValue(const std::uint8_t* ptr) {
    T value{};
    std::memcpy(&value, ptr, sizeof(T));
    return value;
}

QString FormatSingleElement(const std::uint8_t* ptr, mavlink_message_type_t type) {
    switch (type) {
    case MAVLINK_TYPE_CHAR:
        return QString(QChar(static_cast<char>(*ptr)));
    case MAVLINK_TYPE_UINT8_T:
        return QString::number(ReadFieldValue<std::uint8_t>(ptr));
    case MAVLINK_TYPE_INT8_T:
        return QString::number(ReadFieldValue<std::int8_t>(ptr));
    case MAVLINK_TYPE_UINT16_T:
        return QString::number(ReadFieldValue<std::uint16_t>(ptr));
    case MAVLINK_TYPE_INT16_T:
        return QString::number(ReadFieldValue<std::int16_t>(ptr));
    case MAVLINK_TYPE_UINT32_T:
        return QString::number(ReadFieldValue<std::uint32_t>(ptr));
    case MAVLINK_TYPE_INT32_T:
        return QString::number(ReadFieldValue<std::int32_t>(ptr));
    case MAVLINK_TYPE_UINT64_T:
        return QString::number(ReadFieldValue<std::uint64_t>(ptr));
    case MAVLINK_TYPE_INT64_T:
        return QString::number(ReadFieldValue<std::int64_t>(ptr));
    case MAVLINK_TYPE_FLOAT:
        return QString::number(ReadFieldValue<float>(ptr), 'g', 6);
    case MAVLINK_TYPE_DOUBLE:
        return QString::number(ReadFieldValue<double>(ptr), 'g', 8);
    }
    return QStringLiteral("?");
}

std::size_t TypeSize(mavlink_message_type_t type) {
    switch (type) {
    case MAVLINK_TYPE_CHAR:
    case MAVLINK_TYPE_UINT8_T:
    case MAVLINK_TYPE_INT8_T:
        return 1;
    case MAVLINK_TYPE_UINT16_T:
    case MAVLINK_TYPE_INT16_T:
        return 2;
    case MAVLINK_TYPE_UINT32_T:
    case MAVLINK_TYPE_INT32_T:
    case MAVLINK_TYPE_FLOAT:
        return 4;
    case MAVLINK_TYPE_UINT64_T:
    case MAVLINK_TYPE_INT64_T:
    case MAVLINK_TYPE_DOUBLE:
        return 8;
    }
    return 1;
}

}

PacketModel::PacketModel(QObject* parent)
    : QAbstractListModel(parent) {}

int PacketModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid() || !packets) {
        return 0;
    }
    return static_cast<int>(packets->size());
}

QVariant PacketModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || !packets) {
        return {};
    }

    const int row = index.row();
    if (row < 0 || row >= static_cast<int>(packets->size())) {
        return {};
    }

    const tlog::Packet& pkt = (*packets)[static_cast<std::size_t>(row)];

    switch (role) {
    case TimestampTextRole:
        return FormatTimestamp(pkt.timestampUs, startTimeUs);
    case MessageNameRole: {
        const mavlink_message_info_t* info = mavlink_get_message_info(&pkt.msg);
        if (info != nullptr) {
            return QString::fromLatin1(info->name);
        }
        return QStringLiteral("MSG_%1").arg(pkt.msg.msgid);
    }
    case PayloadTextRole:
        return FormatPayload(pkt.msg);
    default:
        return {};
    }
}

QHash<int, QByteArray> PacketModel::roleNames() const {
    return {
        {TimestampTextRole, "timestampText"},
        {MessageNameRole, "messageName"},
        {PayloadTextRole, "payloadText"}
    };
}

void PacketModel::SetPackets(std::shared_ptr<const std::vector<tlog::Packet>> newPackets,
                             std::uint64_t newStartTimeUs) {
    beginResetModel();
    packets = std::move(newPackets);
    startTimeUs = newStartTimeUs;
    endResetModel();
}

void PacketModel::Clear() {
    beginResetModel();
    packets.reset();
    startTimeUs = 0;
    endResetModel();
}

QString PacketModel::FormatTimestamp(std::uint64_t timestampUs, std::uint64_t startUs) {
    const std::uint64_t elapsedUs = (timestampUs >= startUs) ? (timestampUs - startUs) : 0;
    const std::uint64_t totalSeconds = elapsedUs / 1000000ULL;
    const std::uint64_t minutes = totalSeconds / 60;
    const std::uint64_t seconds = totalSeconds % 60;
    return QStringLiteral("%1:%2")
        .arg(minutes, 2, 10, QLatin1Char('0'))
        .arg(seconds, 2, 10, QLatin1Char('0'));
}

QString PacketModel::FormatPayload(const mavlink_message_t& msg) {
    const mavlink_message_info_t* info = mavlink_get_message_info(&msg);
    if (info == nullptr) {
        return QStringLiteral("len: %1").arg(msg.len);
    }

    const auto* payloadBytes = reinterpret_cast<const std::uint8_t*>(_MAV_PAYLOAD(&msg));
    QStringList parts;
    parts.reserve(static_cast<int>(info->num_fields));

    for (unsigned int i = 0; i < info->num_fields; ++i) {
        const mavlink_field_info_t& field = info->fields[i];
        const std::uint8_t* fieldPtr = payloadBytes + field.wire_offset;

        QString valueText;
        if (field.type == MAVLINK_TYPE_CHAR && field.array_length > 0) {
            const char* strPtr = reinterpret_cast<const char*>(fieldPtr);
            const std::size_t strLen = strnlen(strPtr, field.array_length);
            valueText = QString::fromLatin1(strPtr, static_cast<qsizetype>(strLen));
        } else if (field.array_length > 1) {
            QStringList elemList;
            const std::size_t elemSize = TypeSize(field.type);
            const unsigned int showCount = std::min<unsigned int>(field.array_length, 4);
            for (unsigned int j = 0; j < showCount; ++j) {
                elemList.append(FormatSingleElement(fieldPtr + j * elemSize, field.type));
            }
            if (field.array_length > showCount) {
                elemList.append(QStringLiteral("..."));
            }
            valueText = QStringLiteral("[%1]").arg(elemList.join(QStringLiteral(", ")));
        } else {
            valueText = FormatSingleElement(fieldPtr, field.type);
        }

        parts.append(QStringLiteral("%1: %2").arg(QString::fromLatin1(field.name), valueText));
    }

    return parts.join(QStringLiteral(", "));
}
