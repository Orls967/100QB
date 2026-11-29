#include "protocol_codec.hpp"
#include "rng.hpp"
#include <sstream>

namespace fed {

static uint64_t compute_packet_checksum(const ProtocolPacket& pkt) {
    uint64_t h = FNV_OFFSET;
    h = fnv1a_bytes(&pkt.event_id, sizeof(pkt.event_id), h);
    h = fnv1a_bytes(&pkt.step, sizeof(pkt.step), h);
    h = fnv1a_bytes(&pkt.src_entity, sizeof(pkt.src_entity), h);
    h = fnv1a_bytes(&pkt.dst_entity, sizeof(pkt.dst_entity), h);
    h = fnv1a_bytes(&pkt.msg_type, sizeof(pkt.msg_type), h);
    h = fnv1a_bytes(&pkt.interop_regime, sizeof(pkt.interop_regime), h);
    h = fnv1a_bytes(&pkt.payload_fp, sizeof(pkt.payload_fp), h);
    h = fnv1a_bytes(&pkt.delta_fp, sizeof(pkt.delta_fp), h);
    return h;
}

ProtocolPacket encode_protocol_packet(
    const InteractionEvent& ev,
    int interop_regime) {

    ProtocolPacket pkt{};
    pkt.event_id = ev.event_id;
    pkt.step = static_cast<uint16_t>(ev.step);
    pkt.src_entity = static_cast<uint16_t>(ev.from_entity);
    pkt.dst_entity = static_cast<uint16_t>(ev.to_entity);
    pkt.msg_type = static_cast<uint8_t>(ev.type);
    pkt.interop_regime = static_cast<uint8_t>(interop_regime);
    pkt.payload_fp = ev.payload_fp;
    pkt.delta_fp = ev.effect_delta_fp;
    pkt.checksum_u64 = compute_packet_checksum(pkt);
    return pkt;
}

bool verify_protocol_packet(const ProtocolPacket& pkt) {
    return pkt.checksum_u64 == compute_packet_checksum(pkt) &&
           pkt.src_entity != pkt.dst_entity;
}

std::string format_protocol_packet_csv(const ProtocolPacket& pkt) {
    std::ostringstream os;
    os << pkt.event_id << "," << pkt.step << "," << pkt.src_entity << "," << pkt.dst_entity
       << "," << static_cast<int>(pkt.msg_type) << "," << static_cast<int>(pkt.interop_regime)
       << "," << fmt_fp4(pkt.payload_fp) << "," << fmt_fp4(pkt.delta_fp)
       << "," << hex_u64(pkt.checksum_u64) << "\n";
    return os.str();
}

} // namespace fed
