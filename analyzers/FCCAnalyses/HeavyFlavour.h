#ifndef FCCANALYSES_HEAVYFLAVOUR_H
#define FCCANALYSES_HEAVYFLAVOUR_H

#include <vector>
#include "ROOT/RVec.hxx"
#include "TLorentzVector.h"
#include "edm4hep/MCParticleData.h"
#include "edm4hep/ReconstructedParticleData.h"
#include "edm4hep/TrackState.h"
#include "edm4hep/VertexData.h"
#include "FCCAnalyses/Vertexing.h"

namespace FCCAnalyses::HeavyFlavour {

  struct FCCAnalysesComposite2{
    TLorentzVector particle;
    int vertex = -1;   ///< index in the vertex collection; -1 = not set
    int charge = 0;
    int mc_index = -1; ///< index in the MC particle collection; -1 = not set
  };

  struct sel_tau23pi {
    sel_tau23pi(float arg_masslow, float arg_masshigh, float arg_p,
                float arg_angle, bool arg_rho);
    float m_masslow=0.05;
    float m_masshigh=3.0;
    float m_p=1.;
    float m_angle=1.;
    bool m_rho = true;
    ROOT::VecOps::RVec<FCCAnalysesComposite2> operator() (ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							  ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop);
  };

  ROOT::VecOps::RVec<edm4hep::TrackState> get_pseudotrack(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							  ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop);

  ROOT::VecOps::RVec<FCCAnalysesComposite2> build_tau23pi(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							  ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop);

  ROOT::VecOps::RVec<FCCAnalysesComposite2> build_B2Kstee(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							  ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop);

  ROOT::VecOps::RVec<FCCAnalysesComposite2> build_B2Kstmumu(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							    ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop);

  ROOT::VecOps::RVec<FCCAnalysesComposite2> build_Bd2KstNuNu(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							     ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop);

  ROOT::VecOps::RVec<FCCAnalysesComposite2> build_Bs2PhiNuNu(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							     ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop);

  ROOT::VecOps::RVec<FCCAnalysesComposite2> build_Bd2MuMu(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							  ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop);

  ROOT::VecOps::RVec<FCCAnalysesComposite2> add_truthmatched2(ROOT::VecOps::RVec<FCCAnalysesComposite2> comp,
							      ROOT::VecOps::RVec<edm4hep::MCParticleData> mc,
							      ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							      ROOT::VecOps::RVec<int> rp2mc,
							      ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop,
							      ROOT::VecOps::RVec<int> ind);

  ROOT::VecOps::RVec<int> get_trueVertex(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> vertex,
					 ROOT::VecOps::RVec<edm4hep::MCParticleData> mc,
					 ROOT::VecOps::RVec<int> ind,
					 int mother,
					 int grandmother);

  int getFCCAnalysesComposite_N(ROOT::VecOps::RVec<FCCAnalysesComposite2> in);

  ROOT::VecOps::RVec<float> getFCCAnalysesComposite_mass(ROOT::VecOps::RVec<FCCAnalysesComposite2> in);

  ROOT::VecOps::RVec<float> getFCCAnalysesComposite_mass(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
							 ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex);

  ROOT::VecOps::RVec<float> getFCCAnalysesComposite_mass(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
						    ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
						    ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop,
						    int index);

  ROOT::VecOps::RVec<int> getFCCAnalysesComposite_type(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
						    ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
						    ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop,
						    int index);

  ROOT::VecOps::RVec<float> getFCCAnalysesComposite_p(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
						      int type);

  ROOT::VecOps::RVec<float> getFCCAnalysesComposite_B(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
						      ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
						      ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop);

  ROOT::VecOps::RVec<float> getFCCAnalysesComposite_p(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
						      ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
						      ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop,
						      int index,
						      int type);

  ROOT::VecOps::RVec<int> getFCCAnalysesComposite_charge(ROOT::VecOps::RVec<FCCAnalysesComposite2> in);

  ROOT::VecOps::RVec<int> getFCCAnalysesComposite_vertex(ROOT::VecOps::RVec<FCCAnalysesComposite2> in);

  ROOT::VecOps::RVec<int> getFCCAnalysesComposite_mcvertex(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
							   ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex);

  ROOT::VecOps::RVec<int> getFCCAnalysesComposite_q(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
						    ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
						    ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop,
						    int index);

  ROOT::VecOps::RVec<float> getFCCAnalysesComposite_d0(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
						       ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
						       int index);

  ROOT::VecOps::RVec<float> getFCCAnalysesComposite_z0(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
						       ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
						       int index);

  ROOT::VecOps::RVec<edm4hep::TrackState> getFCCAnalysesComposite_track(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
									ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex);

  ROOT::VecOps::RVec<int> getFCCAnalysesComposite_truthMatch(ROOT::VecOps::RVec<FCCAnalysesComposite2> in);

  ROOT::VecOps::RVec<ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData>> build_rho(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
										       ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
										       ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop);

  ROOT::VecOps::RVec<edm4hep::TrackState> get_truetrack(ROOT::VecOps::RVec<int> in,
							ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> vertex,
							ROOT::VecOps::RVec<edm4hep::MCParticleData> mc);

  int get_Npos(ROOT::VecOps::RVec<float> in);
  int get_Nneg(ROOT::VecOps::RVec<float> in);

  ROOT::VecOps::RVec<edm4hep::MCParticleData> build_truerho(ROOT::VecOps::RVec<int> vertexind,
							    ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> vertex,
							    ROOT::VecOps::RVec<edm4hep::MCParticleData> mc);

  ROOT::VecOps::RVec<float> getFCCAnalysesComposite_anglethrust(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
								ROOT::VecOps::RVec<float> thrust);

  int has_anglethrust_emin(ROOT::VecOps::RVec<float> angle);

  int selTauCand( ROOT::VecOps::RVec<float> mass,
		  ROOT::VecOps::RVec<int> vertex_ind,
		  ROOT::VecOps::RVec<float> vertex_chi2);

  int selTauCandTM(ROOT::VecOps::RVec<int> mcvertex,
		   ROOT::VecOps::RVec<int> truevertex,
		   int CandInd);

} // namespace FCCAnalyses::HeavyFlavour

#endif
