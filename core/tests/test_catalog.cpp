#include "vectrune/calculations.hpp"
#include "vectrune/catalog.hpp"
#include "vectrune/validation.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

int g_pass = 0;
int g_fail = 0;

#define CHECK(cond)                                                                 \
    do {                                                                            \
        if (cond) { ++g_pass; }                                                     \
        else {                                                                      \
            ++g_fail;                                                               \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);   \
        }                                                                           \
    } while (0)

using vectrune::Catalog;
using vectrune::Compatibility;
using vectrune::ConfigurationSnapshot;
using vectrune::Confidence;
using vectrune::Engine;
using vectrune::Field;
using vectrune::Upgrade;
using vectrune::ValidationRecord;
using vectrune::Verification;
using vectrune::Vehicle;

template <typename T>
Field<T> known(const T& value, Verification verification = Verification::verified_in_game) {
    Field<T> field;
    field.value = value;
    field.present = true;
    field.verification = verification;
    field.confidence = verification == Verification::verified_in_game ? Confidence::high : Confidence::low;
    return field;
}

Vehicle make_vehicle() {
    Vehicle vehicle;
    vehicle.vehicle_id = "synth-car";
    vehicle.game_id = "SYNTH_TEST";
    vehicle.make = "Synthetic";
    vehicle.model = "Car";
    vehicle.model_year = 2000;
    vehicle.car_class = 3;
    vehicle.performance_index = 500;
    vehicle.drivetrain = known(std::string("RWD"));
    vehicle.weight_kg = known(1500.0);
    vehicle.front_weight_pct = known(52.0);
    vehicle.power_w = known(250000.0);
    vehicle.torque_nm = known(400.0);
    vehicle.displacement_l = known(3.0);
    vehicle.engine_type = known(std::string("V6"));
    vehicle.aspiration = known(std::string("turbo"));
    vehicle.wheelbase_m = known(2.8);
    vehicle.front_track_m = known(1.6);
    vehicle.rear_track_m = known(1.6);
    vehicle.tire_diameter_m = known(0.65);
    vehicle.redline_rpm = known(7000.0);
    vehicle.final_drive_ratio = known(3.5);
    vehicle.front_tire_size = known(std::string("245/35R19"));
    vehicle.rear_tire_size = known(std::string("265/35R19"));
    vehicle.front_tire_compound = known(std::string("sport"));
    vehicle.rear_tire_compound = known(std::string("sport"));
    vehicle.gear_count = known(6);
    vehicle.gear_ratios = {known(3.2), known(2.1), known(1.5), known(1.2), known(1.0), known(0.8)};
    vehicle.gearbox = known(std::string("automatic"));
    vehicle.differential = known(std::string("open"));
    vehicle.suspension = known(std::string("stock"));
    vehicle.brakes = known(std::string("stock"));
    vehicle.aero = known(std::string("stock"));
    vectrune::CurvePoint point;
    point.rpm = 6000.0;
    point.value = known(250000.0);
    vehicle.power_curve.push_back(point);
    point.value = known(400.0);
    vehicle.torque_curve.push_back(point);
    point.rpm = 7000.0;
    point.value = known(260000.0);
    vehicle.power_curve.push_back(point);
    point.value = known(420.0);
    vehicle.torque_curve.push_back(point);
    vehicle.available_upgrade_ids = {"intake", "engine-stage-1", "engine-swap"};
    return vehicle;
}

Upgrade make_upgrade(const std::string& id) {
    Upgrade upgrade;
    upgrade.upgrade_id = id;
    upgrade.game_id = "SYNTH_TEST";
    upgrade.category = "engine";
    upgrade.compatibility = Compatibility::all_vehicles;
    return upgrade;
}

