#include "edm4hep/utils/Helix.h"
#include "edm4hep/Constants.h"
#include "edm4hep/utils/vector_utils.h"

#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace {
constexpr double twoPi = 2. * std::numbers::pi;
constexpr double roundingTolerance = 8. * std::numeric_limits<double>::epsilon();

void checkPoint(const edm4hep::Vector3d& point) {
  if (!edm4hep::utils::finite(point)) {
    throw std::invalid_argument("Helix: point must be finite");
  }
}

// Whether a point at the given offsets along and to the left of the direction
// of motion is the circle centre, up to rounding.
bool atCentre(double omega, double along, double normal) {
  const double x = 1. + omega * normal;
  const double y = omega * along;
  return std::abs(x) + std::abs(y) <= roundingTolerance * (1. + std::abs(omega * normal));
}

void checkPath(double path) {
  if (!std::isfinite(path)) {
    throw std::invalid_argument("Helix: path length must be finite");
  }
}
} // namespace

namespace edm4hep::utils {

Helix::Helix(const edm4hep::Vector3d& position, const edm4hep::Vector3d& momentum, double charge, double bField,
             const edm4hep::Vector3d& reference)
    : m_position(position), m_momentum(momentum), m_reference(reference), m_charge(charge),
      m_pt(std::hypot(momentum.x, momentum.y)), m_phi(std::atan2(momentum.y, momentum.x)) {
  if (!finite(position) || !finite(momentum) || !finite(reference) || !std::isfinite(charge) ||
      !std::isfinite(bField) || !(m_pt > 0.) || !std::isfinite(m_pt)) {
    throw std::invalid_argument("Helix: finite inputs and nonzero transverse momentum required");
  }
  m_omega = charge * edm4hep::constants::fieldToCurvature * bField / m_pt;
  m_tanLambda = momentum.z / m_pt;
  if (!std::isfinite(m_omega) || !std::isfinite(m_tanLambda)) {
    throw std::invalid_argument("Helix: unrepresentable curvature or dip angle");
  }

  const auto canonical = canonicalAt(reference);
  m_d0 = canonical.d0;
  m_phi0 = canonical.phi0;
  m_z0 = canonical.z0;
}

Helix Helix::fromCanonical(const CanonicalParameters& parameters) {
  auto [phi0, d0, z0, omega, tanLambda, bField, reference] = parameters;
  if (!std::isfinite(phi0) || !std::isfinite(d0) || !std::isfinite(z0) || !std::isfinite(omega) ||
      !std::isfinite(tanLambda) || !std::isfinite(bField) || !finite(reference) || omega == 0. || bField == 0.) {
    throw std::invalid_argument("Helix: finite canonical parameters and nonzero omega and Bz required");
  }
  // Beyond omega * d0 = 1 the supplied point is the farthest from the reference,
  // not the closest. An excess of the size of float rounding (e.g. from a
  // TrackState) is moved onto the boundary, where the reference is the circle
  // centre and any phi0 and z0 remain valid.
  if (omega * d0 > 1.) {
    if (omega * d0 > 1. + 4. * std::numeric_limits<float>::epsilon()) {
      throw std::invalid_argument("Helix: omega * d0 > 1 does not describe a closest approach");
    }
    d0 = 1. / omega;
  }
  phi0 = std::remainder(phi0, twoPi);
  const double pt = std::abs(edm4hep::constants::fieldToCurvature * bField / omega);
  Helix helix({reference.x - d0 * std::sin(phi0), reference.y + d0 * std::cos(phi0), reference.z + z0},
              {pt * std::cos(phi0), pt * std::sin(phi0), pt * tanLambda},
              std::copysign(1., omega) * std::copysign(1., bField), bField, reference);
  // Preserve the supplied canonical branch, including its z intercept.
  helix.m_d0 = d0;
  helix.m_phi0 = phi0;
  helix.m_z0 = z0;
  helix.m_omega = omega;
  helix.m_tanLambda = tanLambda;
  return helix;
}

Helix Helix::fromTrackState(const edm4hep::TrackState& trackState, double bField) {
  const auto& reference = trackState.referencePoint;
  return fromCanonical({.phi0 = trackState.phi,
                        .d0 = trackState.D0,
                        .z0 = trackState.Z0,
                        .omega = trackState.omega,
                        .tanLambda = trackState.tanLambda,
                        .bField = bField,
                        .parameterReferencePoint = {reference.x, reference.y, reference.z}});
}

edm4hep::TrackState Helix::toTrackState(edm4hep::TrackState::Location location,
                                        const edm4hep::Vector3d& referencePoint) const {
  checkPoint(referencePoint);
  // Compute the parameters relative to the reference point as it is stored.
  const edm4hep::Vector3f storedReference(referencePoint.x, referencePoint.y, referencePoint.z);
  const auto canonical = canonicalAt({storedReference.x, storedReference.y, storedReference.z});
  edm4hep::TrackState trackState{};
  trackState.location = location;
  trackState.D0 = canonical.d0;
  trackState.phi = canonical.phi0;
  trackState.omega = m_omega;
  trackState.Z0 = canonical.z0;
  trackState.tanLambda = m_tanLambda;
  trackState.referencePoint = storedReference;
  return trackState;
}

edm4hep::Vector3d Helix::positionAt(double path) const {
  checkPath(path);
  const double halfAngle = 0.5 * m_omega * path;
  // sin(x)/x keeps the straight-line limit well behaved without subtracting
  // nearly equal sine/cosine values or introducing a curvature threshold.
  const double chord = path * (halfAngle == 0. ? 1. : std::sin(halfAngle) / halfAngle);
  return {m_position.x + chord * std::cos(m_phi - halfAngle), m_position.y + chord * std::sin(m_phi - halfAngle),
          m_position.z + path * m_tanLambda};
}

edm4hep::Vector3d Helix::momentumAt(double path) const {
  checkPath(path);
  const double phi = m_phi - m_omega * path;
  return {m_pt * std::cos(phi), m_pt * std::sin(phi), m_momentum.z};
}

std::optional<double> Helix::lengthToZ(double z) const {
  if (!std::isfinite(z)) {
    throw std::invalid_argument("Helix: z must be finite");
  }
  if (z == m_position.z) {
    return 0.;
  }
  if (m_tanLambda == 0.) {
    return std::nullopt;
  }
  const double path = (z - m_position.z) / m_tanLambda;
  if (!(path >= 0.) || !std::isfinite(path)) {
    return std::nullopt;
  }
  return path;
}

std::optional<double> Helix::lengthToRadius(double radius) const {
  if (!std::isfinite(radius) || radius < 0.) {
    throw std::invalid_argument("Helix: radius must be finite and non-negative");
  }
  const double ux = m_momentum.x / m_pt;
  const double uy = m_momentum.y / m_pt;
  const double along = m_position.x * ux + m_position.y * uy;
  const double normal = m_position.y * ux - m_position.x * uy;
  const double positionSquared = m_position.x * m_position.x + m_position.y * m_position.y;
  const double radiusSquared = radius * radius;
  const double excess = positionSquared - radiusSquared;
  if (std::abs(excess) <= roundingTolerance * (positionSquared + radiusSquared)) {
    return 0.;
  }
  const double curvatureNormal = m_omega * normal;
  const double curvatureExcess = 0.25 * m_omega * m_omega * excess;
  // The discriminant is radius^2 - offset^2. Evaluate it in this form since the
  // squared distance to the axis would hide the radius when starting far away.
  const double offset = std::abs(normal - 0.5 * m_omega * excess);
  const double offsetScale = std::abs(m_position.y * ux) + std::abs(m_position.x * uy) +
                             0.5 * std::abs(m_omega) * (positionSquared + radiusSquared);
  return firstCrossing(
      1. - curvatureNormal + curvatureExcess, 1. + std::abs(curvatureNormal) + std::abs(curvatureExcess), along, excess,
      (radius - offset) * (radius + offset), roundingTolerance * (radius + offsetScale) * (radius + offset));
}

std::optional<double> Helix::lengthToPlane(const edm4hep::Vector3d& point, const edm4hep::Vector3d& normal) const {
  const double normalLength = std::hypot(normal.x, normal.y);
  if (!finite(point) || !finite(normal) || normal.z != 0. || !(normalLength > 0.) || !std::isfinite(normalLength)) {
    throw std::invalid_argument("Helix: plane needs a finite point and a finite nonzero normal with zero z component");
  }
  const double nx = normal.x / normalLength;
  const double ny = normal.y / normalLength;
  const double distance = nx * (m_position.x - point.x) + ny * (m_position.y - point.y);
  const double distanceScale = std::abs(nx) * (std::abs(m_position.x) + std::abs(point.x)) +
                               std::abs(ny) * (std::abs(m_position.y) + std::abs(point.y));
  if (std::abs(distance) <= roundingTolerance * distanceScale) {
    return 0.;
  }
  // Components of the unit normal along the direction of motion and to its left.
  // A plane parallel to the motion must give exactly zero along it, otherwise
  // rounding creates a far crossing.
  const double ux = m_momentum.x / m_pt;
  const double uy = m_momentum.y / m_pt;
  double along = nx * ux + ny * uy;
  if (std::abs(along) <= roundingTolerance * (std::abs(nx * ux) + std::abs(ny * uy))) {
    along = 0.;
  }
  const double left = ny * ux - nx * uy;
  const double curvatureDistance = 0.25 * m_omega * m_omega * distance;
  const double curvatureLeft = 0.5 * m_omega * left;
  const double quadratic = curvatureDistance - curvatureLeft;
  const double quadraticScale = std::abs(curvatureDistance) + std::abs(curvatureLeft);
  const double halfLinear = 0.5 * along;
  return firstCrossing(quadratic, quadraticScale, halfLinear, distance, halfLinear * halfLinear - quadratic * distance,
                       roundingTolerance * (halfLinear * halfLinear + 2. * quadraticScale * std::abs(distance)));
}

std::optional<double> Helix::firstCrossing(double quadratic, double quadraticScale, double halfLinear, double constant,
                                           double discriminant, double discriminantTolerance) const {
  // With the turning angle t = omega * path and q = 2 tan(t / 2) / omega, the
  // crossing conditions are quadratics in q whose coefficients stay bounded as
  // omega -> 0, where they reduce to the straight-line equation and q to the path.
  // A zero leading coefficient represents a crossing at half a turn, which
  // lies at infinity in q. Retain that root even when cancellation rounds the
  // coefficient slightly away from zero.
  if (std::abs(quadratic) <= roundingTolerance * quadraticScale) {
    quadratic = 0.;
  }
  if (discriminant < -discriminantTolerance) {
    return std::nullopt;
  }
  if (std::abs(discriminant) <= discriminantTolerance) {
    discriminant = 0.;
  }
  const double k = -(halfLinear + std::copysign(std::sqrt(discriminant), halfLinear));
  const double infinity = std::numeric_limits<double>::infinity();
  const double firstRoot = quadratic == 0. ? infinity : k / quadratic;
  const double secondRoot = quadratic == 0. ? (halfLinear == 0. ? infinity : -constant / (2. * halfLinear))
                                            : (k == 0. ? infinity : constant / k);
  std::optional<double> best;
  for (const double q : {firstRoot, secondRoot}) {
    double path;
    if (std::isnan(q)) {
      continue;
    } else if (std::isinf(q)) {
      // The crossing is half a turn away.
      if (m_omega == 0.) {
        continue;
      }
      path = 0.5 * twoPi / std::abs(m_omega);
    } else {
      const double x = 0.5 * m_omega * q;
      path = x == 0. ? q : q * std::atan(x) / x;
      if (path < 0.) {
        if (m_omega == 0.) {
          continue;
        }
        path += twoPi / std::abs(m_omega);
      }
    }
    if (std::isfinite(path) && (!best || path < *best)) {
      best = path;
    }
  }
  return best;
}

Helix::Canonical Helix::canonicalAt(const edm4hep::Vector3d& reference) const {
  const double dx = m_position.x - reference.x;
  const double dy = m_position.y - reference.y;
  const double normal = dy * std::cos(m_phi) - dx * std::sin(m_phi);
  // Rationalize (1 - |omega * centre|) / omega to avoid cancellation at high pT.
  const double centreNorm = std::hypot(m_omega * dx + std::sin(m_phi), m_omega * dy - std::cos(m_phi));
  const double d0 = (2. * normal - m_omega * (dx * dx + dy * dy)) / (1. + centreNorm);
  const double path = projectedPath(reference);
  const double z0 = m_position.z - reference.z + path * m_tanLambda;
  if (!std::isfinite(d0) || !std::isfinite(z0)) {
    throw std::invalid_argument("Helix: unrepresentable impact parameters");
  }
  return {d0, std::remainder(m_phi - m_omega * path, twoPi), z0};
}

double Helix::projectedPath(const edm4hep::Vector3d& point) const {
  const double dx = point.x - m_position.x;
  const double dy = point.y - m_position.y;
  const double along = dx * std::cos(m_phi) + dy * std::sin(m_phi);
  if (m_omega == 0.) {
    return along;
  }
  const double normal = dy * std::cos(m_phi) - dx * std::sin(m_phi);
  // At the circle centre all azimuths have the same transverse distance.
  return atCentre(m_omega, along, normal) ? 0. : std::atan2(m_omega * along, 1. + m_omega * normal) / m_omega;
}

edm4hep::Vector3d Helix::getExtrapolatedMomentum(const edm4hep::Vector3d& point) const {
  checkPoint(point);
  return momentumAt(projectedPath(point));
}

Helix::PointDistance Helix::getDistanceToPoint(const edm4hep::Vector3d& point) const {
  checkPoint(point);
  // The transverse residual comes from the local projection; whole turns only
  // change the path and the longitudinal residual.
  const double localPath = projectedPath(point);
  double path = localPath;
  if (m_omega != 0. && m_tanLambda != 0.) {
    const double dx = point.x - m_position.x;
    const double dy = point.y - m_position.y;
    const double normal = dy * std::cos(m_phi) - dx * std::sin(m_phi);
    const double along = dx * std::cos(m_phi) + dy * std::sin(m_phi);
    if (atCentre(m_omega, along, normal)) {
      path = (point.z - m_position.z) / m_tanLambda;
    } else {
      const double period = twoPi / std::abs(m_omega);
      const double zPeriod = period * m_tanLambda;
      const double turns = std::round((point.z - m_position.z - path * m_tanLambda) / zPeriod);
      if (turns != 0.) {
        path += turns * period;
      }
    }
  }
  const auto projection = positionAt(localPath);
  const double transverse = std::hypot(point.x - projection.x, point.y - projection.y);
  const double longitudinal = std::abs(point.z - m_position.z - path * m_tanLambda);
  return {transverse, longitudinal, std::hypot(transverse, longitudinal), path};
}

} // namespace edm4hep::utils
