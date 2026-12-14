#ifndef FCCANALYSES_CORE_KINEMATICS_H
#define FCCANALYSES_CORE_KINEMATICS_H

#include <cmath>

#include "ROOT/RVec.hxx"
#include "TLorentzVector.h"

/**
 * @brief Kinematic getters and selections shared by particle types with
 *        `momentum`, `mass` and `charge` members (e.g. edm4hep::MCParticleData
 *        and edm4hep::ReconstructedParticleData).
 */
namespace FCCAnalyses::Core::Kinematics {

/** \addtogroup grp_kinematics @{ */

/// Transverse momenta of the input particles
template <typename T>
ROOT::VecOps::RVec<float> get_pt(const ROOT::VecOps::RVec<T> &in) {
  ROOT::VecOps::RVec<float> result;
  for (size_t i = 0; i < in.size(); ++i) {
    result.push_back(sqrt(in[i].momentum.x * in[i].momentum.x +
                          in[i].momentum.y * in[i].momentum.y));
  }
  return result;
}

/// Lorentz vectors of the input particles
template <typename T>
ROOT::VecOps::RVec<TLorentzVector> get_tlv(const ROOT::VecOps::RVec<T> &in) {
  ROOT::VecOps::RVec<TLorentzVector> result;
  for (auto &p : in) {
    TLorentzVector tlv;
    tlv.SetXYZM(p.momentum.x, p.momentum.y, p.momentum.z, p.mass);
    result.push_back(tlv);
  }
  return result;
}

namespace detail {
/// Apply a TLorentzVector getter to every input particle
template <typename T, typename F>
ROOT::VecOps::RVec<float> from_tlv(const ROOT::VecOps::RVec<T> &in, F &&f) {
  ROOT::VecOps::RVec<float> result;
  for (auto &p : in) {
    TLorentzVector tlv;
    tlv.SetXYZM(p.momentum.x, p.momentum.y, p.momentum.z, p.mass);
    result.push_back(f(tlv));
  }
  return result;
}
} // namespace detail

/// Momenta of the input particles
template <typename T>
ROOT::VecOps::RVec<float> get_p(const ROOT::VecOps::RVec<T> &in) {
  return detail::from_tlv(in, [](const TLorentzVector &v) { return v.P(); });
}

/// Pseudorapidities of the input particles
template <typename T>
ROOT::VecOps::RVec<float> get_eta(const ROOT::VecOps::RVec<T> &in) {
  return detail::from_tlv(in, [](const TLorentzVector &v) { return v.Eta(); });
}

/// Rapidities of the input particles
template <typename T>
ROOT::VecOps::RVec<float> get_y(const ROOT::VecOps::RVec<T> &in) {
  return detail::from_tlv(in,
                          [](const TLorentzVector &v) { return v.Rapidity(); });
}

/// Azimuthal angles of the input particles
template <typename T>
ROOT::VecOps::RVec<float> get_phi(const ROOT::VecOps::RVec<T> &in) {
  return detail::from_tlv(in, [](const TLorentzVector &v) { return v.Phi(); });
}

/// Polar angles of the input particles
template <typename T>
ROOT::VecOps::RVec<float> get_theta(const ROOT::VecOps::RVec<T> &in) {
  return detail::from_tlv(in,
                          [](const TLorentzVector &v) { return v.Theta(); });
}

/// x components of the momenta of the input particles
template <typename T>
ROOT::VecOps::RVec<float> get_px(const ROOT::VecOps::RVec<T> &in) {
  ROOT::VecOps::RVec<float> result;
  for (auto &p : in) {
    result.push_back(p.momentum.x);
  }
  return result;
}

/// y components of the momenta of the input particles
template <typename T>
ROOT::VecOps::RVec<float> get_py(const ROOT::VecOps::RVec<T> &in) {
  ROOT::VecOps::RVec<float> result;
  for (auto &p : in) {
    result.push_back(p.momentum.y);
  }
  return result;
}

/// z components of the momenta of the input particles
template <typename T>
ROOT::VecOps::RVec<float> get_pz(const ROOT::VecOps::RVec<T> &in) {
  ROOT::VecOps::RVec<float> result;
  for (auto &p : in) {
    result.push_back(p.momentum.z);
  }
  return result;
}

/// Masses of the input particles
template <typename T>
ROOT::VecOps::RVec<float> get_mass(const ROOT::VecOps::RVec<T> &in) {
  ROOT::VecOps::RVec<float> result;
  for (auto &p : in) {
    result.push_back(p.mass);
  }
  return result;
}

/// Charges of the input particles
template <typename T>
ROOT::VecOps::RVec<float> get_charge(const ROOT::VecOps::RVec<T> &in) {
  ROOT::VecOps::RVec<float> result;
  for (auto &p : in) {
    result.push_back(p.charge);
  }
  return result;
}

/// Number of input particles
template <typename T> int get_n(const ROOT::VecOps::RVec<T> &x) {
  int result = x.size();
  return result;
}

/// Select particles with transverse momentum greater than a minimum value
/// [GeV]
template <typename T> struct sel_pt {
  sel_pt(float arg_min_pt) : m_min_pt(arg_min_pt) {};
  float m_min_pt; //> transverse momentum threshold [GeV]
  ROOT::VecOps::RVec<T> operator()(ROOT::VecOps::RVec<T> in) {
    ROOT::VecOps::RVec<T> result;
    result.reserve(in.size());
    for (size_t i = 0; i < in.size(); ++i) {
      auto &p = in[i];
      if (std::sqrt(std::pow(p.momentum.x, 2) + std::pow(p.momentum.y, 2)) >
          m_min_pt) {
        result.emplace_back(p);
      }
    }
    return result;
  }
};

/** @} */

} // namespace FCCAnalyses::Core::Kinematics

#endif