Catalog make_catalog() {
    Catalog catalog;
    catalog.dataset_version = "synth-dataset-1";
    catalog.vehicles.push_back(make_vehicle());

    Upgrade intake = make_upgrade("intake");
    intake.category = "engine";
    intake.effects.tuning_parameter_changes.push_back("power_delivery");
    catalog.upgrades.push_back(intake);

    Upgrade engine = make_upgrade("engine-stage-1");
    engine.dependencies.push_back("intake");
    engine.conflicts.push_back("engine-swap");
    engine.unlock_requirements.push_back("upgrade:intake");
    engine.effects.power_w = known(1000.0);
    engine.effects.torque_nm = known(100.0);
    engine.effects.weight_kg = known(-5.0);
    engine.effects.performance_index = known(10.0);
    catalog.upgrades.push_back(engine);

    Upgrade swap = make_upgrade("engine-swap");
    swap.compatibility = Compatibility::selected_vehicles;
    swap.compatible_vehicle_ids.push_back("another-car");
    catalog.upgrades.push_back(swap);

    vectrune::ParameterRange brake_balance;
    brake_balance.parameter_id = "brake_balance";
    brake_balance.game_id = "SYNTH_TEST";
    brake_balance.unit = "percent";
    brake_balance.compatibility = Compatibility::all_vehicles;
    brake_balance.range_known = true;
    brake_balance.minimum = 40.0;
    brake_balance.maximum = 70.0;
    brake_balance.step = 1.0;
    brake_balance.default_known = true;
    brake_balance.default_value = 50.0;
    brake_balance.verification = Verification::verified_in_game;
    catalog.parameters.push_back(brake_balance);

    vectrune::ParameterRange differential;
    differential.parameter_id = "diff_accel";
    differential.game_id = "SYNTH_TEST";
    differential.unit = "ratio";
    differential.compatibility = Compatibility::all_vehicles;
    differential.required_upgrades.push_back("intake");
    differential.range_known = true;
    differential.minimum = 0.0;
    differential.maximum = 1.0;
    differential.step = 0.05;
    catalog.parameters.push_back(differential);
    return catalog;
}

bool has(const std::vector<std::string>& values, const std::string& expected) {
    for (const std::string& value : values) {
        if (value == expected) return true;
    }
    return false;
}

void test_configuration_validation() {
    Engine engine(make_catalog(), "test-engine-1");
    std::vector<std::string> errors;
    CHECK(engine.validate_configuration("synth-car", {}, &errors));
    CHECK(errors.empty());
    CHECK(!engine.validate_configuration("missing-car", {}, &errors));
    CHECK(has(errors, "unknown vehicle: missing-car"));
    CHECK(!engine.validate_configuration("synth-car", {"intake", "intake"}, &errors));
    CHECK(has(errors, "duplicate upgrade selected"));
    CHECK(!engine.validate_configuration("synth-car", {"engine-stage-1"}, &errors));
    CHECK(has(errors, "missing dependency intake for upgrade: engine-stage-1"));
    CHECK(has(errors, "missing unlock requirement intake for upgrade: engine-stage-1"));
    CHECK(!engine.validate_configuration("synth-car", {"intake", "engine-stage-1", "engine-swap"}, &errors));
    CHECK(has(errors, "vehicle incompatible with upgrade: engine-swap"));
    CHECK(has(errors, "conflicting upgrades: engine-stage-1 and engine-swap"));
    CHECK(engine.validate_configuration("synth-car", {"intake", "engine-stage-1"}, &errors));

    Catalog unknown_conflict_catalog = make_catalog();
    unknown_conflict_catalog.upgrades[1].conflicts.push_back("missing-upgrade");
    Engine unknown_conflict_engine(unknown_conflict_catalog, "test-engine-1");
    CHECK(!unknown_conflict_engine.validate_configuration(
        "synth-car", {"intake", "engine-stage-1"}, &errors));
    CHECK(has(errors, "unknown conflict missing-upgrade for upgrade: engine-stage-1"));
}

void test_resolution_and_unknown_effects() {
    Engine engine(make_catalog(), "test-engine-1");
    ConfigurationSnapshot snapshot = engine.resolve_configuration(
        "synth-car", {"engine-stage-1", "intake"});
    CHECK(snapshot.valid);
    CHECK(snapshot.derived.power_w.value == 251000.0);
    CHECK(snapshot.derived.torque_nm.value == 500.0);
    CHECK(snapshot.derived.weight_kg.value == 1495.0);
    CHECK(snapshot.derived.performance_index == 510);
    CHECK(has(snapshot.unknown_upgrade_effects, "intake:power_w"));
    CHECK(has(snapshot.unknown_upgrade_effects, "engine-stage-1:drivetrain"));
    CHECK(has(snapshot.missing_required_data, "upgrade-effect:intake:power_delivery"));
    CHECK(snapshot.available_parameters.size() == 2);
    CHECK(snapshot.available_parameters[0].parameter_id == "brake_balance");
    CHECK(snapshot.available_parameters[1].parameter_id == "diff_accel");
    CHECK(!snapshot.configuration_hash.empty());

    ConfigurationSnapshot reordered = engine.resolve_configuration(
        "synth-car", {"intake", "engine-stage-1"});
    CHECK(reordered.configuration_hash == snapshot.configuration_hash);
    CHECK(Engine::configuration_serialization(reordered) == Engine::configuration_serialization(snapshot));
    CHECK(Engine::configuration_serialization(snapshot).find("engine=test-engine-1") != std::string::npos);
    ConfigurationSnapshot repeated = engine.resolve_configuration(
        "synth-car", {"engine-stage-1", "intake"});
    CHECK(repeated.configuration_hash == snapshot.configuration_hash);

    ConfigurationSnapshot invalid = engine.resolve_configuration("synth-car", {"engine-swap"});
    CHECK(!invalid.valid);
    CHECK(!invalid.errors.empty());
    CHECK(invalid.configuration_hash.empty());
}

