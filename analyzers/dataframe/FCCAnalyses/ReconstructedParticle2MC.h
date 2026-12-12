
#ifndef  RECONSTRUCTEDPARTICLE2MC_ANALYZERS_H
#define  RECONSTRUCTEDPARTICLE2MC_ANALYZERS_H

#include <cmath>
#include <vector>

#include "ROOT/RVec.hxx"
#include "edm4hep/ReconstructedParticleData.h"
#include "edm4hep/MCParticleData.h"
#include "podio/ObjectID.h"
#include "TLorentzVector.h"

namespace FCCAnalyses{

namespace ReconstructedParticle2MC{

   /// select ReconstructedParticles matched with a MC particle of a given PDG_id
  struct selRP_PDG {
    selRP_PDG(int arg_PDG, bool arg_chargedOnly);
    int m_PDG = 13 ;
    bool m_chargedOnly = true;
    std::vector<edm4hep::ReconstructedParticleData> operator()(
        const ROOT::VecOps::RVec<int> &recind,
        const ROOT::VecOps::RVec<int> &mcind,
        const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco,
        const ROOT::VecOps::RVec<edm4hep::MCParticleData> &mc);
  };

   /// select ReconstructedParticles matched with a MC particle of a given PDG_id
  struct selRP_PDG_index {
    selRP_PDG_index(int arg_PDG, bool arg_chargedOnly);
    int m_PDG = 13 ;
    bool m_chargedOnly = true;
    ROOT::VecOps::RVec<int> operator()(
        const ROOT::VecOps::RVec<int> &recind,
        const ROOT::VecOps::RVec<int> &mcind,
        const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco,
        const ROOT::VecOps::RVec<edm4hep::MCParticleData> &mc);
  };


  /// select ReconstructedParticles with transverse momentum greater than a minimum value [GeV]
  struct getRP2MC_p_func {
    ROOT::VecOps::RVec<float> operator()(
        const ROOT::VecOps::RVec<int> &recin,
        const ROOT::VecOps::RVec<int> &mcin,
        const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco,
        const ROOT::VecOps::RVec<edm4hep::MCParticleData> &mc);
  };

  /// Return the D0 of a track to a reconstructed particle
  ROOT::VecOps::RVec<float>
  getRP2MC_p(const ROOT::VecOps::RVec<int> &recin,
             const ROOT::VecOps::RVec<int> &mcin,
             const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco,
             const ROOT::VecOps::RVec<edm4hep::MCParticleData> &mc);

  /// Return the D0 of a track to a reconstructed particle
  ROOT::VecOps::RVec<float> getRP2MC_px(
      const ROOT::VecOps::RVec<int> &recin, const ROOT::VecOps::RVec<int> &mcin,
      const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco,
      const ROOT::VecOps::RVec<edm4hep::MCParticleData> &mc);

  /// Return the D0 of a track to a reconstructed particle
  ROOT::VecOps::RVec<float> getRP2MC_py(
      const ROOT::VecOps::RVec<int> &recin, const ROOT::VecOps::RVec<int> &mcin,
      const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco,
      const ROOT::VecOps::RVec<edm4hep::MCParticleData> &mc);

  /// Return the D0 of a track to a reconstructed particle
  ROOT::VecOps::RVec<float> getRP2MC_pz(
      const ROOT::VecOps::RVec<int> &recin, const ROOT::VecOps::RVec<int> &mcin,
      const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco,
      const ROOT::VecOps::RVec<edm4hep::MCParticleData> &mc);

  /// Return the D0 of a track to a reconstructed particle
  ROOT::VecOps::RVec<float> getRP2MC_mass(
      const ROOT::VecOps::RVec<int> &recin, const ROOT::VecOps::RVec<int> &mcin,
      const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco,
      const ROOT::VecOps::RVec<edm4hep::MCParticleData> &mc);

  /// Return the D0 of a track to a reconstructed particle
  ROOT::VecOps::RVec<float> getRP2MC_charge(
      const ROOT::VecOps::RVec<int> &recin, const ROOT::VecOps::RVec<int> &mcin,
      const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco,
      const ROOT::VecOps::RVec<edm4hep::MCParticleData> &mc);

  /// Return the D0 of a track to a reconstructed particle
  ROOT::VecOps::RVec<float> getRP2MC_pdg(
      const ROOT::VecOps::RVec<int> &recin, const ROOT::VecOps::RVec<int> &mcin,
      const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco,
      const ROOT::VecOps::RVec<edm4hep::MCParticleData> &mc);

  /// Return the D0 of a track to a reconstructed particle
  ROOT::VecOps::RVec<TLorentzVector> getRP2MC_tlv(
      const ROOT::VecOps::RVec<int> &recin, const ROOT::VecOps::RVec<int> &mcin,
      const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco,
      const ROOT::VecOps::RVec<edm4hep::MCParticleData> &mc);

  /// Return the D0 of a track to a reconstructed particle
  ROOT::VecOps::RVec<int> getRP2MC_index(
      const ROOT::VecOps::RVec<int> &recin, const ROOT::VecOps::RVec<int> &mcin,
      const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco);

  /// Return the D0 of a track to a reconstructed particle
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<int>> getRP2MC_indexVec(
      const ROOT::VecOps::RVec<int> &recin, const ROOT::VecOps::RVec<int> &mcin,
      const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco);

  /// Return the D0 of a track to a reconstructed particle
  ROOT::VecOps::RVec<int> getRP2MC_index_test(
      const ROOT::VecOps::RVec<int> &recin, const ROOT::VecOps::RVec<int> &mcin,
      const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco,
      const ROOT::VecOps::RVec<edm4hep::MCParticleData> &mc,
      const ROOT::VecOps::RVec<int> &parents);

  /// Return the D0 of a track to a reconstructed particle
  ROOT::VecOps::RVec<int> getRP2MC_parentid(
      const ROOT::VecOps::RVec<int> &recin, const ROOT::VecOps::RVec<int> &mcin,
      const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco,
      const ROOT::VecOps::RVec<edm4hep::MCParticleData> &mc,
      const ROOT::VecOps::RVec<int> &parents);

  /// select ReconstructedParticles matched with a MC  charged hadrons
  std::vector<edm4hep::ReconstructedParticleData> selRP_ChargedHadrons(
      const ROOT::VecOps::RVec<int> &recind,
      const ROOT::VecOps::RVec<int> &mcind,
      const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco,
      const ROOT::VecOps::RVec<edm4hep::MCParticleData> &mc);

  /// select ReconstructedParticles matched to the (stable) MC particles whose indices are passed in a list
  ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> selRP_matched_to_list(
      const ROOT::VecOps::RVec<int> &mcParticles_indices,
      const ROOT::VecOps::RVec<int> &recind,
      const ROOT::VecOps::RVec<int> &mcind,
      const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco,
      const ROOT::VecOps::RVec<edm4hep::MCParticleData> &mc);

  /// return the index of the MC particle that is associated to a given track (via the track-reco association)
  int getTrack2MC_index(
      int track_index, const ROOT::VecOps::RVec<int> &recind,
      const ROOT::VecOps::RVec<int> &mcind,
      const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco);

}//end NS ReconstructedParticle2MC

}//end NS FCCAnalyses
#endif
