/**
 * @file types.hpp
 * @brief Core type definitions and schema structures for Layer 2 Validator
 * 
 * Defines all fundamental types, enumerations, and data structures used throughout
 * the Layer 2 validation pipeline. These types form the contract between Layer 1
 * (CFR producer) and Layer 2 (validator).
 * 
 * CRITICAL: This file establishes the semantic boundary. Layer 2 does NOT reinterpret
 * natural language or invent missing semantic information.
 */

#pragma once

#include <nlohmann/json.hpp>
#include <cstdint>
#include <string>
#include <vector>
#include <optional>
#include <stdexcept>
#include <limits>
#include <cmath>

using json = nlohmann::json;

namespace cfr_validator {

// ============================================================================
// NUMERIC TYPES AND VALIDATION
// ============================================================================

/**
 * @brief Type alias for all floating-point aircraft/environment values
 * 
 * CRITICAL: All floating-point values must be validated for finite values.
 * NaN, ±Infinity are rejection conditions, not silent-clamp conditions.
 */
using Float = double;

/**
 * @brief Check if a floating-point value is finite and valid
 * @param value Value to check
 * @return true if finite, false if NaN or ±Infinity
 */
inline bool is_finite(Float value) {
    return std::isfinite(value);
}

/**
 * @brief Check if a floating-point value is finite; throw if not
 * @param value Value to validate
 * @param field_name Field name for error message
 * @throws std::invalid_argument if value is not finite
 */
inline void validate_finite(Float value, const std::string& field_name) {
    if (!is_finite(value)) {
        throw std::invalid_argument(
            "Non-finite value for field: " + field_name + 
            " (value=" + std::to_string(value) + ")"
        );
    }
}

// ============================================================================
// ENUMERATIONS
// ============================================================================

/**
 * @brief Mission phase enumeration
 */
enum class MissionPhase {
    PREFLIGHT, TAKEOFF, CLIMB, CRUISE, DESCENT, LANDING, LOITER, EMERGENCY, UNKNOWN
};

/**
 * @brief Constraint severity classification
 */
enum class ConstraintType {
    HARD, SOFT
};

/**
 * @brief Validation result status
 */
enum class ValidationStatus {
    APPROVED, REJECTED, NEEDS_REFINEMENT
};

/**
 * @brief Constraint evaluation status
 */
enum class ConstraintStatus {
    PASS, FAIL, UNKNOWN
};

/**
 * @brief Altitude reference frame
 */
enum class AltitudeReference {
    AGL, AMSL, UNKNOWN
};

/**
 * @brief Geofence type
 */
enum class GeofenceType {
    POLYGON, CORRIDOR, CIRCLE
};

/**
 * @brief Geofence action
 */
enum class GeofenceAction {
    PROHIBIT, RESTRICT, REQUIRE
};

/**
 * @brief Refinement status
 */
enum class RefinementStatus {
    SUCCESS, NO_VALID_REFINEMENT, CYCLE_DETECTED, ITERATION_LIMIT
};

// ============================================================================
// GEOMETRIC TYPES
// ============================================================================

/**
 * @brief 3D position (latitude, longitude, altitude)
 */
struct Position {
    Float latitude;
    Float longitude;
    Float altitude;
    
    void validate() const {
        validate_finite(latitude, "latitude");
        validate_finite(longitude, "longitude");
        validate_finite(altitude, "altitude");
        
        if (latitude < -90.0 || latitude > 90.0) {
            throw std::invalid_argument("Latitude out of range: " + std::to_string(latitude));
        }
        if (longitude < -180.0 || longitude > 180.0) {
            throw std::invalid_argument("Longitude out of range: " + std::to_string(longitude));
        }
    }
};

/**
 * @brief 3D velocity (east, north, down components)
 */
struct Velocity {
    Float east, north, down;
    
    Float ground_speed() const {
        return std::sqrt(east * east + north * north);
    }
    
    Float total_speed() const {
        return std::sqrt(east * east + north * north + down * down);
    }
    
    void validate() const {
        validate_finite(east, "velocity.east");
        validate_finite(north, "velocity.north");
        validate_finite(down, "velocity.down");
    }
};

struct Point2D {
    Float x, y;
};

struct LineSegment {
    Point2D start, end;
};

struct Polygon {
    std::vector<Point2D> vertices;
    
