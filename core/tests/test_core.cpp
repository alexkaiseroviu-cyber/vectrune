// Minimal dependency-free test runner. Each CHECK failure is reported with file and line.
#include "vectrune/calculations.hpp"
#include "vectrune/vectrune.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {

int g_pass = 0;
int g_fail = 0;

#define CHECK(cond)                                                                 \
    do {                                                                            \
        if (cond) {                                                                 \
            ++g_pass;                                                               \
        } else {                                                                    \
            ++g_fail;                                                               \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);    \
        }                                                                           \
    } while (0)

#define REQUIRE_OK(call)                                                          \
    do {                                                                          \
        const vr_status s_ = (call);                                              \
        if (s_ != VR_OK) {                                                         \
            ++g_fail;                                                              \
            std::fprintf(stderr, "FAIL %s:%d: %s -> %s\n", __FILE__, __LINE__,    \
                         #call, vr_status_string(s_));                             \
        }                                                                         \
    } while (0)

const std::map<std::string, vr_unit> kUnits = {
    {"kg", VR_UNIT_KG}, {"lb", VR_UNIT_LB}, {"m", VR_UNIT_M}, {"mm", VR_UNIT_MM},
    {"in", VR_UNIT_IN}, {"kpa", VR_UNIT_KPA}, {"psi", VR_UNIT_PSI}, {"bar", VR_UNIT_BAR},
    {"ms", VR_UNIT_MS}, {"kmh", VR_UNIT_KMH}, {"mph", VR_UNIT_MPH}, {"nm", VR_UNIT_NM},
    {"lbft", VR_UNIT_LBFT}, {"w", VR_UNIT_W}, {"kw", VR_UNIT_KW}, {"hp", VR_UNIT_HP},
};

bool close_rel(double a, double b, double rel) {
    const double scale = std::fmax(1.0, std::fmax(std::fabs(a), std::fabs(b)));
    return std::fabs(a - b) <= rel * scale;
}

void test_abi_version() {
    CHECK(vr_abi_version() == VR_ABI_VERSION);
    CHECK(VR_ABI_VERSION == 1);
    CHECK(std::strlen(vr_status_string(VR_OK)) > 0);
    CHECK(std::strlen(vr_rule_id(0)) > 0);
    CHECK(std::strlen(vr_rule_id(99)) == 0);
}

void test_golden_conversions() {
    std::ifstream in(std::string(VR_GOLDEN_DIR) + "/conversions.golden");
    CHECK(in.good());
    std::string line;
    int rows = 0;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        std::string from, to;
        double input = 0.0, expected = 0.0;
        ss >> from >> to >> input >> expected;
        double got = 0.0;
        const vr_status s = vr_convert(input, kUnits.at(from), kUnits.at(to), &got);
        CHECK(s == VR_OK);
        CHECK(close_rel(got, expected, 1e-9));
        ++rows;
    }
    CHECK(rows == 9);
}

void test_unit_round_trip() {
    const std::vector<std::vector<std::string>> groups = {
        {"kg", "lb"}, {"m", "mm", "in"}, {"kpa", "psi", "bar"},
        {"ms", "kmh", "mph"}, {"nm", "lbft"}, {"w", "kw", "hp"},
    };
    for (const auto& g : groups) {
        for (const auto& a : g) {
            for (const auto& b : g) {
                double mid = 0.0, back = 0.0;
                CHECK(vr_convert(3.7, kUnits.at(a), kUnits.at(b), &mid) == VR_OK);
                CHECK(vr_convert(mid, kUnits.at(b), kUnits.at(a), &back) == VR_OK);
                CHECK(close_rel(back, 3.7, 1e-12));
            }
        }
    }
}

void test_unit_errors() {
    double out = 0.0;
    CHECK(vr_convert(1.0, VR_UNIT_LB, VR_UNIT_M, &out) == VR_ERR_UNIT);
    CHECK(vr_convert(1.0, VR_UNIT_KG, VR_UNIT_KG, nullptr) == VR_ERR_NULL_ARG);
    CHECK(vr_convert(NAN, VR_UNIT_KG, VR_UNIT_LB, &out) == VR_ERR_NONFINITE);
    CHECK(vr_convert(INFINITY, VR_UNIT_KG, VR_UNIT_LB, &out) == VR_ERR_NONFINITE);
    CHECK(vr_convert(1.0, static_cast<vr_unit>(99), VR_UNIT_KG, &out) == VR_ERR_UNIT);
}

