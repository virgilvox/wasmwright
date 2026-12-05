/* boat.h: a powered hull on the waves, for water racers and harbour games.
 *
 * The hull floats on buoyancy probes (buoy.h). The propeller pushes from a
 * point under the stern only while that point is in the water, so a boat
 * that leaves a crest loses thrust until it lands. The rudder turns the
 * stern by how fast water flows past it, and the keel resists sliding
 * sideways, so the boat carves a turn instead of skating. All the feel is in
 * ww_boat_def, as data. */
#ifndef WW_BOAT_H
#define WW_BOAT_H
#include "buoy.h"

typedef struct {
  ww_v3 size;          /* hull box, metres: x across, y up, z bow (+) to stern (-) */
  float mass;          /* kg */
  float thrust;        /* N at full throttle */
  float top_speed;     /* m/s flat out on calm water: sets the hull's drag */
  float draft;         /* share of the hull's height under water at rest, 0.1 .. 0.9 */
  float reverse;       /* share of thrust going astern, 0..1 */
  float boost;         /* thrust times this while boosting */
  float rudder;        /* N of side force per m/s of forward speed at full lock */
  float yaw_damp;      /* N m per rad/s against spinning */
  float keel;          /* N per m/s of sideways slip */
  float stern_depth;   /* metres the propeller sits below the hull's bottom */
} ww_boat_def;

typedef struct {
  float throttle;      /* -1 astern .. 1 full ahead */
  float steer;         /* -1 left .. 1 right (right of a bow heading +z is -x) */
  int boost;
} ww_boat_input;

typedef struct {
  const ww_boat_def *def;
  ww_body body;
  ww_buoy buoy;
  int prop_wet;        /* the propeller was in the water last step */
  float speed;         /* forward speed last step, m/s */
  float rest_wet;      /* the probes' wet share floating at rest (from the def's draft) */
} ww_boat;

/* a runabout: 4.5 m, 600 kg, 16 m/s flat out */
extern const ww_boat_def WW_BOAT_RUNABOUT;

void ww_boat_init(ww_boat *b, const ww_boat_def *def, ww_v3 pos, float heading);
/* one step: buoyancy, propeller, rudder and keel, then the body moves; ripples may be NULL */
void ww_boat_step(ww_boat *b, ww_boat_input in, const ww_wave_eval *waves, ww_ripples *ripples, float dt);
/* the bow's direction, flat on the water */
ww_v3 ww_boat_forward(const ww_boat *b);

#endif
