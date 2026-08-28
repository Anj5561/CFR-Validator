#include "cfr_validator/types.hpp"

namespace cfr_validator {

void Position::validate() const {
    validate_finite(latitude, "latitude");
    validate_finite(longitude, "longitude");
    validate_finite(altitude, "altitude");
    
    if (latitude < -90.0 || latitude > 90.0) {
        throw std::invalid_argument("Latitude out of range");
    }
    if (longitude < -180.0 || longitude > 180.0) {
        throw std::invalid_argument("Longitude out of range");
    }
}

void Velocity::validate() const {
    validate_finite(east, "velocity.east");
    validate_finite(north, "velocity.north");
    validate_finite(down, "velocity.down");
}

void AircraftState::validate() const {
    if (!is_valid) {
        throw std::invalid_argument("Aircraft state marked invalid");
    }
    if (position_valid) position.validate();
    if (velocity_valid) velocity.validate();
    
    validate_finite(heading, "heading");
    validate_finite(pitch, "pitch");
    validate_finite(roll, "roll");
    validate_finite(airspeed, "airspeed");
    validate_finite(altitude_agl, "altitude_agl");
    validate_finite(altitude_amsl, "altitude_amsl");
    validate_finite(vertical_velocity, "vertical_velocity");
    validate_finite(fuel_remaining_percent, "fuel_remaining_percent");
    validate_finite(energy_state, "energy_state");
    
    if (airspeed_valid && airspeed < 0.0) {
        throw std::invalid_argument("Airspeed cannot be negative");
    }
    if (fuel_remaining_percent < 0.0 || fuel_remaining_percent > 100.0) {
        throw std::invalid_argument("Fuel percentage out of range");
    }
}

void ConstraintSpec::validate() const {
    if (constraint_id.empty()) {
        throw std::invalid_argument("Constraint ID cannot be empty");
    }
    if (description.empty()) {
        throw std::invalid_argument("Constraint description cannot be empty");
    }
}

void CommandFlightRepresentation::validate() const {
    if (schema_version.empty()) {
        throw std::invalid_argument("CFR schema version cannot be empty");
    }
    if (command_id.empty()) {
        throw std::invalid_argument("CFR command ID cannot be empty");
    }
    if (intent.empty()) {
        throw std::invalid_argument("CFR intent cannot be empty");
    }
    validate_finite(confidence, "confidence");
    if (confidence < 0.0 || confidence > 1.0) {
        throw std::invalid_argument("Confidence must be in [0, 1]");
    }
    if (clarification_needed) {
        throw std::invalid_argument("Layer 1 requests clarification; cannot proceed");
    }
    for (const auto& constraint : constraints) {
        constraint.validate();
    }
}

void AircraftModel::validate_for_constraints(const std::vector<ConstraintSpec>& active_constraints) const {
    // Check which constraints are active and validate corresponding model fields
    for (const auto& constraint : active_constraints) {
        if (constraint.type == ConstraintType::HARD) {
            // Hard constraints require specific model data
            if (constraint.constraint_id.find("stall") != std::string::npos) {
                validate_finite(stall_speed_ms, "stall_speed_ms");
            }
            if (constraint.constraint_id.find("max_airspeed") != std::string::npos) {
                validate_finite(max_airspeed_ms, "max_airspeed_ms");
            }
            if (constraint.constraint_id.find("load_factor") != std::string::npos) {
                validate_finite(max_positive_load_factor_g, "max_positive_load_factor_g");
            }
        }
    }
}

void Layer2Config::validate() const {
    if (confidence_threshold < 0.0 || confidence_threshold > 1.0) {
        throw std::invalid_argument("confidence_threshold must be in [0, 1]");
    }
    if (simulation_horizon_s < 1) {
        throw std::invalid_argument("simulation_horizon_s must be >= 1");
    }
    if (simulation_step_s < 1) {
        throw std::invalid_argument("simulation_step_s must be >= 1");
    }
    if (simulation_step_s > simulation_horizon_s) {
        throw std::invalid_argument("simulation_step_s must be <= simulation_horizon_s");
    }
    if (max_refinement_iterations < 0) {
        throw std::invalid_argument("max_refinement_iterations must be >= 0");
    }
    if (stall_speed_margin_factor <= 1.0) {
        throw std::invalid_argument("stall_speed_margin_factor must be > 1.0");
    }
}

} // namespace cfr_validator