void test_range_boundaries() {
    // Anti-roll bar style range, using synthetic bounds (1..65 step 1) only to exercise the check.
    CHECK(vr_check_range(1, 1, 65, 1) == VR_OK);
    CHECK(vr_check_range(65, 1, 65, 1) == VR_OK);
    CHECK(vr_check_range(0.5, 1, 65, 1) == VR_ERR_BELOW_MIN);
    CHECK(vr_check_range(65.5, 1, 65, 1) == VR_ERR_ABOVE_MAX);
    CHECK(vr_check_range(1.5, 1, 65, 1) == VR_ERR_OFF_STEP);
    CHECK(vr_check_range(1.5, 1, 65, 0.5) == VR_OK);
    CHECK(vr_check_range(0.99999999999, 1, 65, 1) == VR_OK);  // within rounding tolerance
    CHECK(vr_check_range(1.1, 1, 65, 0.1) == VR_OK);
    CHECK(vr_check_range(40, 40, 70, 1) == VR_OK);
    CHECK(vr_check_range(70, 40, 70, 1) == VR_OK);
    CHECK(vr_check_range(39.9, 40, 70, 1) == VR_ERR_BELOW_MIN);
}

void test_range_bad_definitions() {
    CHECK(vr_check_range(1, 5, 5, 1) == VR_ERR_BAD_RANGE);   // min == max
    CHECK(vr_check_range(1, 6, 5, 1) == VR_ERR_BAD_RANGE);   // min > max
    CHECK(vr_check_range(1, 1, 5, 0) == VR_ERR_BAD_RANGE);   // step zero
    CHECK(vr_check_range(1, 1, 5, -1) == VR_ERR_BAD_RANGE);  // step negative
    CHECK(vr_check_range(NAN, 1, 5, 1) == VR_ERR_NONFINITE);
}

vr_build valid_build() {
    vr_build b{};
    b.drivetrain = VR_DRIVE_RWD;
    b.car_class = 3;
    b.performance_index = 500;
    b.tire_width_front_mm = 245;
    b.tire_width_rear_mm = 265;
    b.weight_kg = 1500;
    b.front_weight_pct = 52.0;
    return b;
}

void test_build_valid_and_front_rear_widths_differ() {
    vr_build b = valid_build();
    uint32_t mask = 0xFFFF;
    CHECK(vr_validate_build(&b, &mask) == VR_OK);
    CHECK(mask == 0);
    b.tire_width_front_mm = 205;
    b.tire_width_rear_mm = 285;  // different front and rear widths are legal
    CHECK(vr_validate_build(&b, &mask) == VR_OK);
    CHECK(mask == 0);
}

void test_build_each_rule_fires_alone() {
    struct Case {
        const char* name;
        void (*mutate)(vr_build&);
        uint32_t expected;
    };
    const Case cases[] = {
        {"drivetrain", [](vr_build& b) { b.drivetrain = 7; }, VR_RULE_DRIVETRAIN},
        {"class", [](vr_build& b) { b.car_class = 8; }, VR_RULE_CAR_CLASS},
        {"pi_low", [](vr_build& b) { b.performance_index = 99; }, VR_RULE_PERFORMANCE_IDX},
        {"pi_high", [](vr_build& b) { b.performance_index = 1000; }, VR_RULE_PERFORMANCE_IDX},
        {"front_width", [](vr_build& b) { b.tire_width_front_mm = 0; }, VR_RULE_TIRE_WIDTH_FRONT},
        {"rear_width", [](vr_build& b) { b.tire_width_rear_mm = -5; }, VR_RULE_TIRE_WIDTH_REAR},
        {"weight", [](vr_build& b) { b.weight_kg = 0; }, VR_RULE_WEIGHT},
        {"front_pct_100", [](vr_build& b) { b.front_weight_pct = 100; }, VR_RULE_FRONT_WEIGHT_PCT},
        {"front_pct_nan", [](vr_build& b) { b.front_weight_pct = NAN; }, VR_RULE_FRONT_WEIGHT_PCT},
    };
    for (const auto& c : cases) {
        vr_build b = valid_build();
        c.mutate(b);
        uint32_t mask = 0;
        const vr_status s = vr_validate_build(&b, &mask);
        CHECK(s == VR_ERR_INVALID_BUILD);
        if (mask != c.expected) {
            std::fprintf(stderr, "case %s: mask %u expected %u\n", c.name, mask, c.expected);
        }
        CHECK(mask == c.expected);
    }
}

