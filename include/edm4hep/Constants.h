/*
 * Copyright (c) 2014-2024 Key4hep-Project.
 *
 * This file is part of Key4hep.
 * See https://key4hep.github.io/key4hep-doc/ for further info.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#ifndef EDM4HEP_CONSTANTS_H
#define EDM4HEP_CONSTANTS_H

#include "edm4hep/Units.h"

#include <cstdint>

namespace edm4hep {

/// @namespace edm4hep::labels
/// @brief Namespace that contains commonly used collection, parameter or
/// configuration names
///
/// The constants defined in this namespace are agreed upon or conventional
/// names for commonly used collection, parameter or configuration names.
/// Whenever possible these should be used instead of the string constants they
/// are defined as. For some of the parameters their proper usage is also
/// detailed in the documentation of datatypes.
///
/// ## Example Usage
///
/// Labels can be used from both python and c++, e.g. via
/// ~~~{.cpp}
/// #include <edm4hep/Constants.h>
///
/// const auto& mcParticles = event.get<edm4hep::MCParticleCollection>(edm4hep::lables::MCParticles);
/// ~~~
/// or
/// ~~~{.py}
/// import edm4hep
///
/// algorithm.InputMCCollection = edm4hep.labels.MCParticles
/// ~~~
///
/// ## Adding new labels
///
/// New labels can simply be added. They should codify an already existing
/// convention or be used to introduce one in case it's necessary to do so.
namespace labels {
  static constexpr const char* CellIDEncoding = "CellIDEncoding";
  static constexpr const char* EventHeader = "EventHeader";
  static constexpr const char* EventWeightsNames = "EventWeightNames";
  static constexpr const char* ShapeParameterNames = "shapeParameterNames";
  static constexpr const char* EventFilterStats = "EventFilterStats";
  /// The canonical name for the main MCParticle collection
  static constexpr const char* MCParticles = "MCParticles";
  /// The collection parameter name for accessing the names of the parameters for
  /// a ParticleID collection
  static constexpr const char* PIDParameterNames = "ParameterNames";
  static constexpr const char* PIDAlgoName = "AlgoName";
  static constexpr const char* PIDAlgoType = "AlgoType";

  // Parameter names for Generator level metadata
  static constexpr const char* GeneratorToolVersions = "GeneratorToolVersions";
  static constexpr const char* GeneratorToolNames = "GeneratorToolNames";
  static constexpr const char* GeneratorToolDescriptions = "GeneratorToolDescriptions";
  static constexpr const char* GeneratorEventParameters = "GeneratorEventParameters";
  static constexpr const char* GeneratorWeightNames = "GeneratorWeightNames";
  /// Random seed used by the event generator (e.g. Pythia8)
  static constexpr const char* GeneratorRandomSeed = "GeneratorRandomSeed";

  /// Random seed used by the simulation (e.g. Delphes, ddsim)
  static constexpr const char* SimulationRandomSeed = "SimulationRandomSeed";

  /// Random seed used by the reconstruction
  static constexpr const char* ReconstructionRandomSeed = "ReconstructionRandomSeed";
} // namespace labels

// Use 16 bits to encode the dimension
// Could go to 8 bits, but would need a fix in podio first
using DimType = std::uint16_t;

/// The enum for accessing cartesian coordinate values in covariance matrices
enum class Cartesian : DimType { x = 0, y, z };

/// The enum for accessing four momentum coordinate values in covariance
/// matrices
enum class FourMomCoords : DimType { x = 0, y, z, t };

/// The enum for accessing track parameter values in covariance matrices
enum class TrackParams : DimType { d0 = 0, phi, omega, z0, tanLambda, time };

/// Enum for accessing the covariance matrix in the TrackerPulse
enum class TrackerPulseDims : DimType { charge = 0, time };

/// @namespace edm4hep::constants
/// @brief Useful physical constants (in natural EDM4hep units)
namespace constants {
  /// Speed of light (in mm / ns)
  static constexpr double c_light = 299792458 * units::m / units::s;
} // namespace constants

} // namespace edm4hep

#endif // EDM4HEP_CONSTANTS_H
