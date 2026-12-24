#include "vectrune/tuning_engine.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>

using namespace vectrune;

static int g_failures = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        std::cerr << "FAIL: " << #cond << " at " << __FILE__ << ":" << __LINE__ << "\n"; \
        ++g_failures; \
    } \
} while (0)

Vehicle make_test_vehicle() {
    Vehicle v;
    v.vehicle_id = "test-vehicle";
    v.game_id = "fm2023";
    v.make = "Test";
    v.model = "Car";
    v.weight_kg = {1400.0, true, Verification::estimate, Confidence::medium};
    v.front_weight_pct = {52.0, true, Verification::estimate, Confidence::medium};
    v.drivetrain = {"RWD", true, Verification::estimate, Confidence::medium};
    v.power_w = {250000.0, true, Verification::estimate, Confidence::low};
    return v;
}

void test_discipline_roundtrip() {
    CHECK(discipline_from_string(discipline_to_string(DrivingDiscipline::circuit_racing)) == DrivingDiscipline::circuit_racing);
    CHECK(discipline_from_string("unknown") == DrivingDiscipline::unknown);
    CHECK(discipline_to_string(DrivingDiscipline::drag_racing) == "drag_racing");
}

void test_generate_tune_reports_missing() {
    Vehicle v = make_test_vehicle();
    // Intentionally omit gearing data
    TuneObjective obj;
    obj.discipline = DrivingDiscipline::circuit_racing;
    obj.primary_goal = "consistent_handling";

    TuneResult r = generate_tune(v, obj);
    CHECK(r.vehicle_id == "test-vehicle");
    CHECK(!r.parameters.empty());
    CHECK(std::find(r.missing_inputs.begin(), r.missing_inputs.end(), "gear_ratios") != r.missing_inputs.end());
    CHECK(r.overall_confidence == Confidence::low);
    CHECK(!r.explanations.empty());
    CHECK(r.summary.find("Heuristic") != std::string::npos);
}

void test_generate_tune_with_partial_data() {
    Vehicle v = make_test_vehicle();
    TuneObjective obj;
    obj.discipline = DrivingDiscipline::drift;

    TuneResult r = generate_tune(v, obj);
    bool found_tire = false;
    for (const auto& p : r.parameters) {
        if (p.parameter_id == "tire_pressure_psi") {
            found_tire = true;
            CHECK(std::isfinite(p.value) || p.support == Support::unsupported);
        }
    }
    CHECK(found_tire);
}

void test_validate_rejects_extreme() {
    Vehicle v = make_test_vehicle();
    TuneObjective obj;
    obj.discipline = DrivingDiscipline::road_racing;
    TuneResult r = generate_tune(v, obj);

    // Force an extreme pressure if present
    for (auto& p : r.parameters) {
        if (p.parameter_id.find("pressure") != std::string::npos) {
            p.value = 100.0;
        }
    }

    std::vector<ConstraintViolation> violations;
    bool ok = validate_tune(r, v, &violations);
    CHECK(!ok);
    CHECK(!violations.empty());
}

void test_serialize() {
    Vehicle v = make_test_vehicle();
    TuneObjective obj;
    obj.discipline = DrivingDiscipline::speed_focus;
    TuneResult r = generate_tune(v, obj);
    std::string s = serialize_tune_result(r);
    CHECK(s.find("test-vehicle") != std::string::npos);
    CHECK(s.find("speed_focus") != std::string::npos);
    CHECK(s.find("algorithm_version") != std::string::npos);
}

void test_generate_tune_is_deterministic() {
    Vehicle v = make_test_vehicle();
    TuneObjective obj;
    obj.discipline = DrivingDiscipline::circuit_racing;
    TuneResult first = generate_tune(v, obj, {"synthetic-upgrade"});
    TuneResult second = generate_tune(v, obj, {"synthetic-upgrade"});
    CHECK(serialize_tune_result(first) == serialize_tune_result(second));
    CHECK(first.parameters.size() == second.parameters.size());
    for (std::size_t i = 0; i < first.parameters.size(); ++i) {
        CHECK(first.parameters[i].parameter_id == second.parameters[i].parameter_id);
        CHECK(first.parameters[i].value == second.parameters[i].value);
    }
}

int main() {
    test_discipline_roundtrip();
    test_generate_tune_reports_missing();
    test_generate_tune_with_partial_data();
    test_validate_rejects_extreme();
    test_serialize();
    test_generate_tune_is_deterministic();

    if (g_failures == 0) {
        std::cout << "tuning_engine tests: all passed\n";
        return 0;
    }
    std::cerr << "tuning_engine tests: " << g_failures << " failures\n";
    return 1;
}
