/* Copyright (c) 2025 Otto Link. Distributed under the terms of the GNU General Public
   License. The full license is in the file LICENSE, distributed with this software. */
#include <algorithm>
#include <cmath>

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "qtr/light.hpp"
#include "qtr/logger.hpp"
#include "qtr/utils.hpp"

namespace qtr
{

glm::vec3 Light::get_dir() const { return normalize(this->target - this->position); }

void Light::json_from(const nlohmann::json &json)
{
  json_safe_get(json, "position", position);
  json_safe_get(json, "target", target);
}

nlohmann::json Light::json_to() const
{
  return {{"position", position}, {"target", target}};
}

void Light::set_position_spherical(float distance, float theta, float phi)
{
  this->position.x = distance * std::cos(theta) * std::sin(phi);
  this->position.y = distance * std::sin(theta);
  this->position.z = distance * std::cos(theta) * std::cos(phi);
}

namespace
{

// Relative optical air mass (Kasten & Young, 1989): 1 straight up, about 38 along
// the horizon.
constexpr float air_mass_a = 0.50572f;
constexpr float air_mass_b = 6.07995f; // degrees
constexpr float air_mass_c = 1.6364f;

float air_mass(float elevation_degrees)
{
  return 1.f / (std::sin(glm::radians(elevation_degrees)) +
                air_mass_a * std::pow(elevation_degrees + air_mass_b, -air_mass_c));
}

// Rayleigh optical depth of one air mass at 650, 550 and 450 nm (0.008569 /
// lambda^4, lambda in micrometers): blue is scattered out of the beam four times as
// readily as red.
const glm::vec3 rayleigh_depth(0.0480f, 0.0936f, 0.2090f);

// The view is white-balanced for a sun at this elevation, so only the air crossed
// beyond it colors the light, and anything higher is white.
constexpr float white_balance_elevation = 30.f; // degrees

// Cap on that extra air. It stands in for the sky's own scattered light, which
// fills back in near the horizon and keeps a setting sun orange rather than red.
constexpr float max_extra_air_mass = 14.f;

// Level ground receives sin(elevation) of the direct light. Up to about 33 degrees
// that is left alone; above it the view stops down so the ground never gets
// brighter than it is there. A smooth minimum of the two, of this order, so no kink.
constexpr float exposure_knee = 0.54f;
constexpr float exposure_sharpness = 8.f;

} // namespace

SunLight sun_light(float elevation)
{
  const float h = std::clamp(elevation, 0.f, glm::half_pi<float>());

  const float extra = std::clamp(air_mass(glm::degrees(h)) -
                                     air_mass(white_balance_elevation),
                                 0.f,
                                 max_extra_air_mass);

  SunLight out;
  out.tint = glm::exp(-rayleigh_depth * extra);
  out.tint /= std::max(out.tint.r, std::max(out.tint.g, out.tint.b));

  out.exposure = std::pow(1.f + std::pow(std::sin(h) / exposure_knee, exposure_sharpness),
                          -1.f / exposure_sharpness);

  return out;
}

} // namespace qtr
