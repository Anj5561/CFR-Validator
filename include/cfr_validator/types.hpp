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
 * 
 * Defines the phase of the mission at the time the CFR is issued.
 * Used for context-specific validation and constraint selection.
 */
enum class MissionPhase {
    PREFLIGHT,      ///< Pre-takeoff checks
    TAKEOFF,        ///< Takeoff roll
    CLIMB,          ///< Climbing to altitude
    CRUISE,         ///< Level cruise flight
    DESCENT,        ///< Descending from altitude
    LANDING,        ///< Landing approach and rollout
    LOITER,         ///< Circling/holding pattern
    EMERGENCY,      ///< Emergency procedure
    UNKNOWN         ///< Unknown or unspecified phase
};

/**
 * @brief Constraint severity classification
 * 
 * HARD constraints cannot be relaxed by Layer 2 refinement.
 * SOFT constraints may be modified within explicitly defined bounds.
 * This distinction is safety-critical.
 */
enum class ConstraintType {
    HARD,   ///< Cannot be relaxed; violation is rejection
    SOFT    ///< May be refined; non-critical preference
};

/**
 * @brief Validation result status
 */
enum class ValidationStatus {
    APPROVED,           ///< All validations passed; VMP produced
    REJECTED,           ///< Validation failed; rejection issued
    NEEDS_REFINEMENT    ///< Violations detected; refinement attempted
};

/**
 * @brief Constraint evaluation status
 */
enum class ConstraintStatus {
    PASS,       ///< Constraint satisfied throughout trajectory
    FAIL,       ///< Constraint violated
    UNKNOWN     ///< Cannot determine (missing model data)
};

/**
 * @brief Altitude reference frame
 * 
 * CRITICAL: AGL (Above Ground Level) and AMSL (Above Mean Sea Level) are different.
 * System must NOT compare values in different reference frames without conversion.
 */
enum class AltitudeReference {
    AGL,        ///< Above Ground Level (relative to terrain)
    AMSL,       ///< Above Mean Sea Level (absolute)
    UNKNOWN     ///< Unspecified
};

/**
 * @brief Geofence type
 */
enum class GeofenceType {
    POLYGON,    ///< Enclosed polygon (prohibited area)
    CORRIDOR,   ///< Travel corridor (allowed area)
    CIRCLE      ///< Circular area (radius-based)
};

/**
 * @brief Geofence action
 */
enum class GeofenceAction {
    PROHIBIT,   ///< Entry is prohibited
    RESTRICT,   ///< Entry is restricted
    REQUIRE     ///< Entry is required (corridor)
};

/**
 * @brief Refinement status
 */
enum class RefinementStatus {
    SUCCESS,            ///< Candidate refined; revalidation required
    NO_VALID_REFINEMENT,///< No permissible modification found
    CYCLE_DETECTED,     ///< Candidate already evaluated
    ITERATION_LIMIT     ///< Maximum refinement iterations reached
};

// ============================================================================
// GEOMETRIC TYPES
// ============================================================================

/**
 * @brief 3D position (latitude, longitude, altitude)
 * 
 * Latitude/longitude are in degrees.
 * Altitude must specify its reference frame (AGL vs AMSL).
 */
struct Position {
    Float latitude;     ///< Degrees, [-90, 90]
    Float longitude;    ///< Degrees, [-180, 180]
    Float altitude;     ///< Feet or meters (unit specified separately)
    
    /**
     * @brief Validate position values
     * @throws std::invalid_argument if values are out of range or non-finite
     */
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
 * 
 * Body-frame or NED-frame components in m/s.
 */
struct Velocity {
    Float east;    ///< East component (m/s)
    Float north;   ///< North component (m/s)
    Float down;    ///< Down component (m/s)
    
    /**
     * @brief Compute ground speed magnitude
     * @return Speed in m/s
     */
    Float ground_speed() const {
        return std::sqrt(east * east + north * north);
    }
    
    /**
     * @brief Compute total velocity magnitude
     * @return Speed in m/s
     */
    Float total_speed() const {
        return std::sqrt(east * east + north * north + down * down);
    }
    
    /**
     * @brief Validate velocity values
     * @throws std::invalid_argument if values are non-finite
     */
    void validate() const {
        validate_finite(east, "velocity.east");
        validate_finite(north, "velocity.north");
        validate_finite(down, "velocity.down");
    }
};

/**
 * @brief 2D point for geofence operations
 */
struct Point2D {
    Float x;  ///< X coordinate
    Float y;  ///< Y coordinate
};

/**
 * @brief Line segment for path-based geofence checking
 */
struct LineSegment {
    Point2D start;
    Point2D end;
};

/**
 * @brief Polygon for geofence definition
 */
struct Polygon {
    std::vector<Point2D> vertices;  ///< Vertices in order
    
