/**
 ******************************************************************************
 * @file    StrollerModel.hpp
 * @brief   How much harder a stroller makes a run, as the pace you would run
 *          on your own, on the flat, for the same effort.
 *
 * Effort is metabolic power. Running on your own costs about the same energy
 * per kilogram per metre at any running speed, so power is proportional to
 * speed, and the solo flat speed for a given power is that power divided by
 * the flat cost. The model adds up the power the run takes and turns it back
 * into that speed:
 *
 *   soloSpeed / speed = hill(grade) * (1 + gait)
 *                     + pushedKg * g * (Crr + grade) / (eff * C0 * runnerKg)
 *
 * - hill(grade): Strava's 2017 grade-adjusted pace curve, the factor by which
 *   a hill changes the cost of running on your own.
 * - gait: running with both hands on a handlebar loses the arm swing.
 * - The second term is the work of pushing the stroller: rolling resistance
 *   (Crr, from the surface) and lifting it up a hill, both in proportion to
 *   what is pushed (stroller, children and bags). eff is an effective
 *   efficiency of that work, fitted to treadmill studies of stroller running.
 * - Downhill, once gravity pulls the stroller harder than the wheels drag,
 *   the runner holds it back. Braking costs far less than pushing (brakeCost)
 *   and nothing is given back.
 *
 * Pure functions, no kernel: unit-tested on the PC (Tests/StrollerModel_test.cpp).
 ******************************************************************************
 */

#ifndef STROLLER_MODEL_HPP
#define STROLLER_MODEL_HPP

#include <cstdint>

namespace Stroller {

/// What the wheels roll on.
enum class Surface : uint8_t {
    Road = 0,  ///< Asphalt, concrete
    Gravel,    ///< Packed gravel, dirt paths
    Trail,     ///< Grass, loose trail
    Count
};

/// Who runs and what they push.
struct Load {
    float   runnerKg = 70.0f;  ///< The runner's body weight
    float   pushedKg = 0.0f;   ///< Stroller, children and bags together; 0: no stroller
    Surface surface  = Surface::Road;
};

/// The model's constants. gait and efficiency are fitted so the stroller's
/// share of the cost matches the treadmill studies (Sandbakk 2020, Alcantara
/// & Wall-Scheffler 2017) as Parent Pace fitted them: 1 + 0.07 + 3.5 x load
/// ratio x grade, within about 1 % from flat to 10 % up. See the README.
struct Params {
    float gait       = 0.05f;   ///< Extra cost of running with hands on the bar, fraction
    float efficiency = 0.55f;   ///< Effective efficiency of pushing work
    float flatCost   = 3.6f;    ///< Cost of running on the flat, J/kg/m (Minetti 2002)
    float brakeCost  = 0.2f;    ///< Cost of holding the stroller back, per unit of braking work
};

constexpr float kGravity   = 9.81f;
constexpr float kMaxGrade  = 0.45f;  ///< The hill curve's range, either way
/// Below this body weight the runner's weight is taken as unknown.
constexpr float kMinRunnerKg     = 30.0f;
constexpr float kDefaultRunnerKg = 70.0f;

/// Strava's 2017 grade-adjusted pace factor: solo flat speed / speed on a
/// hill of @p grade (a fraction: 0.05 is 5 % up), clamped to +/-45 %.
float hillFactor(float grade);

/// Rolling resistance coefficient of jogging-stroller tyres on @p surface.
float rollingCoefficient(Surface surface);

/// soloSpeed / speed: how much faster you would run on your own, on the flat,
/// for the effort of running at any speed up @p grade with @p load.
float effortFactor(float grade, const Load& load, const Params& params = Params{});

/// The solo flat pace, s/m, for running at @p speed m/s up @p grade with
/// @p load. 0 when @p speed is not above @p minSpeed (standing still).
float soloPace(float speed, float grade, const Load& load, float minSpeed = 0.5f,
               const Params& params = Params{});

} // namespace Stroller

#endif // STROLLER_MODEL_HPP
