#include "vectrune/calculations.hpp"
#include "vectrune/catalog.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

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

using vectrune::Confidence;
using vectrune::Field;
using vectrune::Support;
using vectrune::Vehicle;
using vectrune::Verification;

template <typename T>
Field<T> known(const T& value) {
    Field<T> field;
    field.value = value;
    field.present = true;
    field.verification = Verification::community_unverified;
    field.confidence = Confidence::low;
    return field;
}

Vehicle make_rwd(double weight_kg = 1500.0) {
    Vehicle v;
    v.vehicle_id = "test-rwd";
    v.game_id = "SYNTH_TEST";
    v.make = "Test";
    v.model = "RWD";
    v.model_year = 2020;
    v.drivetrain = known(std::string("RWD"));
    v.weight_kg = known(weight_kg);
    v.front_weight_pct = known(52.0);
    return v;
}

Vehicle make_missing_weight() {
    Vehicle v = make_rwd();
    v.weight_kg.present = false;
    return v;
}

void givenCompleteVehicle_whenTirePressureHeuristic_thenEstimatedLowConfidence() {
    const auto r = vectrune::calculate_tire_pressure_heuristic(make_rwd(), "circuit");
    CHECK(r.support == Support::estimated);
    CHECK(r.confidence == Confidence::low);
    CHECK(r.has_scalar);
    CHECK(r.scalar > 0.0);
    CHECK(!r.methodology.empty());
}

void givenMissingWeight_whenTirePressureHeuristic_thenPartialAndNoScalar() {
    const auto r = vectrune::calculate_tire_pressure_heuristic(make_missing_weight(), "circuit");
    // front_weight_pct is still present, so support is partial, not unsupported.
    CHECK(r.support == Support::partial);
    CHECK(!r.missing_fields.empty());
    CHECK(std::find(r.missing_fields.begin(), r.missing_fields.end(), "weight_kg") != r.missing_fields.end());
    CHECK(!r.has_scalar);
}

void givenDragObjective_whenDifferentialHeuristic_thenHigherAccelLock() {
    const auto circuit = vectrune::calculate_differential_heuristic(make_rwd(), "circuit");
    const auto drag = vectrune::calculate_differential_heuristic(make_rwd(), "drag");
    CHECK(circuit.support == Support::estimated);
    CHECK(drag.support == Support::estimated);
    CHECK(drag.has_scalar);
    CHECK(circuit.has_scalar);
    CHECK(drag.scalar > circuit.scalar);
}

void givenUnknownObjective_whenDifferentialHeuristic_thenStillEstimated() {
    const auto r = vectrune::calculate_differential_heuristic(make_rwd(), "unknown-objective");
    CHECK(r.support == Support::estimated);
    CHECK(r.confidence == Confidence::low);
    CHECK(r.has_scalar);
}

void givenCompleteVehicle_whenSpringRateHeuristic_thenPositiveRates() {
    const auto r = vectrune::calculate_spring_rate_heuristic(make_rwd(1600.0), "circuit");
    CHECK(r.support == Support::estimated);
    CHECK(r.has_scalar);
    CHECK(r.scalar > 0.0);
    CHECK(r.secondary_scalar > 0.0);
}

}  // namespace

int main() {
    givenCompleteVehicle_whenTirePressureHeuristic_thenEstimatedLowConfidence();
    givenMissingWeight_whenTirePressureHeuristic_thenPartialAndNoScalar();
    givenDragObjective_whenDifferentialHeuristic_thenHigherAccelLock();
    givenUnknownObjective_whenDifferentialHeuristic_thenStillEstimated();
    givenCompleteVehicle_whenSpringRateHeuristic_thenPositiveRates();
    std::printf("heuristic tests: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
