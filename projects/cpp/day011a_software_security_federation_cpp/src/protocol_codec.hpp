#pragma once
#include "interaction.hpp"
#include <cstdint>
#include <string>

namespace fed {

struct ProtocolPacket {
    uint64_t event_id;
    uint16_t step;
    uint16_t src_entity;
    uint16_t dst_entity;
    uint8_t msg_type;
    uint8_t interop_regime;
    int64_t payload_fp;
    int64_t delta_fp;
    uint64_t checksum_u64;
};

ProtocolPacket encode_protocol_packet(
    const InteractionEvent& ev,
    int interop_regime);

bool verify_protocol_packet(const ProtocolPacket& pkt);
std::string format_protocol_packet_csv(const ProtocolPacket& pkt);

} // namespace fed
