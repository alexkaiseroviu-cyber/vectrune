#include "vectrune/integrity.hpp"
#include <cassert>
#include <string>
#include <vector>

int main() {
    using namespace vectrune;
    Vehicle vehicle;
    vehicle.vehicle_id = "synthetic-vehicle";
    vehicle.game_id = "SYNTH_TEST";
    vehicle.make = "Synthetic";
    vehicle.model = "Fixture";
    vehicle.model_year = 2000;
    VehicleEvidence evidence;
    evidence.vehicle_id = vehicle.vehicle_id;
    evidence.game_version = "synthetic-only";
    FieldSource source;
    source.field_name = "weight_kg";
    source.source_id = "synthetic-source";
    source.source_type = "synthetic";
    source.retrieved_on = "2024-02-29";
    source.verification_method = "fixture";
    source.unit = "kg";
    evidence.sources.push_back(source);
    vehicle.evidence = evidence;
    Catalog catalog;
    catalog.dataset_version = "synthetic-data";
    catalog.vehicles.push_back(vehicle);
    Engine engine(catalog, "synthetic-engine");

    auto legacy = engine.resolve_configuration(vehicle.vehicle_id, {});
    assert(legacy.valid);
    assert(!legacy.production_ready);
    auto checked = engine.resolve_configuration(vehicle.vehicle_id, {}, {evidence});
    assert(checked.valid);
    assert(!checked.production_ready);
    assert(checked.support == Support::unsupported);
    assert(checked.configuration_hash.empty());
    assert(!checked.errors.empty());
    for (const auto& calculation : checked.calculations)
        assert(calculation.support == Support::unsupported);
    auto repeated = engine.resolve_configuration(vehicle.vehicle_id, {}, {evidence});
    assert(repeated.errors == checked.errors);
    assert(repeated.support == checked.support);

    // Empty explicit evidence means use embedded evidence, not fabricate a source.
    auto embedded = engine.resolve_configuration(vehicle.vehicle_id, {}, {});
    assert(embedded.valid);
    assert(!embedded.production_ready);
    assert(embedded.errors == checked.errors);

    evidence.schema_version = 99;
    checked = engine.resolve_configuration(vehicle.vehicle_id, {}, {evidence});
    assert(!checked.valid);
    assert(checked.support == Support::unsupported);
    evidence.schema_version = 1;
    vehicle.weight_kg = {1000.0, true, Verification::verified_in_game, Confidence::high};
    evidence.sources[0].status = EvidenceStatus::verified;
    evidence.sources[0].confidence_level = 2;
    evidence.sources[0].reference = "synthetic-only";
    evidence.status = EvidenceStatus::verified;
    evidence.sources[0].unit = "lb";
    auto report = validate_vehicle_evidence(vehicle, evidence);
    assert(!report.structurally_valid());
    bool saw_invalid_unit = false;
    for (const auto& issue : report.issues)
        if (issue.code == "invalid_unit") saw_invalid_unit = true;
    assert(saw_invalid_unit);
    evidence.sources[0].unit = "kg";
    report = validate_vehicle_evidence(vehicle, evidence);
    assert(report.structurally_valid());
    assert(!report.production_ready()); // No independently verified real-world evidence.
    return 0;
}
