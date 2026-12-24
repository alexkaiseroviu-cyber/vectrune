#ifndef VECTRUNE_PROVENANCE_HPP
#define VECTRUNE_PROVENANCE_HPP

#include <string>
#include <vector>

namespace vectrune {

// Evidence is independent of the legacy source label used by calculations.
enum class EvidenceStatus { verified, corroborated, unverified, conflicting, unsupported };

struct FieldSource {
    std::string field_name;
    std::string source_id;
    std::string reference;
    std::string source_type;
    std::string retrieved_on; // YYYY-MM-DD
    std::string verification_method;
    std::string reviewer;
    std::string conflict_notes;
    std::string unit;
    bool automated = false;
    // 0 low, 1 medium, 2 high. Separate from legacy Confidence enum.
    int confidence_level = 0;
    EvidenceStatus status = EvidenceStatus::unverified;
};

struct VehicleEvidence {
    std::string vehicle_id;
    std::string game_version;
    std::string variant;
    int schema_version = 1;
    EvidenceStatus status = EvidenceStatus::unverified;
    std::vector<FieldSource> sources;
};

} // namespace vectrune
#endif