    /**
     * @brief Check if polygon is valid (minimum 3 vertices)
     * @return true if valid
     */
    bool is_valid() const {
        return vertices.size() >= 3;
    }
};

// ============================================================================
// AIRCRAFT STATE
// ============================================================================

/**
 * @brief Aircraft state snapshot at a point in time
 * 
 * All state must be validated for freshness, completeness, and numerical validity.
 * CRITICAL: Missing required fields or stale state = REJECTION.
 */
struct AircraftState {
    // Position and motion
    Position position;              ///< Current position
    Velocity velocity;              ///< Current velocity
    Float heading;                  ///< Heading in degrees [0, 360)
    Float pitch;                    ///< Pitch angle in degrees
    Float roll;                     ///< Roll angle in degrees
    
    // Airspeed and altitude specifics
    Float airspeed;                 ///< Airspeed in m/s (must be >= 0)
    Float altitude_agl;             ///< Altitude above ground level (feet)
    Float altitude_amsl;            ///< Altitude above mean sea level (feet)
    Float vertical_velocity;        ///< Vertical speed in ft/s
    
    // Energy/fuel state
    Float fuel_remaining_percent;   ///< Fuel as percentage [0, 100]
    Float energy_state;             ///< Normalized energy state
    
    // Validity and timing
    bool is_valid;                  ///< Overall validity flag
    bool position_valid;            ///< Position data valid
    bool velocity_valid;            ///< Velocity data valid
    bool airspeed_valid;            ///< Airspeed measurement valid
    
    std::uint64_t timestamp_ms;     ///< Monotonic timestamp (milliseconds)
    
    /**
     * @brief Validate all state fields
     * @throws std::invalid_argument if validation fails
     */
    void validate() const;
};

// ============================================================================
// COMMAND FLIGHT REPRESENTATION (CFR) - LAYER 1 OUTPUT
// ============================================================================

/**
 * @brief Constraint specification from Layer 1
 * 
 * Constraints come from two sources:
 * 1. Aircraft limits (stall speed, max speed, load factor limits, etc.)
 * 2. Operator/mission requirements (geofence, terrain clearance, etc.)
 */
struct ConstraintSpec {
    std::string constraint_id;      ///< Unique identifier
    ConstraintType type;            ///< HARD or SOFT
    std::string description;        ///< Human-readable description
    
    // Constraint parameters (interpretation depends on constraint type)
    json parameters;                ///< Type-specific parameters
    
    /**
     * @brief Validate constraint specification
     * @throws std::invalid_argument if invalid
     */
    void validate() const {
        if (constraint_id.empty()) {
            throw std::invalid_argument("Constraint ID cannot be empty");
        }
        if (description.empty()) {
            throw std::invalid_argument("Constraint description cannot be empty");
        }
    }
};

/**
 * @brief Command Flight Representation (CFR)
 * 
 * Produced by Layer 1 (Semantic Interpretation).
 * Input to Layer 2 (Validation & Refinement).
 * 
 * Layer 2 does NOT:
 * - Reinterpret natural language
 * - Invent missing semantic parameters
 * - Modify hard constraints
 * - Change mission objective
 */
struct CommandFlightRepresentation {
    // Schema versioning
    std::string schema_version;     ///< CFR schema version (e.g., "1.0")
    std::string command_id;         ///< Unique command identifier (UUID)
    
    // Semantic content from Layer 1
    std::string intent;             ///< Mission intent in structured form
    MissionPhase mission_phase;     ///< Current mission phase
    
    // Mission parameters
    json parameters;                ///< Mission-specific parameters
                                    ///< (e.g., destination, altitude, speed)
    
    // Constraints
    std::vector<ConstraintSpec> constraints;  ///< All applicable constraints
    
    // Layer 1 confidence assessment
    Float confidence;               ///< Confidence in interpretation [0, 1]
    bool clarification_needed;      ///< Does Layer 1 need operator clarification?
    
    // Optional diagnostic info
    std::string layer1_notes;       ///< Notes from Layer 1 interpretation
    
