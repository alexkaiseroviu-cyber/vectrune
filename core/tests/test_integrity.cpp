#include "vectrune/integrity.hpp"
#include <cassert>
#include <limits>

int main() {
    using namespace vectrune;
    Vehicle vehicle;
    vehicle.vehicle_id = "synthetic-001";
    vehicle.game_id = "SYNTH_TEST";
    vehicle.make = "Synthetic";
    vehicle.model = "Fixture";
    vehicle.model_year = 2000;
    VehicleEvidence evidence;
    evidence.vehicle_id = vehicle.vehicle_id;
    evidence.game_version = "synthetic-only";
    assert(!validate_vehicle_evidence(vehicle, evidence).structurally_valid());
    FieldSource source;
    source.field_name = "weight_kg";
    source.source_id = "synthetic-fixture";
    source.source_type = "test";
    source.retrieved_on = "2026-02-29";
    source.verification_method = "synthetic";
    source.unit = "kg";
    evidence.sources.push_back(source);
    assert(!validate_vehicle_evidence(vehicle, evidence).structurally_valid());
    evidence.sources[0].retrieved_on = "2024-02-29";
    assert(validate_vehicle_evidence(vehicle, evidence).structurally_valid());
    assert(!validate_vehicle_evidence(vehicle, evidence).production_ready());
    vehicle.weight_kg.present = true;
    vehicle.weight_kg.value = std::numeric_limits<double>::infinity();
    assert(!validate_vehicle_evidence(vehicle, evidence).structurally_valid());
    vehicle.weight_kg.value = 1000.0; // Synthetic test input, not a vehicle specification.
    vehicle.drivetrain.present = true;
    vehicle.drivetrain.value = "INVALID";
    assert(!validate_vehicle_evidence(vehicle, evidence).structurally_valid());
    vehicle.drivetrain.value = "AWD";
    Catalog catalog;
    catalog.vehicles = {vehicle, vehicle};
    assert(!validate_catalog_integrity(catalog, {evidence}).structurally_valid());
    catalog.vehicles.pop_back();
    assert(validate_catalog_integrity(catalog, {evidence}).structurally_valid());
    assert(!validate_catalog_integrity(catalog, {evidence}).production_ready());
    evidence.status = EvidenceStatus::verified;
    evidence.sources[0].status = EvidenceStatus::verified;
    evidence.sources[0].reference = "synthetic-test-reference";
    assert(!validate_vehicle_evidence(vehicle, evidence).production_ready());

    // Synthetic upgrade inputs: low-confidence base must not become high confidence.
    vehicle.power_w = {1000.0, true, Verification::community_unverified, Confidence::low};
    vehicle.torque_nm = {100.0, true, Verification::verified_in_game, Confidence::high};
    vehicle.drivetrain = {"AWD", true, Verification::community_unverified, Confidence::low};
    vehicle.performance_index = 500;
    catalog.vehicles[0] = vehicle;
    Upgrade upgrade;
    upgrade.upgrade_id = "synthetic-upgrade";
    upgrade.game_id = "SYNTH_TEST";
    upgrade.compatibility = Compatibility::all_vehicles;
    upgrade.effects.power_w = {10.0, true, Verification::verified_in_game, Confidence::high};
    upgrade.effects.torque_nm = {10.0, true, Verification::community_unverified, Confidence::low};
    upgrade.effects.drivetrain = {"RWD", true, Verification::verified_in_game, Confidence::high};
    upgrade.effects.performance_index = {1e100, true, Verification::verified_in_game, Confidence::high};
    catalog.upgrades.push_back(upgrade);
    Engine engine(catalog, "synthetic-engine");
    auto snapshot = engine.resolve_configuration(vehicle.vehicle_id, {upgrade.upgrade_id});
    assert(snapshot.valid);
    assert(snapshot.derived.power_w.value == 1010.0);
    assert(snapshot.derived.power_w.confidence == Confidence::low);
    assert(snapshot.derived.power_w.verification == Verification::community_unverified);
    assert(snapshot.derived.torque_nm.confidence == Confidence::low);
    assert(snapshot.derived.torque_nm.verification == Verification::community_unverified);
    assert(snapshot.derived.drivetrain.confidence == Confidence::low);
    assert(snapshot.derived.drivetrain.verification == Verification::community_unverified);
    assert(snapshot.derived.performance_index == 500);
    assert(!snapshot.unknown_upgrade_effects.empty());
    // Non-finite additive result must be rejected without replacing the original value.
    catalog.vehicles[0].power_w.value = std::numeric_limits<double>::max();
    catalog.upgrades[0].effects.power_w.value = std::numeric_limits<double>::max();
    Engine overflow_engine(catalog, "synthetic-engine");
    snapshot = overflow_engine.resolve_configuration(vehicle.vehicle_id, {upgrade.upgrade_id});
    assert(snapshot.derived.power_w.value == std::numeric_limits<double>::max());
    assert(snapshot.derived.power_w.verification == Verification::unknown);
    assert(snapshot.derived.power_w.confidence == Confidence::low);
}
