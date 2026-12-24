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
}
