/**
 * @file types.hpp
 * @brief Core type definitions and schema structures for Layer 2 Validator
 * 
 * Defines all fundamental types, enumerations, and data structures used throughout
 * the Layer 2 validation pipeline.
 */

#pragma once

#include <nlohmann/json.hpp>
#include <cstdint>
#include <string>
#include <vector>
#include <optional>
#include <stdexcept>
#include <cmath>

using json = nlohmann::json;

namespace cfr_validator {

using Float = double;

inline bool is_finite(Float value) {
    return std::isfinite(value);
}

inline void validate_finite(Float value, const std::string& field_name) {
    if (!is_finite(value)) {
        throw std::invalid_argument(
            "Non-finite value for field: " + field_name
        );
    }
}

enum class MissionPhase {
    PREFLIGHT, TAKEOFF, CLIMB, CRUISE, DESCENT, LANDING, LOITER, EMERGENCY, UNKNOWN
};

enum class ConstraintType { HARD, SOFT };
enum class ValidationStatus { APPROVED, REJECTED, NEEDS_REFINEMENT };
enum class ConstraintStatus { PASS, FAIL, UNKNOWN };
enum class AltitudeReference { AGL, AMSL, UNKNOWN };
enum class GeofenceType { POLYGON, CORRIDOR, CIRCLE };
enum class GeofenceAction { PROHIBIT, RESTRICT, REQUIRE };
enum class RefinementStatus { SUCCESS, NO_VALID_REFINEMENT, CYCLE_DETECTED, ITERATION_LIMIT };

struct Position {
    Float latitude, longitude, altitude;
    void validate() const;
};

struct Velocity {
    Float east, north, down;
    Float ground_speed() const { return std::sqrt(east*east + north*north); }
    Float total_speed() const { return std::sqrt(east*east + north*north + down*down); }
    void validate() const;
};

struct Point2D { Float x, y; };
struct LineSegment { Point2D start, end; };
struct Polygon { std::vector<Point2D> vertices; bool is_valid() const { return vertices.size() >= 3; } };

struct AircraftState {
    Position position;
    Velocity velocity;
    Float heading, pitch, roll;
    Float airspeed, altitude_agl, altitude_amsl, vertical_velocity;
    Float fuel_remaining_percent, energy_state;
    bool is_valid, position_valid, velocity_valid, airspeed_valid;
    std::uint64_t timestamp_ms;
    void validate() const;
};

struct ConstraintSpec {
    std::string constraint_id, description;
    ConstraintType type;
    json parameters;
    void validate() const;
};

struct CommandFlightRepresentation {
    std::string schema_version, command_id, intent, layer1_notes;
    MissionPhase mission_phase;
    json parameters;
    std::vector<ConstraintSpec> constraints;
    Float confidence;
    bool clarification_needed;
    void validate() const;
};

struct ConstraintResult {
    std::string constraint_id, message;
    ConstraintStatus status;
    Float actual_value, limit_value, margin;
    std::uint32_t worst_time_s;
    bool passed() const { return status == ConstraintStatus::PASS; }
};

struct RefinementIteration {
    std::uint32_t iteration_number;
    json candidate_before, candidate_after;
    std::vector<ConstraintResult> violations_before, violations_after;
    std::string modification_description;
};

struct TrajectoryPoint {
    std::uint32_t time_s;
    Position position;
    Float altitude_agl, altitude_amsl, airspeed, ground_speed, heading, vertical_velocity;
    Float load_factor, fuel_remaining_percent;
};

struct ValidatedMissionPlan {
    std::string vmp_id, command_id, schema_version;
    std::string aircraft_model_version, environment_version, config_version;
    CommandFlightRepresentation original_cfr, validated_cfr;
    std::vector<TrajectoryPoint> predicted_trajectory;
    std::vector<ConstraintResult> constraint_results;
    std::vector<RefinementIteration> refinement_history;
    std::uint64_t aircraft_state_timestamp_ms, vmp_created_at_ms, vmp_expires_at_ms;
    bool is_expired(std::uint64_t current_time_ms) const { return current_time_ms >= vmp_expires_at_ms; }
};

struct ValidationRejection {
    std::string command_id, reason_code, reason_text, failed_stage, audit_log_id;
    std::uint64_t rejected_at_ms;
    std::vector<ConstraintResult> violated_constraints;
    std::vector<RefinementIteration> refinement_history;
    std::uint32_t refinement_iterations_attempted;
    json failed_field, context;
};

struct AircraftModel {
    std::string model_id, model_version;
    Float stall_speed_ms, max_airspeed_ms, cruise_speed_ms;
    Float service_ceiling_ft, min_safe_altitude_ft_agl;
    Float max_positive_load_factor_g, max_negative_load_factor_g;
    Float max_climb_rate_ft_s, max_descent_rate_ft_s, max_turn_rate_deg_s, max_turn_radius_ft;
    Float fuel_capacity_liters, max_endurance_hours, fuel_consumption_lph;
    bool has_control_model, is_complete;
    void validate_for_constraints(const std::vector<ConstraintSpec>& active_constraints) const;
};

struct Layer2Config {
    Float confidence_threshold, stall_speed_margin_factor, minimum_safe_altitude_ft_agl, max_positive_load_factor_g;
    std::uint32_t max_state_age_ms, simulation_horizon_s, simulation_step_s;
    std::uint32_t max_refinement_iterations, vmp_ttl_s;
    void validate() const;
};

} // namespace cfr_validator
