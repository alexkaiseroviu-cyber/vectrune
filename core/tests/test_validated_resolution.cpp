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
    Catalog catalog;
    catalog.dataset_version = "synthetic-data";
    catalog.vehicles.push_back(vehicle);
    Engine engine(catalog, "synthetic-engine");
    VehicleEvidence evidence;
    evidence.vehicle_id = vehicle.vehicle_id;
    evidence.game_version = "synthetic-only";
    FieldSource source;
    source.field_name = "weight_kg";
    source.source_id = "synthetic-source";
    source.source_type = "synthetic";
    source.retrieved_on = "2024-02-29";
    source.verification_method = "fixture";
    evidence.sources.push_back(source);

    auto legacy = engine.resolve_configuration(vehicle.vehicle_id, {});
    assert(legacy.valid); // Legacy means upgrade compatibility, not production verification.
    auto checked = engine.resolve_configuration(vehicle.vehicle_id, {}, {evidence});
    assert(checked.valid); // Structurally valid but not production eligible.
    assert(checked.support == Support::unsupported);
    assert(checked.configuration_hash.empty());
    assert(!checked.errors.empty());
    for (const auto& calculation : checked.calculations)
        assert(calculation.support == Support::unsupported);
    auto repeated = engine.resolve_configuration(vehicle.vehicle_id, {}, {evidence});
    assert(repeated.errors == checked.errors);
    assert(repeated.support == checked.support);

    evidence.schema_version = 99;
    checked = engine.resolve_configuration(vehicle.vehicle_id, {}, {evidence});
    assert(!checked.valid);
    assert(checked.support == Support::unsupported);
    evidence.schema_version = 1;
    checked = engine.resolve_configuration(vehicle.vehicle_id, {}, {});
    assert(!checked.valid);
    assert(checked.support == Support::unsupported);
    assert(checked.configuration_hash.empty());
    return 0;
}
