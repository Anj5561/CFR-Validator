/**
 * @file validator.hpp
 * @brief Main CFR validation orchestrator (Layer 2)
 */

#pragma once

#include "types.hpp"
#include "clock.hpp"
#include <memory>
#include <variant>
#include <optional>

namespace cfr_validator {

class AircraftStateValidator;
class Simulator;
class ConstraintEngine;
class RefinementEngine;
class VMPBuilder;
class AuditLogger;
struct EnvironmentModel;

/**
 * @brief Main CFR Validator - orchestrates full validation pipeline
 * 
 * Invariant: No VMP is emitted unless candidate has passed EVERY mandatory check.
 * Thread-safe: Each validation request is independently executable.
 */
class CFRValidator {
public:
    CFRValidator(
        const Layer2Config& config,
        std::shared_ptr<const AircraftModel> aircraft_model,
        std::shared_ptr<const EnvironmentModel> env_model,
        std::shared_ptr<Clock> clock = nullptr,
        std::shared_ptr<AuditLogger> logger = nullptr
    );
    
    ~CFRValidator();
    
    /**
     * @brief Validate a Command Flight Representation
     * 
     * Pipeline:
     * 1. CFR schema validation
     * 2. Confidence gate
     * 3. Semantic completeness
     * 4. Aircraft state validation & freshness
     * 5. Aircraft model validation
     * 6. Environment validation
     * 7. Fast-forward simulation
     * 8. Constraint evaluation
     * 9. Iterative refinement (if needed)
     * 10. Final validation
     * 11. VMP or rejection production
     * 
     * @return Variant<ValidatedMissionPlan | ValidationRejection>
     */
    std::variant<ValidatedMissionPlan, ValidationRejection> validate(
        const CommandFlightRepresentation& cfr,
        const AircraftState& state
    );
    
private:
    Layer2Config config_;
    std::shared_ptr<const AircraftModel> aircraft_model_;
    std::shared_ptr<const EnvironmentModel> env_model_;
    std::shared_ptr<Clock> clock_;
    std::shared_ptr<AuditLogger> logger_;
    
    std::unique_ptr<AircraftStateValidator> state_validator_;
    std::unique_ptr<Simulator> simulator_;
    std::unique_ptr<ConstraintEngine> constraint_engine_;
    std::unique_ptr<RefinementEngine> refinement_engine_;
    std::unique_ptr<VMPBuilder> vmp_builder_;
    
    struct ValidationContext {
        CommandFlightRepresentation cfr;
        CommandFlightRepresentation refined_cfr;
        AircraftState state;
        std::vector<ConstraintResult> constraint_results;
        std::vector<RefinementIteration> refinement_history;
        std::vector<TrajectoryPoint> predicted_trajectory;
        std::uint64_t validation_start_time_ms;
    };
    
    // Validation pipeline stages
    std::optional<ValidationRejection> validate_cfr_schema(const CommandFlightRepresentation& cfr);
    std::optional<ValidationRejection> validate_confidence_gate(const CommandFlightRepresentation& cfr);
    std::optional<ValidationRejection> validate_semantic_completeness(const CommandFlightRepresentation& cfr);
    std::optional<ValidationRejection> validate_aircraft_state(const AircraftState& state);
    std::optional<ValidationRejection> validate_state_freshness(const AircraftState& state);
    std::optional<ValidationRejection> validate_aircraft_model(const CommandFlightRepresentation& cfr);
    std::optional<ValidationRejection> validate_environment(const CommandFlightRepresentation& cfr);
    
    std::optional<ValidationRejection> run_simulation_and_constraints(ValidationContext& context);
    std::optional<ValidationRejection> run_refinement_loop(ValidationContext& context);
    
    void log_validation_start(const CommandFlightRepresentation& cfr);
    void log_validation_decision(const ValidationContext& context, const ValidatedMissionPlan* vmp, const ValidationRejection* rejection);
};

} // namespace cfr_validator