void test_build_null_args() {
    uint32_t mask = 0;
    vr_build b = valid_build();
    CHECK(vr_validate_build(nullptr, &mask) == VR_ERR_NULL_ARG);
    CHECK(vr_validate_build(&b, nullptr) == VR_ERR_NULL_ARG);
}

void test_value_result_requires_explanation() {
    vr_value_result r{};
    CHECK(vr_value_result_make(1.0, VR_UNIT_KG, "weight", 1, VR_PROV_ESTIMATE, VR_CONF_LOW, &r) == VR_OK);
    CHECK(r.reason_id == 1);
    CHECK(std::strcmp(r.setting_key, "weight") == 0);
    CHECK(vr_value_result_make(1.0, VR_UNIT_KG, "weight", 0, VR_PROV_ESTIMATE, VR_CONF_LOW, &r) == VR_ERR_NO_EXPLANATION);
    CHECK(vr_value_result_make(1.0, VR_UNIT_KG, "weight", 1, VR_PROV_UNKNOWN, VR_CONF_LOW, &r) == VR_ERR_NO_EXPLANATION);
    const std::string long_key(64, 'k');
    CHECK(vr_value_result_make(1.0, VR_UNIT_KG, long_key.c_str(), 1, VR_PROV_ESTIMATE, VR_CONF_LOW, &r) == VR_ERR_BAD_ARG);
    CHECK(vr_value_result_make(1.0, VR_UNIT_KG, "", 1, VR_PROV_ESTIMATE, VR_CONF_LOW, &r) == VR_ERR_BAD_ARG);
    CHECK(vr_value_result_make(1.0, VR_UNIT_KG, nullptr, 1, VR_PROV_ESTIMATE, VR_CONF_LOW, &r) == VR_ERR_NULL_ARG);
}