    /**
     * @brief Validate CFR schema and content
     * @throws std::invalid_argument if validation fails
     * 
     * Checks:
     * - Schema version is supported
     * - All mandatory fields present
     * - All values have correct types
     * - All numeric values are finite
     * - No enumerations are invalid
     * - Confidence is in [0, 1]
     */
    void validate() const;
};

// ============================================================================
// VALIDATION RESULTS
// ============================================================================

/**
 * @brief Individual constraint evaluation result
 */
struct ConstraintResult {
    std::string constraint_id;      ///< Which constraint
    ConstraintStatus status;        ///< PASS, FAIL, or UNKNOWN
    
    Float actual_value;             ///< Measured/simulated value
    Float limit_value;              ///< Constraint limit
    Float margin;                   ///< actual - limit (negative = violation)
    
    std::uint32_t worst_time_s;     ///< Time in trajectory where violation worst
    
    std::string message;            ///< Human-readable explanation
    
    /**
     * @brief Check if constraint passed
     */
    bool passed() const {
        return status == ConstraintStatus::PASS;
    }
};

/**
 * @brief Refinement history entry
 */
struct RefinementIteration {
    std::uint32_t iteration_number;     ///< 0-indexed
    json candidate_before;              ///< CFR state before refinement
    json candidate_after;               ///< CFR state after refinement
    std::vector<ConstraintResult> violations_before;
    std::vector<ConstraintResult> violations_after;
    std::string modification_description;  ///< What was changed and why
};

/**
 * @brief Trajectory point from simulation
 */
struct TrajectoryPoint {
    std::uint32_t time_s;           ///< Time in trajectory (seconds)
    Position position;              ///< Predicted position
    Float altitude_agl;             ///< Altitude AGL (feet)
    Float altitude_amsl;            ///< Altitude AMSL (feet)
    Float airspeed;                 ///< Airspeed (m/s)
    Float ground_speed;             ///< Ground speed (m/s)
    Float heading;                  ///< Heading (degrees)
    Float vertical_velocity;        ///< Vertical speed (ft/s)
    Float load_factor;              ///< Estimated load factor (g)
    Float fuel_remaining_percent;   ///< Estimated fuel remaining
};

/**
 * @brief Validated Mission Plan (VMP) - Layer 2 Output
 * 
 * Produced only when Layer 2 validation succeeds completely.
 * Consumed by Layer 3 (Guidance & Trajectory Generation).
 * 
 * INVARIANT: No VMP may be emitted unless the candidate has successfully
 *            passed every applicable mandatory validation stage.
 */
struct ValidatedMissionPlan {
    // Identification
    std::string vmp_id;             ///< Unique VMP identifier
    std::string command_id;         ///< Original command identifier
    
    // Version tracking
    std::string schema_version;     ///< VMP schema version
    std::string aircraft_model_version;  ///< Aircraft model used
    std::string environment_version;     ///< Environment data version
    std::string config_version;     ///< Configuration version
    
    // The validated mission
    CommandFlightRepresentation original_cfr;
    CommandFlightRepresentation validated_cfr;  ///< May differ after refinement
    
    // Predicted behavior
    std::vector<TrajectoryPoint> predicted_trajectory;
    
    // Validation evidence
    std::vector<ConstraintResult> constraint_results;
    std::vector<RefinementIteration> refinement_history;
    
    // Timing
    std::uint64_t aircraft_state_timestamp_ms;  ///< State timestamp used
    std::uint64_t vmp_created_at_ms;            ///< When VMP was created
    std::uint64_t vmp_expires_at_ms;            ///< When VMP becomes stale
    
    /**
     * @brief Check if VMP has expired
     * @param current_time_ms Current time in milliseconds
     * @return true if expired
     */
    bool is_expired(std::uint64_t current_time_ms) const {
        return current_time_ms >= vmp_expires_at_ms;
    }
};

/**
 * @brief Validation rejection response
 * 
 * Produced when Layer 2 validation fails and cannot proceed.
 * Returned toward Layer 1/operator interface.
 */
struct ValidationRejection {
    // Identification
    std::string command_id;         ///< Original command identifier
    std::uint64_t rejected_at_ms;   ///< When rejection occurred
    
    // Failure reason
    std::string reason_code;        ///< Machine-readable reason
    std::string reason_text;        ///< Human-readable explanation
    
    // Which stage failed
    std::string failed_stage;       ///< E.g., "schema_validation", "state_validation"
    
    // Violation details (if applicable)
    std::vector<ConstraintResult> violated_constraints;
    