    bool is_valid() const {
        return vertices.size() >= 3;
    }
};

// ============================================================================
// AIRCRAFT STATE
// ============================================================================

struct AircraftState {
    Position position;
    Velocity velocity;
    Float heading, pitch, roll;
    Float airspeed;
    Float altitude_agl, altitude_amsl;
    Float vertical_velocity;
    Float fuel_remaining_percent;
    Float energy_state;
    
    bool is_valid;
    bool position_valid, velocity_valid, airspeed_valid;
    
    std::uint64_t timestamp_ms;
    
    void validate() const;
};

// ============================================================================
// COMMAND FLIGHT REPRESENTATION (CFR) - LAYER 1 OUTPUT
// ============================================================================

struct ConstraintSpec {
    std::string constraint_id;
    ConstraintType type;
    std::string description;
    json parameters;
    
    void validate() const {
        if (constraint_id.empty()) {
            throw std::invalid_argument("Constraint ID cannot be empty");
        }
        if (description.empty()) {
            throw std::invalid_argument("Constraint description cannot be empty");
        }
    }
};

struct CommandFlightRepresentation {
    std::string schema_version;
    std::string command_id;
    std::string intent;
    MissionPhase mission_phase;
    json parameters;
    std::vector<ConstraintSpec> constraints;
    Float confidence;
    bool clarification_needed;
    std::string layer1_notes;
    
    void validate() const;
};

// ============================================================================
// VALIDATION RESULTS
// ============================================================================

struct ConstraintResult {
    std::string constraint_id;
    ConstraintStatus status;
    Float actual_value, limit_value, margin;
    std::uint32_t worst_time_s;
    std::string message;
    
    bool passed() const {
        return status == ConstraintStatus::PASS;
    }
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
    Float altitude_agl, altitude_amsl;
    Float airspeed, ground_speed, heading, vertical_velocity;
    Float load_factor, fuel_remaining_percent;
};

struct ValidatedMissionPlan {
    std::string vmp_id, command_id;
    std::string schema_version;
    std::string aircraft_model_version, environment_version, config_version;
    CommandFlightRepresentation original_cfr, validated_cfr;
    std::vector<TrajectoryPoint> predicted_trajectory;
    std::vector<ConstraintResult> constraint_results;
    std::vector<RefinementIteration> refinement_history;
    std::uint64_t aircraft_state_timestamp_ms, vmp_created_at_ms, vmp_expires_at_ms;
    
    bool is_expired(std::uint64_t current_time_ms) const {
        return current_time_ms >= vmp_expires_at_ms;
    }
};

struct ValidationRejection {
    std::string command_id;
    std::uint64_t rejected_at_ms;
    std::string reason_code, reason_text;
    std::string failed_stage;
    std::vector<ConstraintResult> violated_constraints;
    std::vector<RefinementIteration> refinement_history;
    std::uint32_t refinement_iterations_attempted;
    json failed_field, context;
    std::string audit_log_id;
};

// ============================================================================
// AIRCRAFT MODEL
// ============================================================================

struct AircraftModel {
    std::string model_id, model_version;
    Float stall_speed_ms, max_airspeed_ms, cruise_speed_ms;
    Float service_ceiling_ft, min_safe_altitude_ft_agl;
    Float max_positive_load_factor_g, max_negative_load_factor_g;
    Float max_climb_rate_ft_s, max_descent_rate_ft_s;
    Float max_turn_rate_deg_s, max_turn_radius_ft;
    bool has_control_model;
    Float fuel_capacity_liters, max_endurance_hours, fuel_consumption_lph;
    bool is_complete;
    
    void validate_for_constraints(const std::vector<ConstraintSpec>& active_constraints) const;
};

// ============================================================================
// CONFIGURATION
// ============================================================================

struct Layer2Config {
    Float confidence_threshold;
    std::uint32_t max_state_age_ms;
    std::uint32_t simulation_horizon_s, simulation_step_s;
    std::uint32_t max_refinement_iterations;
    std::uint32_t vmp_ttl_s;
    Float stall_speed_margin_factor;
    Float minimum_safe_altitude_ft_agl;
    Float max_positive_load_factor_g;
    
    void validate() const;
};

} // namespace cfr_validator