// FNV-1a over the raw bytes of a fixed computation. Same input must give the same bytes every run.
uint64_t fnv1a(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ULL;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

std::vector<unsigned char> run_fixed_computation() {
    std::vector<unsigned char> bytes;
    const vr_unit units[] = {VR_UNIT_KG, VR_UNIT_LB, VR_UNIT_M, VR_UNIT_MM, VR_UNIT_IN, VR_UNIT_KPA,
                             VR_UNIT_PSI, VR_UNIT_BAR, VR_UNIT_MS, VR_UNIT_KMH, VR_UNIT_MPH, VR_UNIT_NM,
                             VR_UNIT_LBFT, VR_UNIT_W, VR_UNIT_KW, VR_UNIT_HP};
    for (int i = 0; i < 16; ++i) {
        for (int j = 0; j < 16; ++j) {
            for (int k = 0; k < 40; ++k) {
                double out = 0.0;
                const double input = 0.37 * k - 3.1;
                const vr_status s = vr_convert(input, units[i], units[j], &out);
                const unsigned char* raw = reinterpret_cast<const unsigned char*>(&out);
                bytes.push_back(static_cast<unsigned char>(s));
                bytes.insert(bytes.end(), raw, raw + sizeof(double));
            }
        }
    }
    return bytes;
}

void test_determinism_1000_runs() {
    const std::vector<unsigned char> first = run_fixed_computation();
    const uint64_t expected = fnv1a(first.data(), first.size());
    int mismatches = 0;
    for (int run = 0; run < 1000; ++run) {
        const std::vector<unsigned char> again = run_fixed_computation();
        if (again != first || fnv1a(again.data(), again.size()) != expected) ++mismatches;
    }
    CHECK(mismatches == 0);
    CHECK(first.size() == 16 * 16 * 40 * (1 + sizeof(double)));
}

void test_ratio_unit_is_isolated() {
    double out = 0.0;
    CHECK(vr_convert(0.5, VR_UNIT_RATIO, VR_UNIT_RATIO, &out) == VR_OK);
    CHECK(out == 0.5);
    CHECK(vr_convert(0.5, VR_UNIT_RATIO, VR_UNIT_KG, &out) == VR_ERR_UNIT);
}

void test_placeholder_calibration_shape() {
    for (int d = 0; d <= 5; ++d) {
        vr_calibration c{};
        REQUIRE_OK(vr_calibration_placeholder(static_cast<vr_discipline>(d), &c));
        CHECK(c.version == VR_CALIBRATION_VERSION);
        CHECK(std::isfinite(c.arb_front_bias));
        CHECK(c.camber_front_pos > 0 && c.camber_front_pos < 1);
        CHECK(c.camber_rear_pos > 0 && c.camber_rear_pos < 1);
        CHECK(c.diff_accel_lock > 0 && c.diff_accel_lock < 1);
        CHECK(c.diff_decel_lock > 0 && c.diff_decel_lock < 1);
    }
    vr_calibration c{};
    CHECK(vr_calibration_placeholder(static_cast<vr_discipline>(99), &c) == VR_ERR_BAD_ARG);
    CHECK(vr_calibration_placeholder(VR_DISC_DRAG, nullptr) == VR_ERR_NULL_ARG);
}

void test_baseline_rejects_bad_input() {
    vr_calibration c{};
    REQUIRE_OK(vr_calibration_placeholder(VR_DISC_ROAD_TRACK, &c));
    vr_baseline_tune t{};
    vr_build b = valid_build();

    vr_build bad = b;
    bad.performance_index = 5;
    CHECK(vr_baseline_tune_generate(&bad, &c, &t) == VR_ERR_INVALID_BUILD);
    CHECK(vr_baseline_tune_generate(&b, &c, nullptr) == VR_ERR_NULL_ARG);
    CHECK(vr_baseline_tune_generate(&b, nullptr, &t) == VR_ERR_NULL_ARG);
    CHECK(vr_baseline_tune_generate(nullptr, &c, &t) == VR_ERR_NULL_ARG);

    vr_calibration badc = c;
    badc.version = 99;
    CHECK(vr_baseline_tune_generate(&b, &badc, &t) == VR_ERR_BAD_ARG);
    badc = c; badc.arb_front_bias = NAN;
    CHECK(vr_baseline_tune_generate(&b, &badc, &t) == VR_ERR_BAD_ARG);
    badc = c; badc.brake_front_bias = 0.9;  // bias beyond (-0.5, 0.5)
    CHECK(vr_baseline_tune_generate(&b, &badc, &t) == VR_ERR_BAD_ARG);
    badc = c; badc.camber_front_pos = 1.5;
    CHECK(vr_baseline_tune_generate(&b, &badc, &t) == VR_ERR_BAD_ARG);
    badc = c; badc.diff_decel_lock = -0.1;
    CHECK(vr_baseline_tune_generate(&b, &badc, &t) == VR_ERR_BAD_ARG);
}

void test_baseline_every_value_explained() {
    vr_calibration c{};
    REQUIRE_OK(vr_calibration_placeholder(VR_DISC_DRIFT, &c));
    vr_build b = valid_build();
    vr_baseline_tune t;
    REQUIRE_OK(vr_baseline_tune_generate(&b, &c, &t));

    const vr_value_result* all[] = {
        &t.arb_front, &t.arb_rear, &t.spring_front, &t.spring_rear,
        &t.rebound_front, &t.rebound_rear, &t.bump_front, &t.bump_rear,
        &t.brake_front, &t.brake_rear, &t.diff_accel, &t.diff_decel,
        &t.camber_front, &t.camber_rear,
    };
    for (const vr_value_result* v : all) {
        CHECK(v != nullptr);
        CHECK(v->reason_id != VR_REASON_NONE);
        CHECK(v->provenance_status == VR_PROV_ESTIMATE);
        CHECK(v->confidence == VR_CONF_LOW);
        CHECK(v->unit == VR_UNIT_RATIO);
        CHECK(v->value > 0.0 && v->value < 1.0);
        CHECK(std::strlen(v->setting_key) > 0);
    }

    const std::pair<const vr_value_result*, const vr_value_result*> pairs[] = {
        {&t.arb_front, &t.arb_rear}, {&t.spring_front, &t.spring_rear},
        {&t.rebound_front, &t.rebound_rear}, {&t.bump_front, &t.bump_rear},
        {&t.brake_front, &t.brake_rear},
    };
    for (const auto& pr : pairs) {
        CHECK(std::fabs(pr.first->value + pr.second->value - 1.0) < 1e-9);
    }

    CHECK(t.arb_front.reason_id == VR_REASON_ARB);
    CHECK(t.spring_front.reason_id == VR_REASON_SPRING);
    CHECK(t.rebound_front.reason_id == VR_REASON_DAMPING);
    CHECK(t.bump_front.reason_id == VR_REASON_DAMPING);
    CHECK(t.brake_front.reason_id == VR_REASON_BRAKE);
    CHECK(t.diff_accel.reason_id == VR_REASON_DIFF);
    CHECK(t.camber_front.reason_id == VR_REASON_CAMBER);
    CHECK(std::strcmp(t.arb_front.setting_key, "arb.front") == 0);
}

void test_baseline_follows_weight_distribution() {
    vr_calibration c{};
    REQUIRE_OK(vr_calibration_placeholder(VR_DISC_ROAD_TRACK, &c));
    vr_build b = valid_build();
    b.front_weight_pct = 40.0;
    vr_baseline_tune t40;
    REQUIRE_OK(vr_baseline_tune_generate(&b, &c, &t40));
    b.front_weight_pct = 60.0;
    vr_baseline_tune t60;
    REQUIRE_OK(vr_baseline_tune_generate(&b, &c, &t60));

    CHECK(t60.spring_front.value > t40.spring_front.value);
    CHECK(t60.arb_front.value > t40.arb_front.value);
    CHECK(t60.brake_front.value > t40.brake_front.value);
    // Clamping keeps both axles meaningful at weight extremes.
    CHECK(t40.arb_rear.value >= 0.02 && t40.arb_rear.value <= 0.98);
    CHECK(t60.arb_front.value >= 0.02 && t60.arb_front.value <= 0.98);
}

void test_baseline_determinism_500_runs() {
    vr_calibration c{};
    REQUIRE_OK(vr_calibration_placeholder(VR_DISC_TOUGE, &c));
    vr_build b = valid_build();
    vr_baseline_tune first;
    REQUIRE_OK(vr_baseline_tune_generate(&b, &c, &first));
    int mismatches = 0;
    for (int run = 0; run < 500; ++run) {
        vr_baseline_tune again;
        if (vr_baseline_tune_generate(&b, &c, &again) != VR_OK ||
            std::memcmp(&first, &again, sizeof(first)) != 0) {
            ++mismatches;
        }
    }
    CHECK(mismatches == 0);
}

}  // namespace

