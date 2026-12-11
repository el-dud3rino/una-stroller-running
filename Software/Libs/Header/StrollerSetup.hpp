/**
 ******************************************************************************
 * @file    StrollerSetup.hpp
 * @brief   The stroller settings, as the service and the GUI share them.
 *
 * The weights and their unit are the app's configuration fields: set from
 * the phone (the store's Configure app), and editable on the watch, which
 * writes them back to the same file (StrollerConfig). Stroller on or off
 * and the surface change from run to run, so they are on-watch settings only
 * and are kept in settings.json.
 *
 * Weights are whole numbers in the unit the phone chose, so they read on the
 * watch exactly as they were typed. Header-only: the GUI image compiles no
 * Libs sources.
 ******************************************************************************
 */

#ifndef STROLLER_SETUP_HPP
#define STROLLER_SETUP_HPP

#include <cstdint>

namespace Stroller {

struct Setup {
    static constexpr float    kKgPerLb       = 0.45359237f;
    static constexpr uint16_t kMaxWeight     = 150;  ///< Stroller, children: up to this
    static constexpr uint16_t kMaxExtra      = 100;  ///< Bags, water: up to this
    static constexpr uint8_t  kSurfaceCount  = 3;    ///< Road, Gravel, Trail (Stroller::Surface)

    bool     enabled  = true;  ///< Pushing a stroller this run (on-watch)
    uint8_t  surface  = 0;     ///< Stroller::Surface (on-watch)
    bool     inPounds = true;  ///< The weights' unit (phone)
    uint16_t stroller = 25;    ///< Empty stroller (phone and watch)
    uint16_t child    = 25;    ///< Children riding, together (phone and watch)
    uint16_t extra    = 0;     ///< Bags, water, anything else (phone and watch)

    /// Everything pushed, kg; 0 with the stroller off.
    float pushedKg() const
    {
        if (!enabled) {
            return 0.0f;
        }
        const float total = static_cast<float>(stroller) + child + extra;
        return inPounds ? total * kKgPerLb : total;
    }
};

/// The weights the watch edits.
enum class Weight : uint8_t {
    Stroller = 0,
    Child,
    Extra,
};

inline uint16_t weightMax(Weight w)
{
    return w == Weight::Extra ? Setup::kMaxExtra : Setup::kMaxWeight;
}

inline uint16_t weightOf(const Setup& s, Weight w)
{
    switch (w) {
    case Weight::Child: return s.child;
    case Weight::Extra: return s.extra;
    default:            return s.stroller;
    }
}

inline void setWeight(Setup& s, Weight w, uint16_t value)
{
    if (value > weightMax(w)) {
        value = weightMax(w);
    }
    switch (w) {
    case Weight::Child: s.child = value; break;
    case Weight::Extra: s.extra = value; break;
    default:            s.stroller = value; break;
    }
}

} // namespace Stroller

#endif // STROLLER_SETUP_HPP