void test_missing_base_is_not_invented() {
    Catalog catalog = make_catalog();
    catalog.vehicles[0].power_w = Field<double>{};
    Engine engine(catalog, "test-engine-1");
    ConfigurationSnapshot snapshot = engine.resolve_configuration(
        "synth-car", {"intake", "engine-stage-1"});
    CHECK(snapshot.valid);
    CHECK(!snapshot.derived.power_w.present);
    CHECK(has(snapshot.unknown_upgrade_effects, "engine-stage-1:power_w:derived-base-missing"));
}

void test_calculation_support_and_missing_data() {
    Engine engine(make_catalog(), "test-engine-1");
    ConfigurationSnapshot full = engine.resolve_configuration("synth-car", {});
    CHECK(full.valid);
    CHECK(full.support == vectrune::Support::full);
    CHECK(full.missing_required_data.empty());
    for (const vectrune::CalculationAssessment& calculation : full.calculations) {
        CHECK(calculation.support == vectrune::Support::full);
        CHECK(calculation.missing_fields.empty());
    }

    Catalog partial_catalog = make_catalog();
    partial_catalog.vehicles[0] = Vehicle{};
    partial_catalog.vehicles[0].vehicle_id = "synth-car";
    partial_catalog.vehicles[0].game_id = "SYNTH_TEST";
    partial_catalog.vehicles[0].drivetrain = known(std::string("RWD"));
    partial_catalog.vehicles[0].weight_kg = known(1500.0);
    Engine partial_engine(partial_catalog, "test-engine-1");
    ConfigurationSnapshot partial = partial_engine.resolve_configuration("synth-car", {});
    CHECK(partial.valid);
    CHECK(partial.support == vectrune::Support::unsupported);
    CHECK(has(partial.missing_required_data, "gearing:power_curve"));
    CHECK(has(partial.missing_required_data, "tires:front_tire_size"));
    bool saw_partial = false;
    bool saw_unsupported = false;
    for (const vectrune::CalculationAssessment& calculation : partial.calculations) {
        saw_partial = saw_partial || calculation.support == vectrune::Support::partial;
        saw_unsupported = saw_unsupported || calculation.support == vectrune::Support::unsupported;
        CHECK(!calculation.explanation.empty());
    }
    CHECK(saw_partial);
    CHECK(saw_unsupported);
}

void test_physics_calculations_are_gated_and_labeled() {
    Vehicle vehicle = make_vehicle();
    vectrune::PhysicsResult loads = vectrune::calculate_static_axle_loads(vehicle);
    CHECK(loads.support == vectrune::Support::estimated);
    CHECK(loads.has_scalar);
    CHECK(std::fabs(loads.scalar - 780.0) < 1e-9);
    CHECK(std::fabs(loads.secondary_scalar - 720.0) < 1e-9);
    CHECK(loads.unit == "kg");

    vectrune::PhysicsResult bias = vectrune::calculate_brake_bias(vehicle);
    CHECK(bias.support == vectrune::Support::estimated);
    CHECK(std::fabs(bias.scalar - 0.52) < 1e-9);
    CHECK(bias.unit == "ratio");

    vehicle.gear_count = known(4);
    vehicle.gear_ratios = {known(3.0), known(2.0), known(1.5), known(1.0)};
    vectrune::PhysicsResult gearing = vectrune::calculate_gearing(vehicle);
    CHECK(gearing.support == vectrune::Support::estimated);
    CHECK(gearing.has_scalar);
    CHECK(gearing.gears.size() == 4);
    CHECK(gearing.gears[0].acceleration_m_s2 > 0.0);
    CHECK(gearing.unit == "km/h");
    CHECK(gearing.scalar > 0.0);

    vehicle.gear_ratios.clear();
    gearing = vectrune::calculate_gearing(vehicle);
    CHECK(gearing.support == vectrune::Support::partial);
    CHECK(!gearing.has_scalar);
    CHECK(has(gearing.missing_fields, "gear_ratios"));

    Vehicle empty;
    loads = vectrune::calculate_static_axle_loads(empty);
    CHECK(loads.support == vectrune::Support::unsupported);
    CHECK(!loads.has_scalar);
}

