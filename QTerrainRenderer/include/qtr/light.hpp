/* Copyright (c) 2025 Otto Link. Distributed under the terms of the GNU General Public
   License. The full license is in the file LICENSE, distributed with this software. */
#pragma once
#include <glm/glm.hpp>

#include "nlohmann/json.hpp"

namespace qtr
{

struct Light
{
  glm::vec3 position;
  glm::vec3 target = glm::vec3(0.f);

  void           json_from(nlohmann::json const &json);
  nlohmann::json json_to() const;

  glm::vec3 get_dir() const;
  void      set_position_spherical(float distance, float theta, float phi);
};

/** @brief What sunlight looks like on the ground for a given sun elevation.
 *
 * `tint` is the color of the direct light, brightest channel 1: white for a high
 * sun, through gold to a deep orange at the horizon, from the extra air the light
 * has to cross. `exposure` is how far the view is stopped down, in (0, 1]: level
 * ground under a sun straight overhead is lit everywhere and has no shadows to break
 * it up, so without it noon blows out.
 *
 * Used by the lit pass (see RenderWidget "sun_light_from_elevation") and by any host
 * UI that draws the sun, so the two agree on what a low sun looks like.
 */
struct SunLight
{
  glm::vec3 tint = glm::vec3(1.f);
  float     exposure = 1.f;
};

/// @param elevation Angle above the horizon, in radians; clamped to [0, pi/2].
SunLight sun_light(float elevation);

} // namespace qtr