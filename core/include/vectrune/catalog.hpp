#ifndef VECTRUNE_CATALOG_HPP
#define VECTRUNE_CATALOG_HPP

#include "vectrune/provenance.hpp"
#include <string>
#include <vector>

namespace vectrune {

enum class Verification {
    unknown,
    verified_in_game,
    verified_official,
    observed_unchecked,
    licensed_unverified,
    community_unverified,
    estimate,
};
enum class Confidence { low, medium, high };
enum class Support { full, partial, estimated, unsupported };
enum class Compatibility { unknown, all_vehicles, selected_vehicles };

template <typename T>
struct Field {
    T value{};
    bool present = false;
    Verification verification = Verification::unknown;
    Confidence confidence = Confidence::low;
    // Optional embedded sources. Legacy four-member aggregate initializers remain valid.
    std::vector<FieldSource> provenance;
};
struct CurvePoint { double rpm = 0.0; Field<double> value; };

struct Vehicle {
    std::string vehicle_id;
    std::string game_id;
    std::string make;
    std::string model;
    int model_year = 0;
    int car_class = 0;
    int performance_index = 0;
    Field<std::string> drivetrain;
    int revision = 1;
    Field<double> weight_kg;
    Field<double> front_weight_pct;
    Field<double> power_w;
    Field<double> torque_nm;
    Field<double> displacement_l;
    Field<std::string> engine_type;
    Field<std::string> aspiration;
    Field<double> wheelbase_m;
    Field<double> front_track_m;
    Field<double> rear_track_m;
    Field<double> tire_diameter_m;
    Field<double> redline_rpm;
    Field<double> final_drive_ratio;
    Field<std::string> front_tire_size;
    Field<std::string> rear_tire_size;
    Field<std::string> front_tire_compound;
    Field<std::string> rear_tire_compound;
    Field<int> gear_count;
    std::vector<Field<double>> gear_ratios;
    Field<std::string> gearbox;
    Field<std::string> differential;
    Field<std::string> suspension;
    Field<std::string> brakes;
    Field<std::string> aero;
    std::vector<CurvePoint> power_curve;
    std::vector<CurvePoint> torque_curve;
    std::vector<std::string> available_upgrade_ids;
    // Vehicle identity/version and per-field evidence travel with the record.
    VehicleEvidence evidence;
};

struct UpgradeEffect {
    Field<double> power_w;
    Field<double> torque_nm;
    Field<double> weight_kg;
    Field<double> performance_index;
    Field<std::string> drivetrain;
    std::vector<std::string> tuning_parameter_changes;
    std::vector<std::string> tuning_range_changes;
};
struct Upgrade {
    std::string upgrade_id;
    std::string game_id;
    std::string category;
    int revision = 1;
    Compatibility compatibility = Compatibility::unknown;
    std::vector<std::string> compatible_vehicle_ids;
    std::vector<std::string> dependencies;
    std::vector<std::string> conflicts;
    std::vector<std::string> unlock_requirements;
    UpgradeEffect effects;
};
struct ParameterRange {
    std::string parameter_id;
    std::string game_id;
    std::string unit;
    int revision = 1;
    Compatibility compatibility = Compatibility::unknown;
    std::vector<std::string> compatible_vehicle_ids;
    std::vector<std::string> required_upgrades;
    bool range_known = false;
    double minimum = 0.0;
    double maximum = 0.0;
    double step = 0.0;
    bool default_known = false;
    double default_value = 0.0;
    Verification verification = Verification::unknown;
    Confidence confidence = Confidence::low;
};
struct Catalog {
    std::string dataset_version;
    std::vector<Vehicle> vehicles;
    std::vector<Upgrade> upgrades;
    std::vector<ParameterRange> parameters;
};
struct CalculationAssessment {
    std::string calculation;
    Support support = Support::unsupported;
    std::vector<std::string> missing_fields;
    std::string explanation;
};
struct ConfigurationSnapshot {
    bool valid = false;
    std::string vehicle_id;
    std::string game_id;
    std::string engine_version;
    std::string dataset_version;
    Vehicle original;
    Vehicle derived;
    std::vector<std::string> installed_upgrades;
    std::vector<ParameterRange> available_parameters;
    std::vector<std::string> missing_required_data;
    std::vector<std::string> unknown_upgrade_effects;
    std::vector<CalculationAssessment> calculations;
    std::vector<std::string> errors;
    Support support = Support::unsupported;
    std::string configuration_hash;
    // Separate from structural validity; never inferred from legacy source labels.
    bool production_ready = false;
};
class Engine {
public:
    Engine(Catalog catalog, std::string engine_version);
    const Catalog& catalog() const { return catalog_; }
    bool validate_configuration(const std::string& vehicle_id,
                                const std::vector<std::string>& selected_upgrades,
                                std::vector<std::string>* errors) const;
    // Legacy structural path, never production certified.
    ConfigurationSnapshot resolve_configuration(
        const std::string& vehicle_id,
        const std::vector<std::string>& selected_upgrades) const;
    // Evidence-aware path: explicit evidence overrides embedded vehicle evidence.
    ConfigurationSnapshot resolve_configuration(
        const std::string& vehicle_id,
        const std::vector<std::string>& selected_upgrades,
        const std::vector<VehicleEvidence>& evidence) const;
    static std::vector<CalculationAssessment> assess_calculations(
        const ConfigurationSnapshot& snapshot);
    static std::string configuration_serialization(const ConfigurationSnapshot& snapshot);
    static std::string configuration_hash(const ConfigurationSnapshot& snapshot);
private:
    Catalog catalog_;
    std::string engine_version_;
};
} // namespace vectrune
#endif