ValidationRecord make_record() {
    ValidationRecord record;
    record.test_id = "test-1";
    record.game_id = "SYNTH_TEST";
    record.vehicle_id = "synth-car";
    record.engine_version = "test-engine-1";
    record.dataset_version = "synth-dataset-1";
    record.objective = "road";
    record.track_or_location = "synthetic-track";
    record.source = "SRC-SYNTH-TEST";
    record.verification = Verification::verified_in_game;
    record.confidence = Confidence::high;
    record.tune.push_back({"brake_balance", 50.0, "percent"});
    record.baseline_results.push_back({"lap_time", 100.0, "s", Verification::verified_in_game});
    record.generated_results.push_back({"lap_time", 99.5, "s", Verification::verified_in_game});
    return record;
}

void test_validation_records_and_comparison() {
    ValidationRecord record = make_record();
    std::vector<std::string> errors;
    CHECK(vectrune::validate_validation_record(record, &errors));
    CHECK(errors.empty());
    ValidationRecord reordered = record;
    std::reverse(reordered.tune.begin(), reordered.tune.end());
    std::reverse(reordered.baseline_results.begin(), reordered.baseline_results.end());
    std::reverse(reordered.generated_results.begin(), reordered.generated_results.end());
    CHECK(vectrune::serialize_validation_record(reordered) == vectrune::serialize_validation_record(record));
    ValidationRecord changed = record;
    changed.tune[0].value = 51.0;
    CHECK(vectrune::serialize_validation_record(changed) != vectrune::serialize_validation_record(record));
    ValidationRecord duplicate = record;
    duplicate.tune.push_back({"brake_balance", 51.0, "percent"});
    CHECK(!vectrune::validate_validation_record(duplicate, &errors));
    CHECK(has(errors, "duplicate tune parameter: brake_balance"));
    ValidationRecord nonfinite = record;
    nonfinite.generated_results[0].value = NAN;
    CHECK(!vectrune::validate_validation_record(nonfinite, &errors));

    ValidationRecord generated = record;
    generated.test_id = "test-2";
    generated.tune[0].value = 55.0;
    generated.generated_results[0].value = 99.5;
    vectrune::TuneComparison comparison = vectrune::compare_validation_records(record, generated);
    CHECK(comparison.parameter_differences.size() == 1);
    CHECK(comparison.parameter_differences[0].baseline_value == 50.0);
    CHECK(comparison.parameter_differences[0].generated_value == 55.0);
    CHECK(comparison.measurement_differences.size() == 1);
    CHECK(comparison.measurement_differences[0].measured);
    CHECK(comparison.measurement_differences[0].delta == -0.5);
    CHECK(comparison.configuration_differences.empty());

    generated.vehicle_id = "another-car";
    generated.verification = Verification::unknown;
    comparison = vectrune::compare_validation_records(record, generated);
    CHECK(has(comparison.configuration_differences, "vehicle_id"));
    CHECK(!comparison.unresolved_discrepancies.empty());

    vectrune::CalibrationRecord calibration;
    calibration.calibration_id = "cal-1";
    calibration.baseline_test_id = "test-1";
    calibration.generated_test_id = "test-2";
    calibration.objective = "road";
    calibration.revision = "rev-1";
    CHECK(vectrune::validate_calibration_record(calibration, &errors));
    calibration.generated_test_id = "test-1";
    CHECK(!vectrune::validate_calibration_record(calibration, &errors));
    CHECK(has(errors, "baseline and generated test ids must differ"));
}

}  // namespace

int main() {
    test_configuration_validation();
    test_resolution_and_unknown_effects();
    test_missing_base_is_not_invented();
    test_calculation_support_and_missing_data();
    test_physics_calculations_are_gated_and_labeled();
    test_validation_records_and_comparison();
    std::printf("catalog tests: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
