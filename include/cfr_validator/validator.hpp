/**
 * @file validator.hpp
 * @brief Main CFR validation orchestrator
 * 
 * This is the primary public interface to Layer 2.
 * It orchestrates the complete validation pipeline:
 * 1. CFR ingestion and schema validation
 * 2. Confidence and completeness checks
 * 3. State and model validation
 * 4. Fast-forward simulation
 * 5. Constraint evaluation
 * 6. Iterative refinement (if needed)
 * 7. Final decision (VMP or rejection)
 * 8. Audit logging
 */

#pragma once

#include "types.hpp"
#include "aircraft_state.hpp"
#include "aircraft_model.hpp"
#include "environment_model.hpp"
#include "simulator.hpp"
#include "constraint_engine.hpp"
#include "refinement_engine.hpp"
#include "vmp_builder.hpp"
#include "audit_logger.hpp"
#include "clock.hpp"

#include <memory>
#include <vector>
#include <optional>

namespace cfr_validator {

/**
 * @brief Main CFR Validator
 * 
 * Coordinates all validation stages and produces either a VMP or rejection.
 * 
 * Invariant: No VMP is emitted unless the candidate has successfully passed
 *            every applicable mandatory validation stage.
 * 
 * Thread-safe: Each validation request is independently executable.
 *              No request-specific mutable state leaks between concurrent requests.
 */
class CFRValidator {
public:
    /**
     * @brief Constructor
     * @param config Layer 2 configuration
     * @param aircraft_model Aircraft capability model
     * @param env_model Environment model (geofences, terrain, etc.)
     * @param clock Time interface (defaults to SystemClock)
     * @param logger Audit logger (optional)
     */
    CFRValidator(
        const Layer2Config& config,
        std::shared_ptr<const AircraftModel> aircraft_model,
        std::shared_ptr<const EnvironmentModel> env_model,
        std::shared_ptr<Clock> clock = nullptr,
        std::shared_ptr<AuditLogger> logger = nullptr
    );
    
    /**
     * @brief Validate a Command Flight Representation
     * 
     * This is the main entry point. It orchestrates the full validation pipeline:
     * 1. Schema validation of CFR
     * 2. Confidence gate
     * 3. Semantic completeness validation
     * 4. Aircraft state validation and freshness check
     * 5. Aircraft model validation
     * 6. Environment validation
     * 7. Candidate construction from CFR
     * 8. Fast-forward simulation
     * 9. Constraint evaluation
     * 10. Iterative refinement if needed
     * 11. Final validation
     * 12. VMP or rejection production
     * 
     * @param cfr Command Flight Representation from Layer 1
     * @param state Current aircraft state
     * @return Validated mission plan or rejection (never null)
     * 
     * @throws std::invalid_argument if CFR or state is fundamentally malformed
     * 
     * Note: Some validation failures produce rejections, not exceptions.
     *       Only parse errors or missing critical dependencies throw.
     */
    std::variant<ValidatedMissionPlan, ValidationRejection> validate(
        const CommandFlightRepresentation& cfr,
        const AircraftState& state
    );
    
private:
    // Configuration
    Layer2Config config_;
    
    // Dependencies
    std::shared_ptr<const AircraftModel> aircraft_model_;
    std::shared_ptr<const EnvironmentModel> env_model_;
    std::shared_ptr<Clock> clock_;
    std::shared_ptr<AuditLogger> logger_;
    
    // Working components
    std::unique_ptr<Simulator> simulator_;
    std::unique_ptr<ConstraintEngine> constraint_engine_;
    std::unique_ptr<RefinementEngine> refinement_engine_;
    std::unique_ptr<VMPBuilder> vmp_builder_;
    
    // Pipeline stages (private implementation)
    struct ValidationContext {
        CommandFlightRepresentation cfr;
        AircraftState state;
        std::vector<ConstraintResult> constraint_results;
        std::vector<RefinementIteration> refinement_history;
        std::vector<TrajectoryPoint> predicted_trajectory;
    };
    
    // Validation stages
    std::optional<ValidationRejection> validate_cfr_schema(const CommandFlightRepresentation& cfr);
    std::optional<ValidationRejection> validate_confidence_gate(const CommandFlightRepresentation& cfr);
    std::optional<ValidationRejection> validate_semantic_completeness(const CommandFlightRepresentation& cfr);
    std::optional<ValidationRejection> validate_aircraft_state(const AircraftState& state);
    std::optional<ValidationRejection> validate_state_freshness(const AircraftState& state);
    std::optional<ValidationRejection> validate_aircraft_model(const CommandFlightRepresentation& cfr);
    std::optional<ValidationRejection> validate_environment(const CommandFlightRepresentation& cfr);
    
    // Core validation logic
    std::optional<ValidationRejection> run_simulation_and_constraints(
        ValidationContext& context
    );
    
    std::optional<ValidationRejection> run_refinement_loop(
        ValidationContext& context
    );
    
    // Audit helpers
    void log_validation_start(const CommandFlightRepresentation& cfr);
    void log_validation_decision(
        const CommandFlightRepresentation& cfr,
        const ValidatedMissionPlan* vmp,
        const ValidationRejection* rejection
    );
};

} // namespace cfr_validator