    // Refinement history (what was attempted)
    std::vector<RefinementIteration> refinement_history;
    std::uint32_t refinement_iterations_attempted;
    
    // Values for debugging
    json failed_field;              ///< If applicable, which field caused failure
    json context;                   ///< Additional context (limits, measured values, etc.)
    
    // Audit trail link
    std::string audit_log_id;       ///< Reference to full audit trail
};

// ============================================================================
// AIRCRAFT MODEL
// ============================================================================

/**
 * @brief Aircraft aerodynamic and performance limits
 * 
 * CRITICAL: No universal aircraft limits shall be assumed by the implementation.
 * All values must come from the aircraft-specific model or configuration.
 */
struct AircraftModel {
    std::string model_id;           ///< Aircraft type identifier
    std::string model_version;      ///< Model version
    
    // Speed limits
    Float stall_speed_ms;           ///< Stall/reference speed (m/s)
    Float max_airspeed_ms;          ///< Maximum permitted airspeed (m/s)
    Float cruise_speed_ms;          ///< Typical cruise speed (m/s)
    
    // Altitude limits
    Float service_ceiling_ft;       ///< Maximum altitude capability (feet AGL)
    Float min_safe_altitude_ft_agl; ///< Minimum safe flying altitude (feet AGL)
    
    // Load factor limits
    Float max_positive_load_factor_g;  ///< Maximum +g limit
    Float max_negative_load_factor_g;  ///< Maximum -g limit
    
    // Performance
    Float max_climb_rate_ft_s;      ///< Maximum climb rate (ft/s)
    Float max_descent_rate_ft_s;    ///< Maximum descent rate (ft/s)
    Float max_turn_rate_deg_s;      ///< Maximum turn rate (degrees/sec)
    Float max_turn_radius_ft;       ///< Turn radius at cruise speed (feet)
    
    // Control authority
    bool has_control_model;         ///< Is control-demand model available?
    
    // Energy/fuel
    Float fuel_capacity_liters;     ///< Total fuel capacity
    Float max_endurance_hours;      ///< Maximum flight time on full tank
    Float fuel_consumption_lph;     ///< Fuel consumption (liters per hour) at cruise
    
    // Validity flags
    bool is_complete;               ///< Has all required fields for active constraints?
    
    /**
     * @brief Validate model completeness
     * @param active_constraints Constraints that will be evaluated
     * @throws std::invalid_argument if required data is missing
     */
    void validate_for_constraints(const std::vector<ConstraintSpec>& active_constraints) const;
};

// ============================================================================
// CONFIGURATION
// ============================================================================

/**
 * @brief Layer 2 system configuration
 * 
 * All values are project-specific defaults, NOT universal aviation standards.
 */
struct Layer2Config {
    // Validation thresholds
    Float confidence_threshold;         ///< Minimum Layer 1 confidence [0, 1]
    std::uint32_t max_state_age_ms;     ///< Maximum state age (milliseconds)
    
    // Simulation parameters
    std::uint32_t simulation_horizon_s; ///< How far to predict (seconds)
    std::uint32_t simulation_step_s;    ///< Simulation step size (seconds)
    
    // Refinement limits
    std::uint32_t max_refinement_iterations;  ///< Maximum refinement attempts
    
    // VMP validity
    std::uint32_t vmp_ttl_s;            ///< VMP time-to-live (seconds)
    
    // Constraint-specific thresholds (project defaults)
    Float stall_speed_margin_factor;    ///< Margin multiplier (e.g., 1.15x)
    Float minimum_safe_altitude_ft_agl; ///< Minimum altitude (feet AGL)
    Float max_positive_load_factor_g;   ///< Maximum positive g-load
    
    /**
     * @brief Validate configuration values
     * @throws std::invalid_argument if values are invalid
     */
    void validate() const {
        if (confidence_threshold < 0.0 || confidence_threshold > 1.0) {
            throw std::invalid_argument("confidence_threshold must be in [0, 1]");
        }
        if (simulation_horizon_s < 1 || simulation_step_s < 1) {
            throw std::invalid_argument("simulation times must be >= 1 second");
        }
        if (simulation_step_s > simulation_horizon_s) {
            throw std::invalid_argument("simulation_step must be <= horizon");
        }
        if (max_refinement_iterations < 0) {
            throw std::invalid_argument("max_refinement_iterations must be >= 0");
        }
        if (stall_speed_margin_factor <= 1.0) {
            throw std::invalid_argument("stall_speed_margin_factor must be > 1.0");
        }
    }
};

} // namespace cfr_validator