void test_phase4_heuristics() {
  vectrune::Vehicle v;
  v.weight_kg.present = true;
  v.weight_kg.value = 1400.0;
  v.weight_kg.verification = vectrune::Verification::estimate;
  v.front_weight_pct.present = true;
  v.front_weight_pct.value = 55.0;
  v.front_weight_pct.verification = vectrune::Verification::estimate;
  v.drivetrain.present = true;
  v.drivetrain.value = "RWD";
  v.drivetrain.verification = vectrune::Verification::estimate;
  auto tire = calculate_tire_pressure_heuristic(v, "circuit");
  CHECK(tire.support == vectrune::Support::estimated);
  CHECK(tire.confidence == vectrune::Confidence::low);
  auto spring = calculate_spring_rate_heuristic(v, "circuit");
  CHECK(spring.support == vectrune::Support::estimated);
  ++g_pass;
}

int main() {
    test_abi_version();
    test_golden_conversions();
    test_unit_round_trip();
    test_unit_errors();
    test_range_boundaries();
    test_range_bad_definitions();
    test_build_valid_and_front_rear_widths_differ();
    test_build_each_rule_fires_alone();
    test_build_null_args();
    test_value_result_requires_explanation();
    test_determinism_1000_runs();
    test_ratio_unit_is_isolated();
    test_placeholder_calibration_shape();
    test_baseline_rejects_bad_input();
    test_baseline_every_value_explained();
    test_baseline_follows_weight_distribution();
    test_baseline_determinism_500_runs();
    std::printf("core tests: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
