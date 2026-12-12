#include "FCCAnalyses/Vertexing.h"
#include "FCCAnalyses/Core/Constants.h"
#include "edm4hep/EDM4hepVersion.h"
#if __has_include("edm4hep/utils/bit_utils.h")
#include "edm4hep/utils/bit_utils.h"
#endif
#include "FCCAnalyses/Core/ReconstructedParticle.h"
#include "FCCAnalyses/Vertexing/FitterSimple.h"
#include "FCCAnalyses/EventShape.h"
#include <cstddef>

#include "TrkUtil.h" // from delphes

#include <iostream>

namespace FCCAnalyses {

namespace Vertexing {

TVector3 ParToP(TVectorD Par) {
  double fB = 2; // 2 Tesla
  TrkUtil tu;
  return tu.ParToP(Par, fB);
}

TVectorD XPtoPar(TVector3 x, TVector3 p, Double_t Q) {
  double fB = 2; // 2 Tesla
  TrkUtil tu;
  return tu.XPtoPar(x, p, Q, fB);
}

//
// Selection of particles based on the d0 / z0 significances of the associated
// track
//
selTracks::selTracks(float arg_d0sig_min, float arg_d0sig_max,
                     float arg_z0sig_min, float arg_z0sig_max)
    : m_d0sig_min(arg_d0sig_min), m_d0sig_max(arg_d0sig_max),
      m_z0sig_min(arg_z0sig_min), m_z0sig_max(arg_z0sig_max){};
ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> selTracks::operator()(
    ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop,
    ROOT::VecOps::RVec<edm4hep::TrackState> tracks) {

  ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> result;
  result.reserve(recop.size());

  for (size_t i = 0; i < recop.size(); ++i) {
    auto &p = recop[i];
    if (p.tracks_begin < tracks.size()) {
      auto &tr = tracks.at(p.tracks_begin);
      double d0sig = fabs(tr.D0 / sqrt(tr.covMatrix[0]));
      if (fabs(d0sig) > m_d0sig_max || fabs(d0sig) < m_d0sig_min)
        continue;
      // double z0sig = fabs( tr.Z0 / sqrt( tr.covMatrix[12]) );
      double z0sig =
          fabs(tr.Z0 / sqrt(tr.covMatrix[9])); // covMat = lower-triangle
      if (fabs(z0sig) > m_z0sig_max || fabs(z0sig) < m_z0sig_min)
        continue;
      result.emplace_back(p);
    }
  }
  return result;
}

//
// Selection of primary particles based on the matching of RecoParticles
// to MC particles
//
ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData>
SelPrimaryTracks(ROOT::VecOps::RVec<int> recind, ROOT::VecOps::RVec<int> mcind,
                 ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> reco,
                 ROOT::VecOps::RVec<edm4hep::MCParticleData> mc,
                 TVector3 MC_EventPrimaryVertex) {

  ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> result;
  result.reserve(reco.size());

  // Event primary vertex:
  double xvtx0 = MC_EventPrimaryVertex[0];
  double yvtx0 = MC_EventPrimaryVertex[1];
  double zvtx0 = MC_EventPrimaryVertex[2];

  for (unsigned int i = 0; i < recind.size(); i++) {
    double xvtx = mc.at(mcind.at(i)).vertex.x;
    double yvtx = mc.at(mcind.at(i)).vertex.y;
    double zvtx = mc.at(mcind.at(i)).vertex.z;
    // primary particle ?
    double zero = 1e-12;
    if (fabs(xvtx - xvtx0) < zero && fabs(yvtx - yvtx0) < zero &&
        fabs(zvtx - zvtx0) < zero) {
      int reco_idx = recind.at(i);
      result.push_back(reco.at(reco_idx));
    }
  }
  return result;
}

int get_nTracks(ROOT::VecOps::RVec<edm4hep::TrackState> tracks) {
  int nt = tracks.size();
  return nt;
}

bool compare_Tracks(const edm4hep::TrackState &tr1,
                    const edm4hep::TrackState &tr2) {
  if (tr1.D0 == tr2.D0 && tr1.phi == tr2.phi && tr1.omega == tr2.omega &&
      tr1.Z0 == tr2.Z0 && tr1.tanLambda == tr2.tanLambda &&
      tr1.time == tr2.time && tr1.referencePoint.x == tr2.referencePoint.x &&
      tr1.referencePoint.y == tr2.referencePoint.y &&
      tr1.referencePoint.z == tr2.referencePoint.z)
    return true;
  return false;
}

// ----------------------------------------------------------------------------------------

// --- Conversion methods between the Delphes and edm4hep conventions

TVectorD Edm4hep2Delphes_TrackParam(const TVectorD &param, bool Units_mm) {

  double conv = 1e-3; // convert mm to m
  if (Units_mm)
    conv = 1.;

  double scale0 = conv; // convert mm to m if needed
  double scale1 = 1;
  double scale2 = 0.5 / conv; // C = rho/2, convert from mm-1 to m-1
  double scale3 = conv;       // convert mm to m
  double scale4 = 1.;
  scale2 = -scale2; // sign of omega

  TVectorD result(5);
  result[0] = param[0] * scale0;
  result[1] = param[1] * scale1;
  result[2] = param[2] * scale2;
  result[3] = param[3] * scale3;
  result[4] = param[4] * scale4;

  return result;
}

TVectorD Delphes2Edm4hep_TrackParam(const TVectorD &param, bool Units_mm) {

  double conv = 1e-3; // convert mm to m
  if (Units_mm)
    conv = 1.;

  double scale0 = conv; // convert mm to m if needed
  double scale1 = 1;
  double scale2 = 0.5 / conv; // C = rho/2, convert from mm-1 to m-1
  double scale3 = conv;       // convert mm to m
  double scale4 = 1.;
  scale2 = -scale2; // sign of omega

  TVectorD result(5);
  result[0] = param[0] / scale0;
  result[1] = param[1] / scale1;
  result[2] = param[2] / scale2;
  result[3] = param[3] / scale3;
  result[4] = param[4] / scale4;

  return result;
}

#if __has_include("edm4hep/CovMatrix6f.h")
TMatrixDSym
Edm4hep2Delphes_TrackCovMatrix(const edm4hep::CovMatrix6f &covMatrix,
                               bool Units_mm) {
  return Edm4hep2Delphes_TrackCovMatrix(covMatrix.values, Units_mm);
}
#endif

TMatrixDSym
Edm4hep2Delphes_TrackCovMatrix(const std::array<float, 21> &covMatrix,
                               bool Units_mm) {

  // careful: since summer 2022, the covariance matrix in edm4hep is an array of
  // 21 floats because the time has been added as a 6th track parameter. But
  // Delphes (and k4marlinWrapper) samples still fill it as an array of 15
  // floats.

  double conv = 1e-3; // convert mm to m
  if (Units_mm)
    conv = 1.;

  double scale0 = conv; // convert mm to m if needed
  double scale1 = 1;
  double scale2 = 0.5 / conv; // C = rho/2, convert from mm-1 to m-1
  double scale3 = conv;       // convert mm to m
  double scale4 = 1.;
  scale2 = -scale2; // sign of omega

  TMatrixDSym covM(5);

  covM[0][0] = covMatrix[0] * scale0 * scale0;

  covM[1][0] = covMatrix[1] * scale1 * scale0;
  covM[1][1] = covMatrix[2] * scale1 * scale1;

  covM[0][1] = covM[1][0];

  covM[2][0] = covMatrix[3] * scale2 * scale0;
  covM[2][1] = covMatrix[4] * scale2 * scale1;
  covM[2][2] = covMatrix[5] * scale2 * scale2;

  covM[0][2] = covM[2][0];
  covM[1][2] = covM[2][1];

  covM[3][0] = covMatrix[6] * scale3 * scale0;
  covM[3][1] = covMatrix[7] * scale3 * scale1;
  covM[3][2] = covMatrix[8] * scale3 * scale2;
  covM[3][3] = covMatrix[9] * scale3 * scale3;

  covM[0][3] = covM[3][0];
  covM[1][3] = covM[3][1];
  covM[2][3] = covM[3][2];

  covM[4][0] = covMatrix[10] * scale4 * scale0;
  covM[4][1] = covMatrix[11] * scale4 * scale1;
  covM[4][2] = covMatrix[12] * scale4 * scale2;
  covM[4][3] = covMatrix[13] * scale4 * scale3;
  covM[4][4] = covMatrix[14] * scale4 * scale4;

  covM[0][4] = covM[4][0];
  covM[1][4] = covM[4][1];
  covM[2][4] = covM[4][2];
  covM[3][4] = covM[4][3];

  return covM;
}

std::array<float, 21> Delphes2Edm4hep_TrackCovMatrix(const TMatrixDSym &cov,
                                                     bool Units_mm) {

  // careful: since summer 2022, the covariance matrix in edm4hep is an array of
  // 21 floats because the time has been added as a 6th track parameter. But
  // Delphes (and k4marlinWrapper) samples still fill it as an array of 15
  // floats.

  double conv = 1e-3; // convert mm to m
  if (Units_mm)
    conv = 1.;

  double scale0 = conv; // convert mm to m if needed
  double scale1 = 1;
  double scale2 = 0.5 / conv; // C = rho/2, convert from mm-1 to m-1
  double scale3 = conv;       // convert mm to m
  double scale4 = 1.;
  scale2 = -scale2; // sign of omega

  std::array<float, 21> covMatrix;
  covMatrix[0] = cov[0][0] / (scale0 * scale0);
  covMatrix[1] = cov[1][0] / (scale1 * scale0);
  covMatrix[2] = cov[1][1] / (scale1 * scale1);
  covMatrix[3] = cov[2][0] / (scale0 * scale2);
  covMatrix[4] = cov[2][1] / (scale1 * scale2);
  covMatrix[5] = cov[2][2] / (scale2 * scale2);
  covMatrix[6] = cov[3][0] / (scale3 * scale0);
  covMatrix[7] = cov[3][1] / (scale3 * scale1);
  covMatrix[8] = cov[3][2] / (scale3 * scale2);
  covMatrix[9] = cov[3][3] / (scale3 * scale3);
  covMatrix[10] = cov[4][0] / (scale4 * scale0);
  covMatrix[11] = cov[4][1] / (scale4 * scale1);
  covMatrix[12] = cov[4][2] / (scale4 * scale2);
  covMatrix[13] = cov[4][3] / (scale4 * scale3);
  covMatrix[14] = cov[4][4] / (scale4 * scale4);

  for (int i = 15; i < 21; i++) {
    covMatrix[i] = 0.;
  }

  return covMatrix;
}

TVectorD get_trackParam(edm4hep::TrackState &atrack, bool Units_mm) {
  double d0 = atrack.D0;
  double phi0 = atrack.phi;
  double omega = atrack.omega;
  double z0 = atrack.Z0;
  double tanlambda = atrack.tanLambda;
  TVectorD param(5);
  param[0] = d0;
  param[1] = phi0;
  param[2] = omega;
  param[3] = z0;
  param[4] = tanlambda;
  TVectorD res = Edm4hep2Delphes_TrackParam(param, Units_mm);

  return res;
}

TMatrixDSym get_trackCov(const edm4hep::TrackState &atrack, bool Units_mm) {
  const auto &covMatrix = atrack.covMatrix;

  return Edm4hep2Delphes_TrackCovMatrix(covMatrix, Units_mm);
}

// ----------------------------------------------------------------------------------------

FCCAnalysesVertex
get_FCCAnalysesVertex(ROOT::VecOps::RVec<FCCAnalysesVertex> TheVertexColl,
                      int index) {
  FCCAnalysesVertex result;
  if (index >= 0 && static_cast<std::size_t>(index) < TheVertexColl.size())
    result = TheVertexColl.at(index);
  return result;
}

int get_Nvertex(ROOT::VecOps::RVec<FCCAnalysesVertex> TheVertexColl) {
  return TheVertexColl.size();
}

edm4hep::VertexData get_VertexData(FCCAnalysesVertex TheVertex) {
  return TheVertex.vertex;
}

ROOT::VecOps::RVec<edm4hep::VertexData>
get_VertexData(ROOT::VecOps::RVec<FCCAnalysesVertex> TheVertexColl) {
  ROOT::VecOps::RVec<edm4hep::VertexData> result;
  for (unsigned int i = 0; i < TheVertexColl.size(); i++) {
    result.push_back(TheVertexColl.at(i).vertex);
  }
  return result;
}

edm4hep::VertexData
get_VertexData(ROOT::VecOps::RVec<FCCAnalysesVertex> TheVertexColl, int index) {
  edm4hep::VertexData result = {};
  if (index >= 0 && static_cast<std::size_t>(index) < TheVertexColl.size())
    result = TheVertexColl.at(index).vertex;
  return result;
}

int get_VertexNtrk(FCCAnalysesVertex TheVertex) { return TheVertex.ntracks; }

ROOT::VecOps::RVec<int>
get_VertexNtrk(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices) {
  ROOT::VecOps::RVec<int> result;
  for (auto &TheVertex : vertices) {
    result.push_back(TheVertex.ntracks);
  }
  return result;
}

ROOT::VecOps::RVec<int> get_VertexRecoInd(FCCAnalysesVertex TheVertex) {
  return TheVertex.reco_ind;
}

ROOT::VecOps::RVec<int> get_VertexRecoParticlesInd(
    FCCAnalysesVertex TheVertex,
    const ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> &reco) {

  ROOT::VecOps::RVec<int> result;
  ROOT::VecOps::RVec<int> indices_tracks = TheVertex.reco_ind;
  for (std::size_t i = 0; i < indices_tracks.size(); i++) {
    const int tk_index = indices_tracks[i];
    for (std::size_t j = 0; j < reco.size(); j++) {
      auto &p = reco[j];
      if (p.tracks_begin == p.tracks_end)
        continue;
      if (tk_index >= 0 &&
          p.tracks_begin == static_cast<unsigned int>(tk_index)) {
        result.push_back(j);
        break;
      }
    }
  }
  return result;
}

TVectorD ParToACTS(TVectorD Par) {

  TVectorD pACTS(6); // Return vector
  //
  double fB = 2.;
  Double_t b = -0.29988 * fB / 2.;
  pACTS(0) = 1000 * Par(0);             // D from m to mm
  pACTS(1) = 1000 * Par(3);             // z0 from m to mm
  pACTS(2) = Par(1);                    // Phi0 is unchanged
  pACTS(3) = TMath::ATan2(1.0, Par(4)); // Theta in [0, pi] range
  pACTS(4) = Par(2) / (b * TMath::Sqrt(1 + Par(4) * Par(4))); // q/p in GeV
  pACTS(5) = 0.0; // Time: currently undefined
  //
  return pACTS;
}

// Covariance conversion to ACTS format
TMatrixDSym CovToACTS(TMatrixDSym Cov, TVectorD Par) {

  double fB = 2.;
  TMatrixDSym cACTS(6);
  cACTS.Zero();
  Double_t b = -0.29988 * fB / 2.;
  //
  // Fill derivative matrix
  TMatrixD A(5, 5);
  A.Zero();
  Double_t ct = Par(4);                             // cot(theta)
  Double_t C = Par(2);                              // half curvature
  A(0, 0) = 1000.;                                  // D-D	conversion to mm
  A(1, 2) = 1.0;                                    // phi0-phi0
  A(2, 4) = 1.0 / (TMath::Sqrt(1.0 + ct * ct) * b); // q/p-C
  A(3, 1) = 1000.;                                  // z0-z0 conversion to mm
  A(4, 3) = -1.0 / (1.0 + ct * ct);                 // theta - cot(theta)
  A(4, 4) = -C * ct / (b * pow(1.0 + ct * ct, 3.0 / 2.0)); // q/p-cot(theta)
  //
  TMatrixDSym Cv = Cov;
  TMatrixD At(5, 5);
  At.Transpose(A);
  Cv.Similarity(At);
  TMatrixDSub(cACTS, 0, 4, 0, 4) = Cv;
  cACTS(5, 5) =
      0.1; // Currently undefined: set to arbitrary value to avoid crashes
  //
  return cACTS;
}

////////////////////////////////////////////////////

// get all reconstructed vertices in a single vector
ROOT::VecOps::RVec<FCCAnalysesVertex>
get_all_vertices(FCCAnalysesVertex PV,
                 ROOT::VecOps::RVec<FCCAnalysesVertex> SV) {
  // Returns a vector of all vertices (PV and SVs)
  ROOT::VecOps::RVec<FCCAnalysesVertex> result;
  result.push_back(PV);
  for (auto &p : SV) {
    result.push_back(p);
  }
  return result;
}
//
ROOT::VecOps::RVec<FCCAnalysesVertex>
get_all_vertices(FCCAnalysesVertex PV,
                 ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> SV) {
  // Returns a vector of all vertices (PV and SVs)
  ROOT::VecOps::RVec<FCCAnalysesVertex> result;
  result.push_back(PV);
  for (auto i_SV : SV) {
    for (auto &p : i_SV) {
      result.push_back(p);
    }
  }
  return result;
}
//
// get all SVs in a single vector
ROOT::VecOps::RVec<FCCAnalysesVertex> get_all_SVs(
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices) {
  // Returns a vector of all SVs
  ROOT::VecOps::RVec<FCCAnalysesVertex> result;
  for (auto i_SV : vertices) {
    for (auto &p : i_SV) {
      result.push_back(p);
    }
  }
  return result;
}

// internal fns for SV finder

// invariant mass of a two track vertex
double get_invM_pairs(FCCAnalysesVertex vertex, double m1, double m2) {
  // CAUTION: m1 -> first track; m2 -> second track

  double result;

  ROOT::VecOps::RVec<TVector3> p_tracks =
      vertex.updated_track_momentum_at_vertex;

  TLorentzVector p4_vtx;
  double m[2] = {m1, m2};
  int nTr = p_tracks.size();
  if (nTr > 2)
    return -1; // not defined for more than two tracks

  for (int i = 0; i < nTr; i++) {
    TLorentzVector p4_tr;
    p4_tr.SetXYZM(p_tracks[i].X(), p_tracks[i].Y(), p_tracks[i].Z(), m[i]);
    p4_vtx += p4_tr;
  }

  result = p4_vtx.M();
  return result;
}

ROOT::VecOps::RVec<double>
get_invM_pairs(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices, double m1,
               double m2) {
  // CAUTION: m1 -> first track; m2 -> second track

  ROOT::VecOps::RVec<double> result;
  for (auto &vertex : vertices) {

    double result_i;
    ROOT::VecOps::RVec<TVector3> p_tracks =
        vertex.updated_track_momentum_at_vertex;

    TLorentzVector p4_vtx;
    double m[2] = {m1, m2};
    int nTr = p_tracks.size();
    if (nTr > 2) {
      result.push_back(-1); // not defined for more than two tracks
      continue;
    }

    for (int i = 0; i < nTr; i++) {
      TLorentzVector p4_tr;
      p4_tr.SetXYZM(p_tracks[i].X(), p_tracks[i].Y(), p_tracks[i].Z(), m[i]);
      p4_vtx += p4_tr;
    }

    result_i = p4_vtx.M();
    result.push_back(result_i);
  }
  return result;
}

// invariant mass of a vertex (assuming all tracks to be pions)
double get_invM(FCCAnalysesVertex vertex) {

  double result;

  ROOT::VecOps::RVec<TVector3> p_tracks =
      vertex.updated_track_momentum_at_vertex;

  TLorentzVector p4_vtx;
  const double m = Core::Constants::m_pi; // pion mass

  for (TVector3 p_tr : p_tracks) {
    TLorentzVector p4_tr;
    p4_tr.SetXYZM(p_tr.X(), p_tr.Y(), p_tr.Z(), m);
    p4_vtx += p4_tr;
  }

  result = p4_vtx.M();
  return result;
}

ROOT::VecOps::RVec<double>
get_invM(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices) {

  ROOT::VecOps::RVec<double> result;
  for (auto &vertex : vertices) {

    double result_i;
    ROOT::VecOps::RVec<TVector3> p_tracks =
        vertex.updated_track_momentum_at_vertex;

    TLorentzVector p4_vtx;
    const double m = Core::Constants::m_pi; // pion mass

    for (TVector3 p_tr : p_tracks) {
      TLorentzVector p4_tr;
      p4_tr.SetXYZM(p_tr.X(), p_tr.Y(), p_tr.Z(), m);
      p4_vtx += p4_tr;
    }

    result_i = p4_vtx.M();
    result.push_back(result_i);
  }
  return result;
}

// cos(angle) b/n V0 candidate's (or any vtx) momentum & PV to V0 displacement
// vector
double get_PV2V0angle(FCCAnalysesVertex V0, FCCAnalysesVertex PV) {
  double result;

  ROOT::VecOps::RVec<TVector3> p_tracks = V0.updated_track_momentum_at_vertex;

  TVector3 p_sum;
  for (TVector3 p_tr : p_tracks)
    p_sum += p_tr;

  edm4hep::Vector3f r_V0 = V0.vertex.position; // in mm
  edm4hep::Vector3f r_PV = PV.vertex.position; // in mm

  TVector3 r_V0_PV(r_V0[0] - r_PV[0], r_V0[1] - r_PV[1], r_V0[2] - r_PV[2]);

  double pDOTr = p_sum.Dot(r_V0_PV);
  double p_mag = p_sum.Mag();
  double r_mag = r_V0_PV.Mag();

  result = pDOTr / (p_mag * r_mag);
  return result;
}

// cos(angle) b/n track momentum sum & PV to vtx displacement vector
double get_PV2vtx_angle(ROOT::VecOps::RVec<edm4hep::TrackState> tracks,
                        FCCAnalysesVertex vtx, FCCAnalysesVertex PV) {
  double result;

  TVector3 p_sum;
  for (edm4hep::TrackState tr : tracks) {
    TVectorD ipar = get_trackParam(tr);
    TVector3 ip = ParToP(ipar);
    p_sum += ip;
  }

  edm4hep::Vector3f r_vtx = vtx.vertex.position; // in mm
  edm4hep::Vector3f r_PV = PV.vertex.position;   // in mm

  TVector3 r_vtx_PV(r_vtx[0] - r_PV[0], r_vtx[1] - r_PV[1], r_vtx[2] - r_PV[2]);

  double pDOTr = p_sum.Dot(r_vtx_PV);
  double p_mag = p_sum.Mag();
  double r_mag = r_vtx_PV.Mag();

  result = pDOTr / (p_mag * r_mag);
  return result;
}

// get track's energy assuming it to be a pion
double get_trackE(edm4hep::TrackState track) {

  double result;

  const double m_pi = Core::Constants::m_pi;

  TVectorD par = get_trackParam(track);
  TVector3 p = ParToP(par);
  TLorentzVector p4;
  p4.SetXYZM(p[0], p[1], p[2], m_pi);

  result = p4.E();
  return result;
}

////////////////////////////////////////////////

// no of reconstructed V0s
int get_n_SV(FCCAnalysesV0 SV) {
  int result = SV.vtx.size();
  return result;
}

// vector of position of all reconstructed V0 (in mm)
ROOT::VecOps::RVec<TVector3> get_position_SV(FCCAnalysesV0 SV) {
  ROOT::VecOps::RVec<TVector3> result;
  for (FCCAnalysesVertex ivtx : SV.vtx) {
    TVector3 xyz(ivtx.vertex.position[0], ivtx.vertex.position[1],
                 ivtx.vertex.position[2]);
    result.push_back(xyz);
  }
  return result;
}

// vector of PDG IDs of all reconstructed V0
ROOT::VecOps::RVec<int> get_pdg_V0(FCCAnalysesV0 V0) {
  ROOT::VecOps::RVec<int> result = V0.pdgAbs;
  return result;
}

// vector of invariant masses of all reconstructed V0
ROOT::VecOps::RVec<double> get_invM_V0(FCCAnalysesV0 V0) {
  ROOT::VecOps::RVec<double> result = V0.invM;
  return result;
}

//
// vector of momenta of all reconstructed V0
ROOT::VecOps::RVec<TVector3> get_p_SV(FCCAnalysesV0 SV) {
  ROOT::VecOps::RVec<TVector3> result;

  for (FCCAnalysesVertex ivtx : SV.vtx) {
    ROOT::VecOps::RVec<TVector3> p_tracks =
        ivtx.updated_track_momentum_at_vertex;

    TVector3 p_sum;
    for (TVector3 p_tr : p_tracks)
      p_sum += p_tr;

    result.push_back(p_sum);
  }
  return result;
}

// vector of chi2 of all reconstructed V0s
ROOT::VecOps::RVec<double> get_chi2_SV(FCCAnalysesV0 SV) {
  ROOT::VecOps::RVec<double> result;

  for (FCCAnalysesVertex ivtx : SV.vtx) {
    int nDOF = 2 * ivtx.ntracks - 3;
    result.push_back(nDOF * ivtx.vertex.chi2);
  }
  return result;
}

// passing a vector of FCCAnalysesVertex instead of new structs

// no of reconstructed SVs
int get_n_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices) {
  int result = vertices.size();
  return result;
}

// vector of momenta of all reconstructed vertices (SV.vtx or V0.vtx)
ROOT::VecOps::RVec<TVector3>
get_p_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices) {
  ROOT::VecOps::RVec<TVector3> result;

  for (auto &ivtx : vertices) {
    ROOT::VecOps::RVec<TVector3> p_tracks =
        ivtx.updated_track_momentum_at_vertex;

    TVector3 p_sum;
    for (TVector3 p_tr : p_tracks)
      p_sum += p_tr;

    result.push_back(p_sum);
  }
  return result;
}

// vector of position of all reconstructed SV (in mm)
ROOT::VecOps::RVec<TVector3>
get_position_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices) {
  ROOT::VecOps::RVec<TVector3> result;
  for (FCCAnalysesVertex ivtx : vertices) {
    TVector3 xyz(ivtx.vertex.position[0], ivtx.vertex.position[1],
                 ivtx.vertex.position[2]);
    result.push_back(xyz);
  }
  return result;
}

// vector of momentum magnitude of all reconstructed vertices (SV.vtx or V0.vtx)
ROOT::VecOps::RVec<double>
get_pMag_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices) {
  ROOT::VecOps::RVec<double> result;

  for (auto &ivtx : vertices) {
    ROOT::VecOps::RVec<TVector3> p_tracks =
        ivtx.updated_track_momentum_at_vertex;

    TVector3 p_sum;
    for (TVector3 p_tr : p_tracks)
      p_sum += p_tr;

    result.push_back(p_sum.Mag());
  }
  return result;
}

// vector of chi2 of all reconstructed vertices (SV.vtx or V0.vtx)
ROOT::VecOps::RVec<double>
get_chi2_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices) {
  ROOT::VecOps::RVec<double> result;

  for (auto &ivtx : vertices) {
    int nDOF = 2 * ivtx.ntracks - 3;
    result.push_back(nDOF * ivtx.vertex.chi2);
  }
  return result;
}

// vector of chi2 (normalised) of all reconstructed vertices (SV.vtx or V0.vtx)
ROOT::VecOps::RVec<double>
get_norm_chi2_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices) {
  ROOT::VecOps::RVec<double> result;

  for (auto &ivtx : vertices)
    result.push_back(ivtx.vertex.chi2);
  return result;
}

// vector of nDOF of all reconstructed vertices (SV.vtx or V0.vtx)
ROOT::VecOps::RVec<int>
get_nDOF_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices) {
  ROOT::VecOps::RVec<int> result;

  for (auto &ivtx : vertices)
    result.push_back(2 * ivtx.ntracks - 3);
  return result;
}

// vector of polar angle (theta) of all reconstructed vertices (SV.vtx or
// V0.vtx)
ROOT::VecOps::RVec<double>
get_theta_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices) {
  ROOT::VecOps::RVec<double> result;

  for (auto &ivtx : vertices) {
    TVector3 xyz(ivtx.vertex.position[0], ivtx.vertex.position[1],
                 ivtx.vertex.position[2]);
    result.push_back(xyz.Theta());
  }
  return result;
}

// vector of azimuth angle (phi) of all reconstructed vertices (SV.vtx or
// V0.vtx)
ROOT::VecOps::RVec<double>
get_phi_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices) {
  ROOT::VecOps::RVec<double> result;

  for (auto &ivtx : vertices) {
    TVector3 xyz(ivtx.vertex.position[0], ivtx.vertex.position[1],
                 ivtx.vertex.position[2]);
    result.push_back(xyz.Phi());
  }
  return result;
}

// vector of (cos of) angles b/n vtx momenta & PV to vtx displacement vectors
ROOT::VecOps::RVec<double>
get_pointingangle_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices,
                     FCCAnalysesVertex PV) {
  ROOT::VecOps::RVec<double> result;

  for (auto &ivtx : vertices) {
    double iresult = 0.;

    ROOT::VecOps::RVec<TVector3> p_tracks =
        ivtx.updated_track_momentum_at_vertex;
    TVector3 p_sum;
    for (TVector3 p_tr : p_tracks)
      p_sum += p_tr;

    edm4hep::Vector3f r_vtx = ivtx.vertex.position; // in mm
    edm4hep::Vector3f r_PV = PV.vertex.position;    // in mm

    TVector3 r_vtx_PV(r_vtx[0] - r_PV[0], r_vtx[1] - r_PV[1],
                      r_vtx[2] - r_PV[2]);

    double pDOTr = p_sum.Dot(r_vtx_PV);
    double p_mag = p_sum.Mag();
    double r_mag = r_vtx_PV.Mag();

    iresult = pDOTr / (p_mag * r_mag);
    result.push_back(iresult);
  }
  return result;
}

// vector of distances of all reconstructed SV from PV (in mm in xy plane)
ROOT::VecOps::RVec<double>
get_dxy_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices,
           FCCAnalysesVertex PV) {
  ROOT::VecOps::RVec<double> result;
  TVector3 x_PV(PV.vertex.position[0], PV.vertex.position[1],
                PV.vertex.position[2]);
  for (auto &ivtx : vertices) {
    TVector3 x_vtx(ivtx.vertex.position[0], ivtx.vertex.position[1],
                   ivtx.vertex.position[2]);
    TVector3 x_vtx_PV = x_vtx - x_PV;

    result.push_back(x_vtx_PV.Perp());
  }
  return result;
}

// vector of distances of all reconstructed SV from PV (in mm in 3D)
ROOT::VecOps::RVec<double>
get_d3d_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices,
           FCCAnalysesVertex PV) {
  ROOT::VecOps::RVec<double> result;
  TVector3 x_PV(PV.vertex.position[0], PV.vertex.position[1],
                PV.vertex.position[2]);
  for (auto &ivtx : vertices) {
    TVector3 x_vtx(ivtx.vertex.position[0], ivtx.vertex.position[1],
                   ivtx.vertex.position[2]);
    TVector3 x_vtx_PV = x_vtx - x_PV;

    result.push_back(x_vtx_PV.Mag());
  }
  return result;
}

// vector of distances of all reconstructed SV from given TVector3d (in mm in
// 3D)
ROOT::VecOps::RVec<double>
get_d3d_SV_obj(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices,
               TVector3 object) {
  ROOT::VecOps::RVec<double> result;
  for (auto &ivtx : vertices) {
    TVector3 x_vtx(ivtx.vertex.position[0], ivtx.vertex.position[1],
                   ivtx.vertex.position[2]);
    x_vtx = x_vtx - object;

    result.push_back(x_vtx.Mag());
  }
  return result;
}

// vector of distances of all reconstructed SV from given edm4hep::Vector3d (in
// mm in 3D)
ROOT::VecOps::RVec<double>
get_d3d_SV_obj(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices,
               edm4hep::Vector3d object) {
  ROOT::VecOps::RVec<double> result;
  for (auto &ivtx : vertices) {
    double dx = ivtx.vertex.position[0] - object.x;
    double dy = ivtx.vertex.position[1] - object.y;
    double dz = ivtx.vertex.position[2] - object.z;

    TVector3 d3d(dx, dy, dz);

    result.push_back(d3d.Mag());
  }
  return result;
}

// vector of decay position distances of all reconstructed SV from given
// TVector3d (in mm in 3D)
ROOT::VecOps::RVec<double>
get_dR_SV_obj(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices, TVector3 object) {
  ROOT::VecOps::RVec<double> result;
  for (auto &ivtx : vertices) {
    TVector3 x_vtx(ivtx.vertex.position[0], ivtx.vertex.position[1],
                   ivtx.vertex.position[2]);
    result.push_back(1e3 * TMath::Sqrt(pow(ivtx.vertex.position[0], 2) +
                                       pow(ivtx.vertex.position[1], 2) +
                                       pow(ivtx.vertex.position[2], 2)) -
                     1e3 * TMath::Sqrt(pow(object.x(), 2) + pow(object.y(), 2) +
                                       pow(object.z(), 2)));
  }
  return result;
}

// vector of decay position distances of all reconstructed SV from given
// edm4hep::Vector3d (in mm in 3D)
ROOT::VecOps::RVec<double>
get_dR_SV_obj(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices,
              edm4hep::Vector3d object) {
  ROOT::VecOps::RVec<double> result;
  for (auto &ivtx : vertices) {
    result.push_back(1e3 * TMath::Sqrt(pow(ivtx.vertex.position[0], 2) +
                                       pow(ivtx.vertex.position[1], 2) +
                                       pow(ivtx.vertex.position[2], 2)) -
                     1e3 * TMath::Sqrt(pow(object.x, 2) + pow(object.y, 2) +
                                       pow(object.z, 2)));
  }
  return result;
}

// nSV_jet needs one entry per jet, summing to the number of vertices;
// otherwise print a warning (on stderr) and return false
static bool check_nSV_jet(const char *caller,
                          const ROOT::VecOps::RVec<FCCAnalysesVertex> &vertices,
                          const ROOT::VecOps::RVec<int> &nSV_jet,
                          const ROOT::VecOps::RVec<fastjet::PseudoJet> &jets) {
  const int nSV_sum = ROOT::VecOps::Sum(nSV_jet);
  if (nSV_jet.size() == jets.size() &&
      nSV_sum == static_cast<int>(vertices.size()))
    return true;
  std::cerr << "Vertexing::" << caller
            << ": inconsistent inputs, returning an empty vector -- nSV_jet: "
            << nSV_jet.size() << " entries summing to " << nSV_sum
            << ", jets: " << jets.size() << ", vertices: " << vertices.size()
            << std::endl;
  return false;
}

// vector of polar angle (theta) of all reconstructed vertices wrt jet axis
// (SV.vtx or V0.vtx)
ROOT::VecOps::RVec<double>
get_relTheta_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices,
                ROOT::VecOps::RVec<int> nSV_jet,
                ROOT::VecOps::RVec<fastjet::PseudoJet> jets) {
  ROOT::VecOps::RVec<double> result;

  // no vertices (e.g. no jets) is consistent: return quietly
  if (!check_nSV_jet("get_relTheta_SV", vertices, nSV_jet, jets) ||
      vertices.empty())
    return result;

  std::size_t j = 0;
  std::size_t nSV = static_cast<std::size_t>(nSV_jet[0]);
  for (std::size_t i = 0; i < vertices.size(); i++) {
    auto &ivtx = vertices[i];
    TVector3 xyz(ivtx.vertex.position[0], ivtx.vertex.position[1],
                 ivtx.vertex.position[2]);

    while (i >= nSV) {
      j++;
      nSV += static_cast<std::size_t>(nSV_jet[j]);
    }
    auto &ijet = jets[j];
    double jetTheta = ijet.theta();

    result.push_back(xyz.Theta() - jetTheta);
  }
  return result;
}

// vector of azimuthal angle (phi) of all reconstructed vertices wrt jet axis
// (SV.vtx or V0.vtx)
ROOT::VecOps::RVec<double>
get_relPhi_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices,
              ROOT::VecOps::RVec<int> nSV_jet,
              ROOT::VecOps::RVec<fastjet::PseudoJet> jets) {
  ROOT::VecOps::RVec<double> result;

  // no vertices (e.g. no jets) is consistent: return quietly
  if (!check_nSV_jet("get_relPhi_SV", vertices, nSV_jet, jets) ||
      vertices.empty())
    return result;

  std::size_t j = 0;
  std::size_t nSV = static_cast<std::size_t>(nSV_jet[0]);
  for (std::size_t i = 0; i < vertices.size(); i++) {
    auto &ivtx = vertices[i];
    TVector3 xyz(ivtx.vertex.position[0], ivtx.vertex.position[1],
                 ivtx.vertex.position[2]);

    while (i >= nSV) {
      j++;
      nSV += static_cast<std::size_t>(nSV_jet[j]);
    }
    auto &ijet = jets[j];
    TVector3 jetP(ijet.px(), ijet.py(), ijet.pz());

    result.push_back(xyz.DeltaPhi(jetP));
  }
  return result;
}

// For get_SV_jets outputs

// no of reconstructed SVs
int get_n_SV(
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices) {
  int result = 0;
  if (vertices.size() != 0) {
    for (auto SV_jets : vertices)
      result += SV_jets.size();
  }
  return result;
}

// Return the number of reconstructed SVs
ROOT::VecOps::RVec<int> get_n_SV_jets(
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices) {
  ROOT::VecOps::RVec<int> result;
  if (vertices.size() != 0) {
    for (auto SV_jets : vertices)
      result.push_back(SV_jets.size());
  }
  return result;
}

//
// separate V0s by jets
ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>>
get_svInJets(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices,
             ROOT::VecOps::RVec<int> nSV_jet) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> result;
  ROOT::VecOps::RVec<FCCAnalysesVertex> i_result;

  int index = 0;
  for (unsigned int i : nSV_jet) {
    for (unsigned int j = 0; j < i; j++) {
      i_result.push_back(vertices[j + index]);
    }

    result.push_back(i_result);
    i_result.clear();
    index += i;
  }
  return result;
}

// separate tracks by jet
std::vector<std::vector<edm4hep::TrackState>> get_tracksInJets(
    ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recoparticles,
    ROOT::VecOps::RVec<edm4hep::TrackState> thetracks,
    ROOT::VecOps::RVec<fastjet::PseudoJet> jets,
    std::vector<std::vector<int>> jet_consti) {
  std::vector<std::vector<edm4hep::TrackState>> result;
  std::vector<edm4hep::TrackState> iJet_tracks;

  int nJet = jets.size();
  //
  for (int j = 0; j < nJet; j++) {

    std::vector<int> i_jetconsti = jet_consti[j];

    for (unsigned int ip : i_jetconsti) {
      auto &p = recoparticles[ip];
      if (p.tracks_begin < thetracks.size())
        iJet_tracks.push_back(thetracks.at(p.tracks_begin));
    }

    result.push_back(iJet_tracks);
    iJet_tracks.clear();
  }
  return result;
}

// vector of polar angle (theta) of reconstructed vertices of a jet wrt that jet
// axis [only for vertices from 1 jet]
ROOT::VecOps::RVec<double>
get_relTheta_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices,
                fastjet::PseudoJet jet) {
  ROOT::VecOps::RVec<double> result;

  for (auto &ivtx : vertices) {
    TVector3 xyz(ivtx.vertex.position[0], ivtx.vertex.position[1],
                 ivtx.vertex.position[2]);
    //
    result.push_back(xyz.Theta() - jet.theta());
  }
  //
  return result;
}

// vector of azimuthal angle (phi) of all reconstructed vertices wrt jet axis
// [only for vertices from 1 jet]
ROOT::VecOps::RVec<double>
get_relPhi_SV(ROOT::VecOps::RVec<FCCAnalysesVertex> vertices,
              fastjet::PseudoJet jet) {
  ROOT::VecOps::RVec<double> result;

  for (auto &ivtx : vertices) {
    TVector3 xyz(ivtx.vertex.position[0], ivtx.vertex.position[1],
                 ivtx.vertex.position[2]);
    TVector3 jetP(jet.px(), jet.py(), jet.pz());
    //
    result.push_back(xyz.DeltaPhi(jetP));
  }
  //
  return result;
}

/////// vec of vec functions (for get_SV_jets) /////////

// SV invariant mass
ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>>
get_invM(ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices) {

  ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> result;
  ROOT::VecOps::RVec<double> i_result;

  for (unsigned int i = 0; i < vertices.size(); i++) {
    ROOT::VecOps::RVec<FCCAnalysesVertex> i_vertices = vertices.at(i);

    for (auto &vertex : i_vertices) {
      ROOT::VecOps::RVec<TVector3> p_tracks =
          vertex.updated_track_momentum_at_vertex;
      //
      TLorentzVector p4_vtx;
      const double m = Core::Constants::m_pi; // pion mass
      //
      for (TVector3 p_tr : p_tracks) {
        TLorentzVector p4_tr;
        p4_tr.SetXYZM(p_tr.X(), p_tr.Y(), p_tr.Z(), m);
        p4_vtx += p4_tr;
      }
      i_result.push_back(p4_vtx.M());
    }
    result.push_back(i_result);
    i_result.clear();
  }
  return result;
}

// SV momentum
ROOT::VecOps::RVec<ROOT::VecOps::RVec<TVector3>>
get_p_SV(ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<TVector3>> result;
  ROOT::VecOps::RVec<TVector3> i_result;

  for (unsigned int i = 0; i < vertices.size(); i++) {
    ROOT::VecOps::RVec<FCCAnalysesVertex> i_vertices = vertices.at(i);
    //
    for (auto &ivtx : i_vertices) {
      ROOT::VecOps::RVec<TVector3> p_tracks =
          ivtx.updated_track_momentum_at_vertex;

      TVector3 p_sum;
      for (TVector3 p_tr : p_tracks)
        p_sum += p_tr;

      i_result.push_back(p_sum);
    }
    result.push_back(i_result);
    i_result.clear();
  }
  return result;
}

// SV momentum magnitude
ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> get_pMag_SV(
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> result;
  ROOT::VecOps::RVec<double> i_result;

  for (unsigned int i = 0; i < vertices.size(); i++) {
    ROOT::VecOps::RVec<FCCAnalysesVertex> i_vertices = vertices.at(i);
    //
    for (auto &ivtx : i_vertices) {
      ROOT::VecOps::RVec<TVector3> p_tracks =
          ivtx.updated_track_momentum_at_vertex;

      TVector3 p_sum;
      for (TVector3 p_tr : p_tracks)
        p_sum += p_tr;

      i_result.push_back(p_sum.Mag());
    }
    result.push_back(i_result);
    i_result.clear();
  }
  return result;
}

// SV daughters multiplicity
ROOT::VecOps::RVec<ROOT::VecOps::RVec<int>> get_VertexNtrk(
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<int>> result;
  ROOT::VecOps::RVec<int> i_result;
  for (unsigned int i = 0; i < vertices.size(); i++) {
    ROOT::VecOps::RVec<FCCAnalysesVertex> i_vertices = vertices.at(i);
    //
    for (auto &TheVertex : i_vertices) {
      i_result.push_back(TheVertex.ntracks);
    }
    result.push_back(i_result);
    i_result.clear();
  }
  return result;
}

// SV chi2
ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> get_chi2_SV(
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> result;
  ROOT::VecOps::RVec<double> i_result;

  for (unsigned int i = 0; i < vertices.size(); i++) {
    ROOT::VecOps::RVec<FCCAnalysesVertex> i_vertices = vertices.at(i);
    //
    for (auto &ivtx : i_vertices) {
      int nDOF = 2 * ivtx.ntracks - 3;
      i_result.push_back(nDOF * ivtx.vertex.chi2);
    }
    result.push_back(i_result);
    i_result.clear();
  }
  return result;
}

// SV normalised chi2
ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> get_norm_chi2_SV(
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> result;
  ROOT::VecOps::RVec<double> i_result;

  for (unsigned int i = 0; i < vertices.size(); i++) {
    ROOT::VecOps::RVec<FCCAnalysesVertex> i_vertices = vertices.at(i);
    //
    for (auto &ivtx : i_vertices)
      i_result.push_back(ivtx.vertex.chi2);
    result.push_back(i_result);
    i_result.clear();
  }
  return result;
}

// SV no of DOF
ROOT::VecOps::RVec<ROOT::VecOps::RVec<int>> get_nDOF_SV(
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<int>> result;
  ROOT::VecOps::RVec<int> i_result;

  for (unsigned int i = 0; i < vertices.size(); i++) {
    ROOT::VecOps::RVec<FCCAnalysesVertex> i_vertices = vertices.at(i);
    //
    for (auto &ivtx : i_vertices)
      i_result.push_back(2 * ivtx.ntracks - 3);
    result.push_back(i_result);
    i_result.clear();
  }
  return result;
}

// SV theta
ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> get_theta_SV(
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> result;
  ROOT::VecOps::RVec<double> i_result;

  for (unsigned int i = 0; i < vertices.size(); i++) {
    ROOT::VecOps::RVec<FCCAnalysesVertex> i_vertices = vertices.at(i);

    for (auto &ivtx : i_vertices) {
      TVector3 xyz(ivtx.vertex.position[0], ivtx.vertex.position[1],
                   ivtx.vertex.position[2]);
      i_result.push_back(xyz.Theta());
    }
    result.push_back(i_result);
    i_result.clear();
  }
  return result;
}

// SV phi
ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>>
get_phi_SV(ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> result;
  ROOT::VecOps::RVec<double> i_result;

  for (unsigned int i = 0; i < vertices.size(); i++) {
    ROOT::VecOps::RVec<FCCAnalysesVertex> i_vertices = vertices.at(i);

    for (auto &ivtx : i_vertices) {
      TVector3 xyz(ivtx.vertex.position[0], ivtx.vertex.position[1],
                   ivtx.vertex.position[2]);
      i_result.push_back(xyz.Phi());
    }
    result.push_back(i_result);
    i_result.clear();
  }
  return result;
}

// SV relative theta
ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> get_relTheta_SV(
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices,
    ROOT::VecOps::RVec<fastjet::PseudoJet> jets) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> result;
  ROOT::VecOps::RVec<double> i_result;

  for (unsigned int i = 0; i < jets.size(); i++) {
    ROOT::VecOps::RVec<FCCAnalysesVertex> i_vertices = vertices.at(i);
    fastjet::PseudoJet i_jet = jets.at(i);
    for (auto &ivtx : i_vertices) {
      TVector3 xyz(ivtx.vertex.position[0], ivtx.vertex.position[1],
                   ivtx.vertex.position[2]);
      //
      i_result.push_back(xyz.Theta() - i_jet.theta());
    }
    result.push_back(i_result);
    i_result.clear();
  }
  //
  return result;
}

// SV relative phi
ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> get_relPhi_SV(
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices,
    ROOT::VecOps::RVec<fastjet::PseudoJet> jets) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> result;
  ROOT::VecOps::RVec<double> i_result;

  for (unsigned int i = 0; i < jets.size(); i++) {
    ROOT::VecOps::RVec<FCCAnalysesVertex> i_vertices = vertices.at(i);
    fastjet::PseudoJet i_jet = jets.at(i);
    for (auto &ivtx : i_vertices) {
      TVector3 xyz(ivtx.vertex.position[0], ivtx.vertex.position[1],
                   ivtx.vertex.position[2]);
      TVector3 jetP(i_jet.px(), i_jet.py(), i_jet.pz());
      //
      i_result.push_back(xyz.DeltaPhi(jetP));
    }
    result.push_back(i_result);
    i_result.clear();
  }
  //
  return result;
}

// SV pointing angle wrt PV
ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> get_pointingangle_SV(
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices,
    FCCAnalysesVertex PV) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> result;
  ROOT::VecOps::RVec<double> i_result;

  edm4hep::Vector3f r_PV = PV.vertex.position; // in mm

  for (unsigned int i = 0; i < vertices.size(); i++) {
    ROOT::VecOps::RVec<FCCAnalysesVertex> i_vertices = vertices.at(i);
    for (auto &ivtx : i_vertices) {
      double pointangle = 0.;

      ROOT::VecOps::RVec<TVector3> p_tracks =
          ivtx.updated_track_momentum_at_vertex;
      TVector3 p_sum;
      for (TVector3 p_tr : p_tracks)
        p_sum += p_tr;

      edm4hep::Vector3f r_vtx = ivtx.vertex.position; // in mm

      TVector3 r_vtx_PV(r_vtx[0] - r_PV[0], r_vtx[1] - r_PV[1],
                        r_vtx[2] - r_PV[2]);

      double pDOTr = p_sum.Dot(r_vtx_PV);
      double p_mag = p_sum.Mag();
      double r_mag = r_vtx_PV.Mag();

      pointangle = pDOTr / (p_mag * r_mag);
      i_result.push_back(pointangle);
    }
    result.push_back(i_result);
    i_result.clear();
  }
  return result;
}

// SV distance from PV in xy
ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>>
get_dxy_SV(ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices,
           FCCAnalysesVertex PV) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> result;
  ROOT::VecOps::RVec<double> i_result;
  TVector3 x_PV(PV.vertex.position[0], PV.vertex.position[1],
                PV.vertex.position[2]);

  for (unsigned int i = 0; i < vertices.size(); i++) {
    ROOT::VecOps::RVec<FCCAnalysesVertex> i_vertices = vertices.at(i);
    //
    for (auto &ivtx : i_vertices) {
      TVector3 x_vtx(ivtx.vertex.position[0], ivtx.vertex.position[1],
                     ivtx.vertex.position[2]);
      TVector3 x_vtx_PV = x_vtx - x_PV;

      i_result.push_back(x_vtx_PV.Perp());
    }
    result.push_back(i_result);
    i_result.clear();
  }
  return result;
}

// SV distance from PV in 3D
ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>>
get_d3d_SV(ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices,
           FCCAnalysesVertex PV) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> result;
  ROOT::VecOps::RVec<double> i_result;
  TVector3 x_PV(PV.vertex.position[0], PV.vertex.position[1],
                PV.vertex.position[2]);

  for (unsigned int i = 0; i < vertices.size(); i++) {
    ROOT::VecOps::RVec<FCCAnalysesVertex> i_vertices = vertices.at(i);
    //
    for (auto &ivtx : i_vertices) {
      TVector3 x_vtx(ivtx.vertex.position[0], ivtx.vertex.position[1],
                     ivtx.vertex.position[2]);
      TVector3 x_vtx_PV = x_vtx - x_PV;

      i_result.push_back(x_vtx_PV.Mag());
    }
    result.push_back(i_result);
    i_result.clear();
  }
  return result;
}

// SV position in 3D
ROOT::VecOps::RVec<ROOT::VecOps::RVec<TVector3>> get_position_SV(
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<FCCAnalysesVertex>> vertices) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<TVector3>> result;

  for (unsigned int i = 0; i < vertices.size(); i++) {
    ROOT::VecOps::RVec<TVector3> i_result;
    ROOT::VecOps::RVec<FCCAnalysesVertex> i_vertices = vertices.at(i);
    //
    for (auto &ivtx : i_vertices) {
      TVector3 xyz(ivtx.vertex.position[0], ivtx.vertex.position[1],
                   ivtx.vertex.position[2]);
      i_result.push_back(xyz);
    }
    result.push_back(i_result);
    i_result.clear();
  }
  return result;
}

// V0 pdg
ROOT::VecOps::RVec<ROOT::VecOps::RVec<int>>
get_pdg_V0(ROOT::VecOps::RVec<int> pdg, ROOT::VecOps::RVec<int> nSV_jet) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<int>> result;
  ROOT::VecOps::RVec<int> i_result;

  int index = 0;
  for (unsigned int i : nSV_jet) {
    for (unsigned int j = 0; j < i; j++) {
      i_result.push_back(pdg[j + index]);
    }

    result.push_back(i_result);
    i_result.clear();
    index += i;
  }
  return result;
}

// V0 invariant mass
ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>>
get_invM_V0(ROOT::VecOps::RVec<double> invM, ROOT::VecOps::RVec<int> nSV_jet) {
  ROOT::VecOps::RVec<ROOT::VecOps::RVec<double>> result;
  ROOT::VecOps::RVec<double> i_result;

  int index = 0;
  for (unsigned int i : nSV_jet) {
    for (unsigned int j = 0; j < i; j++) {
      i_result.push_back(invM[j + index]);
    }

    result.push_back(i_result);
    i_result.clear();
    index += i;
  }
  return result;
}

} // namespace Vertexing

} // namespace FCCAnalyses

namespace FCCAnalyses::Vertexing {

float get_dPV2DV_min(ROOT::VecOps::RVec<float> in){
  float result = 9999999.;
  for (auto &p:in){
    if (p<result && p>0)result=p;
  }
  return result;
}

float get_dPV2DV_max(ROOT::VecOps::RVec<float> in){
  float result = -99999;
  for (auto &p:in){
    if (p>result)result=p;
  }
  return result;
}

float get_dPV2DV_ave(ROOT::VecOps::RVec<float> in){
  float result=0.;
  for (auto &p:in){
    result+=p;
  }
  if (in.size()-1>0)result=result/(in.size()-1);
  return result;
}

namespace {
bool isPrimaryVtx(const edm4hep::VertexData& vertex) {
#if EDM4HEP_BUILD_VERSION <= EDM4HEP_VERSION(0, 10, 5)
  return vertex.primary == 1;
#else
  return edm4hep::utils::checkBit(vertex.type,
                                  edm4hep::Vertex::BITPrimaryVertex);
#endif
}

} // namespace

int get_PV_ntracks(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
  int result=0;
  for (auto &p:vertex){
    if (isPrimaryVtx(p.vertex)) {
      result=p.ntracks;
      break;
    }
  }
  return result;
}

int hasPV(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
  int result=0;
  for (auto &p:vertex){
    if (isPrimaryVtx(p.vertex)) {
      result=1;
      break;
    }
  }
  return result;
}

ROOT::VecOps::RVec<float> get_Vertex_mass(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
						   ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> reco){

  ROOT::VecOps::RVec<float> result;
  for (auto &p:vertex){
    ROOT::VecOps::RVec<int> reco_ind = p.reco_ind;
    float mass = Core::ReconstructedParticle::build_invmass(reco, reco_ind);
    result.push_back(mass);
  }
  return result;
}

ROOT::VecOps::RVec<float> get_Vertex_x(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
    ROOT::VecOps::RVec<float> result;
  for (auto &p:vertex)
    result.push_back(p.vertex.position.x);
  return result;
}

ROOT::VecOps::RVec<float> get_Vertex_y(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
    ROOT::VecOps::RVec<float> result;
  for (auto &p:vertex)
    result.push_back(p.vertex.position.y);
  return result;
}

ROOT::VecOps::RVec<float> get_Vertex_z(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
  ROOT::VecOps::RVec<float> result;
  for (auto &p:vertex)
    result.push_back(p.vertex.position.z);
  return result;
}

ROOT::VecOps::RVec<float> get_Vertex_xErr(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
    ROOT::VecOps::RVec<float> result;
  for (auto &p:vertex)
    result.push_back(sqrt(p.vertex.covMatrix[0]));
  return result;
}

ROOT::VecOps::RVec<float> get_Vertex_yErr(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
    ROOT::VecOps::RVec<float> result;
  for (auto &p:vertex)
    result.push_back(sqrt(p.vertex.covMatrix[2]));
  return result;
}

ROOT::VecOps::RVec<float> get_Vertex_zErr(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
    ROOT::VecOps::RVec<float> result;
  for (auto &p:vertex)
    result.push_back(sqrt(p.vertex.covMatrix[5]));
  return result;
}

ROOT::VecOps::RVec<float> get_Vertex_chi2(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
  ROOT::VecOps::RVec<float> result;
  for (auto &p:vertex)
    result.push_back(p.vertex.chi2);
  return result;
}

ROOT::VecOps::RVec<int> get_Vertex_isPV(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
  ROOT::VecOps::RVec<int> result;
  for (auto &p:vertex)
    result.push_back(isPrimaryVtx(p.vertex));
  return result;
}

ROOT::VecOps::RVec<int> get_Vertex_ntracks(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
  ROOT::VecOps::RVec<int> result;
  for (auto &p:vertex)
    result.push_back(p.ntracks);
  return result;
}

ROOT::VecOps::RVec<float> get_Vertex_d2PV(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
						   int comp){
  ROOT::VecOps::RVec<float> result;
  Vertexing::FCCAnalysesVertex PV;
  for (auto &p:vertex)
    if (isPrimaryVtx(p.vertex)) PV=p;

  for (auto &p:vertex){
    if (isPrimaryVtx(p.vertex)) result.push_back(0);
    else result.push_back(get_distanceVertex(PV.vertex,p.vertex, comp));
  }
  return result;
}

ROOT::VecOps::RVec<float> get_Vertex_d2PVError(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							int comp){
  ROOT::VecOps::RVec<float> result;
  Vertexing::FCCAnalysesVertex PV;
  for (auto &p:vertex)
    if (isPrimaryVtx(p.vertex)) PV=p;

  for (auto &p:vertex){
    if (isPrimaryVtx(p.vertex)) result.push_back(0);
    else result.push_back(get_distanceErrorVertex(PV.vertex,p.vertex, comp));
  }
  return result;
}

ROOT::VecOps::RVec<float> get_Vertex_d2MC(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
						   ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> mcver,
						   ROOT::VecOps::RVec<int> mcind,
						   int comp){
  ROOT::VecOps::RVec<float> result;

  for (size_t i = 0; i < vertex.size(); ++i){
    edm4hep::Vector3f recov = vertex.at(i).vertex.position;
    TVector3 mcv = mcver.at(mcind.at(i)).vertex;
    result.push_back(get_distance(recov, mcv, comp));
  }

  return result;
}

ROOT::VecOps::RVec<int> get_Vertex_indMC(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
  ROOT::VecOps::RVec<int> result;
  for (size_t i = 0; i < vertex.size(); ++i)
    result.push_back(vertex.at(i).mc_ind);
  return result;
}

ROOT::VecOps::RVec<int> get_Vertex_indMC(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
						  ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> mcver){

  ROOT::VecOps::RVec<int> result;
  for (auto &p:vertex){
    float distance = 99999999999.;
    int index=-1;
    for (size_t i = 0; i < mcver.size(); ++i){
      float distance2 = sqrt( pow(p.vertex.position.x - mcver.at(i).vertex[0] ,2) +
			      pow(p.vertex.position.y - mcver.at(i).vertex[1] ,2) +
			      pow(p.vertex.position.z - mcver.at(i).vertex[2] ,2) );

      if (distance2<distance){distance=distance2; index=i;}
    }
    if (index>-1)result.push_back(index);
    else {
      std::cout <<"problem index get_Vertex_indMC " << index << "  distance " << distance <<std::endl;
      std::cout <<"reco vtx chi2 " << p.vertex.chi2 << " ntrk " << p.ntracks << "x,y,z="<<p.vertex.position.x<<", "<<p.vertex.position.y<<", "<<p.vertex.position.z<<std::endl;
      for (size_t i = 0; i < mcver.size(); ++i)
	std::cout <<"  mc vtx i=" << i << " ntrk " << mcver.at(i).mc_ind.size() << "x,y,z="<<mcver.at(i).vertex[0]<<", "<<mcver.at(i).vertex[1]<<", "<<mcver.at(i).vertex[2]<<std::endl;

    }
  }
  return result;

}

ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex>
get_VertexObject(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> mcver,
                 ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> reco,
                 ROOT::VecOps::RVec<edm4hep::TrackState> tracks,
                 ROOT::VecOps::RVec<int> recin, ROOT::VecOps::RVec<int> mcin,
                 bool ComputeMomentaAtVertex) {

  ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> result;

  ROOT::VecOps::RVec< ROOT::VecOps::RVec<int> > rp2mc = Core::ReconstructedParticle2MC::getRP2MC_indexVec(recin, mcin, reco);

  //for (auto &p: mcver){
  for (size_t v = 0; v < mcver.size(); ++v){
    ROOT::VecOps::RVec<int> mc_indRVec = mcver.at(v).mc_ind;
    std::vector<int> mc_ind;

    for (size_t i = 0; i < mc_indRVec.size(); ++i)mc_ind.push_back(mc_indRVec.at(i));

    ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recoparticles;
    for (size_t i = 0; i < rp2mc.size(); ++i){
      for (size_t j = 0; j < rp2mc.at(i).size(); ++j){

	std::vector<int>::iterator it = std::find(mc_ind.begin(), mc_ind.end(), rp2mc.at(i).at(j));
	if (it!=mc_ind.end() && fabs(reco.at(i).charge)>0)recoparticles.push_back(reco.at(i));
      }
    }

    ROOT::VecOps::RVec<edm4hep::TrackState> tmptracks = Core::ReconstructedParticle::getRP2TRK( recoparticles, tracks );

    if (recoparticles.size()<2)continue;

    Vertexing::FCCAnalysesVertex TheVertex;
    if (v == 0)
      TheVertex = Vertexing::FitterSimple::VertexFitter(
          1, recoparticles, tracks, true, 4.5, 20e-3, 300, 0., 0., 0.,
          ComputeMomentaAtVertex);
    //if (v==0) TheVertex = Vertexing::FitterSimple::VertexFitter(1,recoparticles, tracks);
    else
      TheVertex = Vertexing::FitterSimple::VertexFitter(0, recoparticles, tracks,
                                                   false, 0., 0., 0., 0., 0.,
                                                   0., ComputeMomentaAtVertex);
    if (std::isnan(TheVertex.vertex.chi2))continue;
    TheVertex.mc_ind=v;
    result.push_back(TheVertex);
  }
  return result;
}

namespace {
int globalmm=0;
} // namespace
ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex>
merge_VertexObjet(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> in) {
  ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> result;
  std::cout<<"============================"<<std::endl;
  for (size_t i = 0; i < in.size()-1; ++i){
    edm4hep::VertexData vi = in.at(i).vertex;
    const auto& vi_covMatrix = vi.covMatrix;
    for (size_t j = i+1; j < in.size(); ++j){
      edm4hep::VertexData vj = in.at(j).vertex;
      const auto& vj_covMatrix = vj.covMatrix;
      float dist = get_distanceVertex(vi,vj,-1);
      float err1 = sqrt(vi_covMatrix[0]+vj_covMatrix[0]+vi_covMatrix[2]+vj_covMatrix[2]+vi_covMatrix[5]+vj_covMatrix[5]);
      float err2 = get_distanceErrorVertex(vi,vj,-1);
      if (dist<err1 || dist<err2){
        globalmm+=1;
        std::cout << globalmm << "  i,j=" << i << ", " << j << "  d= " << dist
                  << "  err1  " << err1 << "  err2  " << err2
                  << " ntrk v1,v2=" << in.at(i).ntracks << ", "
                  << in.at(j).ntracks << "  isPV="
#if EDM4HEP_BUILD_VERSION <= EDM4HEP_VERSION(0, 10, 5)
                  << vi.primary << ", " << vj.primary
#else
                  << edm4hep::utils::checkBit(vi.type,
                                              edm4hep::Vertex::BITPrimaryVertex)
                  << ", "
                  << edm4hep::utils::checkBit(vj.type,
                                              edm4hep::Vertex::BITPrimaryVertex)
#endif
                  << std::endl;
      }
    }
  }
  //return result;
  return in;
}

std::vector<std::vector<int>> get_Vertex_ind(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
  std::vector<std::vector<int>> result;
  for (auto &p:vertex){
    std::vector<int> tmp;
    for (size_t i = 0; i < p.reco_ind.size(); ++i) tmp.push_back(p.reco_ind.at(i));
    result.push_back(tmp);
  }
  return result;
}

ROOT::VecOps::RVec<TVector3> get_MCVertex(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> vertex){
  ROOT::VecOps::RVec<TVector3> result;
  for (auto &p:vertex)
    result.push_back(p.vertex);
  return result;
}

ROOT::VecOps::RVec<float> get_MCVertex_x(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> vertex){
  ROOT::VecOps::RVec<float> result;
  for (auto &p:vertex)
    result.push_back(p.vertex[0]);
  return result;
}

ROOT::VecOps::RVec<float> get_MCVertex_y(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> vertex){
  ROOT::VecOps::RVec<float> result;
  for (auto &p:vertex)
    result.push_back(p.vertex[1]);
  return result;
}
ROOT::VecOps::RVec<float> get_MCVertex_z(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> vertex){
  ROOT::VecOps::RVec<float> result;
  for (auto &p:vertex)
    result.push_back(p.vertex[2]);
  return result;
}
ROOT::VecOps::RVec<int> get_NTracksMCVertex(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> vertex){
  ROOT::VecOps::RVec<int> result;
  for (auto &p:vertex)
    result.push_back(p.mc_ind.size());
  return result;
}

std::vector<std::vector<int>> get_MCindMCVertex(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> vertex){
  std::vector<std::vector<int>> result;
  for (auto &p:vertex){
    std::vector<int> tmp;
    for (size_t i = 0; i < p.mc_ind.size(); ++i) tmp.push_back(p.mc_ind.at(i));
    result.push_back(tmp);
  }
  return result;
}

std::vector<std::vector<int>> get_MCpdgMCVertex(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> vertex,
							 ROOT::VecOps::RVec<edm4hep::MCParticleData> mc){
  std::vector<std::vector<int>> result;
  for (auto &p:vertex){
    std::vector<int> tmp;
    for (size_t i = 0; i < p.mc_ind.size(); ++i) tmp.push_back(mc.at(p.mc_ind.at(i)).PDG);
    for (size_t i = 0; i < p.mc_indneutral.size(); ++i) tmp.push_back(mc.at(p.mc_indneutral.at(i)).PDG);
    result.push_back(tmp);
  }
  return result;
}

std::vector<std::vector<int>> get_MCpdgMotherMCVertex(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> vertex,
							       ROOT::VecOps::RVec<edm4hep::MCParticleData> mc){
  std::vector<std::vector<int>> result;
  for (auto &p:vertex){
    std::vector<int> tmp;
    for (size_t i = 0; i < p.mother_ind.size(); ++i) tmp.push_back(mc.at(p.mother_ind.at(i)).PDG);
    result.push_back(tmp);
  }
  return result;
}

std::vector<std::vector<int>> get_MCpdgGMotherMCVertex(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> vertex,
								ROOT::VecOps::RVec<edm4hep::MCParticleData> mc){
  std::vector<std::vector<int>> result;
  for (auto &p:vertex){
    std::vector<int> tmp;
    for (size_t i = 0; i < p.gmother_ind.size(); ++i) tmp.push_back(mc.at(p.gmother_ind.at(i)).PDG);
    result.push_back(tmp);
  }
  return result;
}

ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> get_MCVertexObject(ROOT::VecOps::RVec<edm4hep::MCParticleData> mc,
										    ROOT::VecOps::RVec<int> ind){
  ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> result;
  ROOT::VecOps::RVec<TVector3> tmpvec;
  ROOT::VecOps::RVec<int> tmpvecint;
  for (size_t i = 0; i < mc.size(); ++i) {
    if (mc.at(i).charge==0)continue;
    if (mc.at(i).generatorStatus==1){
      TVector3 tmp;
      tmp[0]=mc.at(i).vertex.x;
      tmp[1]=mc.at(i).vertex.y;
      tmp[2]=mc.at(i).vertex.z;
      tmpvec.push_back(tmp);
      tmpvecint.push_back(i);
    }
  }

  for (size_t i = 0; i < tmpvec.size(); ++i) {
    bool vertexfound=false;
    TVector3 vertexPos(tmpvec.at(i)[0],tmpvec.at(i)[1],tmpvec.at(i)[2]);

    if (result.size()==0){
      Vertexing::FCCAnalysesVertexMC vertex;
      ROOT::VecOps::RVec<int> vertexIndices;
      vertexIndices.push_back(tmpvecint.at(i));
      vertex.vertex=vertexPos;
      vertex.mc_ind = vertexIndices;
      result.push_back(vertex);
    }
    else{
      for (size_t j = 0; j < result.size(); ++j) {
	if (get_distance(result.at(j).vertex,vertexPos)<0.00001){
	  result.at(j).mc_ind.push_back(tmpvecint.at(i));
	  vertexfound=true;
	  break;
	}
      }
      if (vertexfound==false){
	Vertexing::FCCAnalysesVertexMC vertex;
	ROOT::VecOps::RVec<int> ind2;
	ind2.push_back(tmpvecint.at(i));
	vertex.vertex=vertexPos;
	vertex.mc_ind=ind2;
	result.push_back(vertex);
      }
    }
  }

 //adding the neutrals
  for (auto& p:result) {
    ROOT::VecOps::RVec<int> mc_indneutral;
    for (size_t i = 0; i < mc.size(); ++i) {
      if (mc.at(i).charge!=0)continue;
      if (mc.at(i).generatorStatus==1){
	TVector3 vertexPos(mc.at(i).vertex.x,mc.at(i).vertex.y,mc.at(i).vertex.z);
	if (get_distance(p.vertex,vertexPos)<0.000001) mc_indneutral.push_back(i);
      }
    }
    p.mc_indneutral=mc_indneutral;
  }

  //adding the mother particles
  for (auto& p:result) {
    std::vector<int> mother_ind;

    //std::cout <<"n part="<<p.mc_ind.size()<<"  x=" << p.vertex[0] <<"  y=" << p.vertex[1] <<"  z=" << p.vertex[2] <<std::endl;
    ROOT::VecOps::RVec<int> mc_ind = p.mc_ind;
    for (size_t i = 0; i < mc_ind.size(); ++i){

      //std::cout << "i="<< i << "  mc_ind  "<< mc_ind.at(i) <<"  parent begin " << mc.at(mc_ind.at(i)).parents_begin <<"  parent end " << mc.at(mc_ind.at(i)).parents_end << " end-beg  "  << mc.at(mc_ind.at(i)).parents_end-mc.at(mc_ind.at(i)).parents_begin<< std::endl;

      for (size_t j = mc.at(mc_ind.at(i)).parents_begin; j < mc.at(mc_ind.at(i)).parents_end; ++j){
	//std::cout << "     j="<<j << "  index  " << ind.at(j) << "  PDG ID " << mc.at(ind.at(j)).PDG << std::endl;
	std::vector<int>::iterator it = std::find(mother_ind.begin(), mother_ind.end(), ind.at(j));
	if (it==mother_ind.end())mother_ind.push_back(ind.at(j));
      }
    }

    ROOT::VecOps::RVec<int> mother_indRVec;
    for (size_t i = 0; i < mother_ind.size(); ++i)mother_indRVec.push_back(mother_ind.at(i));
    p.mother_ind = mother_indRVec;
    //std::cout << "found n mothers="<<mother_ind.size()<<std::endl;

  }

  //adding the grand mother particles
  for (auto& p:result) {
    std::vector<int> gmother_ind;

    //std::cout <<"n part="<<p.mc_ind.size()<<"  x=" << p.vertex[0] <<"  y=" << p.vertex[1] <<"  z=" << p.vertex[2] <<std::endl;
    ROOT::VecOps::RVec<int> mc_ind = p.mother_ind;
    for (size_t i = 0; i < mc_ind.size(); ++i){

      //std::cout << "i="<< i << "  mc_ind  "<< mc_ind.at(i) <<"  parent begin " << mc.at(mc_ind.at(i)).parents_begin <<"  parent end " << mc.at(mc_ind.at(i)).parents_end << " end-beg  "  << mc.at(mc_ind.at(i)).parents_end-mc.at(mc_ind.at(i)).parents_begin<< std::endl;

      for (size_t j = mc.at(mc_ind.at(i)).parents_begin; j < mc.at(mc_ind.at(i)).parents_end; ++j){
	//std::cout << "     j="<<j << "  index  " << ind.at(j) << "  PDG ID " << mc.at(ind.at(j)).PDG << std::endl;
	std::vector<int>::iterator it = std::find(gmother_ind.begin(), gmother_ind.end(), ind.at(j));
	if (it==gmother_ind.end())gmother_ind.push_back(ind.at(j));
      }
    }

    ROOT::VecOps::RVec<int> gmother_indRVec;
    for (size_t i = 0; i < gmother_ind.size(); ++i)gmother_indRVec.push_back(gmother_ind.at(i));
    p.gmother_ind = gmother_indRVec;
    //std::cout << "found n mothers="<<mother_ind.size()<<std::endl;

  }

  /*std::cout <<"nvx MC  " << result.size()<<std::endl;
  for (size_t j = 0; j < result.size(); ++j)
  std::cout <<"n part="<<result.at(j).mc_ind.size()<<"  x=" << result.at(j).vertex[0] <<"  y=" << result.at(j).vertex[1] <<"  z=" << result.at(j).vertex[2] <<std::endl;*/

  return result;
}

float get_distance(edm4hep::Vector3f v1,
			    TVector3 v2,
			    int comp){

  float result;
  if      (comp==0) result = v1.x - v2[0];
  else if (comp==1) result = v1.y - v2[1];
  else if (comp==2) result = v1.z - v2[2];

  else              result = sqrt( pow( v1.x - v2[0], 2) +
				   pow( v1.y - v2[1], 2) +
				   pow( v1.z - v2[2], 2));
  return result;

}

float get_distance(TVector3 v1, TVector3 v2){

  return sqrt( pow( v1[0] - v2[0], 2) +
	       pow( v1[1] - v2[1], 2) +
	       pow( v1[2] - v2[2], 2));
}

float get_distanceVertex(edm4hep::VertexData v1, edm4hep::VertexData v2, int comp){

  float result;
  if      (comp==0) result = v1.position.x - v2.position.x;
  else if (comp==1) result = v1.position.y - v2.position.y;
  else if (comp==2) result = v1.position.z - v2.position.z;

  else              result = sqrt( pow( v1.position.x - v2.position.x, 2) +
				   pow( v1.position.y - v2.position.y, 2) +
				   pow( v1.position.z - v2.position.z, 2));
  return result;

}

float get_distanceErrorVertex(edm4hep::VertexData v1, edm4hep::VertexData v2, int comp){

  const auto& v1_covMatrix = v1.covMatrix;
  const auto& v2_covMatrix = v2.covMatrix;

  //when error on x, y, z only
  if      (comp==0) return sqrt(v1_covMatrix[0]+v2_covMatrix[0]);
  else if (comp==1) return sqrt(v1_covMatrix[2]+v2_covMatrix[2]);
  else if (comp==2) return sqrt(v1_covMatrix[5]+v2_covMatrix[5]);

  float result;

  edm4hep::Vector3f v1_position = v1.position;
  edm4hep::Vector3f v2_position = v2.position;

  float distance = get_distanceVertex(v1, v2, comp);

  float x =
    (v1_position[0]-v2_position[0])*(v1_covMatrix[0]+v2_covMatrix[0]) +
    (v1_position[1]-v2_position[1])*(v1_covMatrix[1]+v2_covMatrix[1]) +
    (v1_position[2]-v2_position[2])*(v1_covMatrix[3]+v2_covMatrix[3]) ;

  float y =
    (v1_position[0]-v2_position[0])*(v1_covMatrix[1]+v2_covMatrix[1]) +
    (v1_position[1]-v2_position[1])*(v1_covMatrix[2]+v2_covMatrix[2]) +
    (v1_position[2]-v2_position[2])*(v1_covMatrix[4]+v2_covMatrix[4]) ;

  float z =
    (v1_position[0]-v2_position[0])*(v1_covMatrix[3]+v2_covMatrix[3]) +
    (v1_position[1]-v2_position[1])*(v1_covMatrix[4]+v2_covMatrix[4]) +
    (v1_position[2]-v2_position[2])*(v1_covMatrix[5]+v2_covMatrix[5]) ;

  //\sigma_d = (\vec{x}_1-\vec{x}_2)^t\{C_1+C_2|}(\vec{x}_1-\vec{x}_2)/d^2
  //Where d is the distance between the two vertices
  //= \Sqrt((\vec{x}_1-\vec{x}_2)^t(\vec{x}_1-\vec{x}_2))

  x = x*(v1_position[0]-v2_position[0]);
  y = y*(v1_position[1]-v2_position[1]);
  z = z*(v1_position[2]-v2_position[2]);

  result = x+y+z;
  if (result>0)
    result = sqrt((result)/pow(distance,2));
  else result=0;

  /*
  TVectorD x1(3);
  x1(0) = v1_position[0];
  x1(1) = v1_position[1];
  x1(2) = v1_position[2];

  TVectorD x2(3);
  x2(0) = v2_position[0];
  x2(1) = v2_position[1];
  x2(2) = v2_position[2];

  TVectorD xdiff = x1-x2;

  TMatrixDSym C1(3);
  C1[0][0] = v1_covMatrix[0];

  C1[1][0] = v1_covMatrix[1];
  C1[1][1] = v1_covMatrix[2];

  C1[0][1] = v1_covMatrix[1];

  C1[2][0] = v1_covMatrix[3];
  C1[2][1] = v1_covMatrix[4];
  C1[2][2] = v1_covMatrix[5];

  C1[0][2] = v1_covMatrix[3];
  C1[1][2] = v1_covMatrix[4];

  TMatrixDSym C2(3);
  C2[0][0] = v2_covMatrix[0];

  C2[1][0] = v2_covMatrix[1];
  C2[1][1] = v2_covMatrix[2];

  C2[0][1] = v2_covMatrix[1];

  C2[2][0] = v2_covMatrix[3];
  C2[2][1] = v2_covMatrix[4];
  C2[2][2] = v2_covMatrix[5];

  C2[0][2] = v2_covMatrix[3];
  C2[1][2] = v2_covMatrix[4];

  TMatrixDSym Csum = C1+C2;
  Double_t d = TMath::Sqrt(xdiff(0)*xdiff(0) +xdiff(1)*xdiff(1) +xdiff(2)*xdiff(2));
  TVectorD xDir = (1./d)*xdiff;
  //
  Double_t sig_d = TMath::Sqrt(Csum.Similarity(xDir));

  std::cout << "my result " << result << "  FB  " << sig_d <<std::endl;
  */

  return result;
}

sel_PV::sel_PV(bool arg_closest):m_closest(arg_closest){};
Vertexing::FCCAnalysesVertex
sel_PV::operator()(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> pv){

  Vertexing::FCCAnalysesVertex result;

  float min=999999;
  for (auto& p: pv){
    edm4hep::VertexData v = p.vertex;
    float dist=sqrt( pow( v.position.x, 2) + pow( v.position.y, 2) + pow( v.position.z, 2));
    if (dist < min) {min=dist; result = p;}
  }
  return result;
}

filter_PV::filter_PV(bool arg_pv):m_pv(arg_pv){};
ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData>
filter_PV::operator()(ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> in,
			       ROOT::VecOps::RVec<int> index){

  ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> result;

  for (auto & p: in) {
    bool found=false;
    for (size_t i = 0; i < index.size(); ++i) {
      const int track_index = index.at(i);
      if (track_index >= 0 &&
          p.tracks_begin == static_cast<unsigned int>(track_index)) {
        found = true;
        break;
      }
    }
    if (found==false && m_pv==false)result.push_back(p);
    else if (found==true && m_pv==true)result.push_back(p);
  }
  return result;
}

bool isPV(edm4hep::ReconstructedParticleData recop, ROOT::VecOps::RVec<int> pvindex){

  for (size_t i = 0; i < pvindex.size(); ++i) {
    const int track_index = pvindex.at(i);
    if (track_index >= 0 &&
        recop.tracks_begin == static_cast<unsigned int>(track_index))
      return true;
  }
  return false;
}

ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> get_RP_atVertex(ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop,
										ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){

  for (auto &p:vertex){
    ROOT::VecOps::RVec<int> reco_ind = p.reco_ind;
    ROOT::VecOps::RVec< TVector3 >  updated_track_momentum_at_vertex = p.updated_track_momentum_at_vertex;

    for (size_t i = 0; i < reco_ind.size(); ++i) {
      recop.at(reco_ind.at(i)).momentum.x = updated_track_momentum_at_vertex.at(i).Px();
      recop.at(reco_ind.at(i)).momentum.y = updated_track_momentum_at_vertex.at(i).Py();
      recop.at(reco_ind.at(i)).momentum.z = updated_track_momentum_at_vertex.at(i).Pz();
      //recop.at(reco_ind.at(i)).mass = Core::Constants::m_pi;
      recop.at(reco_ind.at(i)).energy = sqrt(pow(updated_track_momentum_at_vertex.at(i).Px(),2) +
					     pow(updated_track_momentum_at_vertex.at(i).Py(),2) +
					     pow(updated_track_momentum_at_vertex.at(i).Pz(),2) +
					     pow(recop.at(reco_ind.at(i)).mass,2));
    }
  }
  return recop;
}

ROOT::VecOps::RVec<float> get_Vertex_thrusthemis_angle(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
								ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop,
								ROOT::VecOps::RVec<float> thrust){
  ROOT::VecOps::RVec<float> result;

  for (auto &p:vertex){
    ROOT::VecOps::RVec<int> reco_ind = p.reco_ind;
    TLorentzVector tlv;
    for (auto &i:reco_ind){
      TLorentzVector tlvtmp = Core::ReconstructedParticle::get_tlv(recop.at(i));
      tlv+=tlvtmp;
    }

    float angle = EventShape::getAxisCosTheta(thrust, tlv.Px(), tlv.Py(), tlv.Pz());
    result.push_back(angle);
  }
  return result;
}

ROOT::VecOps::RVec<float> get_DVertex_thrusthemis_angle(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
								ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop,
								ROOT::VecOps::RVec<float> thrust){
  ROOT::VecOps::RVec<float> result;

  for (auto &p:vertex){
    if (isPrimaryVtx(p.vertex))continue;
    ROOT::VecOps::RVec<int> reco_ind = p.reco_ind;
    TLorentzVector tlv;
    for (auto &i:reco_ind){
      TLorentzVector tlvtmp = Core::ReconstructedParticle::get_tlv(recop.at(i));
      tlv+=tlvtmp;
    }

    float angle = EventShape::getAxisCosTheta(thrust, tlv.Px(), tlv.Py(), tlv.Pz());
    result.push_back(angle);
  }
  return result;
}

ROOT::VecOps::RVec<int> get_Vertex_thrusthemis(ROOT::VecOps::RVec<float> angle,
							int index){
  ROOT::VecOps::RVec<int> result;
  for (auto &p:angle){

    //positive angle == min energy
    if (index==1){
      if( p>0.) result.push_back(1);
      else result.push_back(0);
    }

    else if (index==0){
      if( p>0.) result.push_back(0);
      else result.push_back(1);
    }
    else std::cout <<"unidentified index in get_Vertex_thrusthemis" <<std::endl;
  }
  return result;
}

ROOT::VecOps::RVec<int> get_Vertex_thrusthemis_emin(ROOT::VecOps::RVec<float> angle,
							     float eneg,
							     float epos){
  ROOT::VecOps::RVec<int> result;
  for (auto &p:angle){

    if (eneg<epos && p<0.) result.push_back(1);
    else if (eneg>epos && p>0.) result.push_back(1);
    else result.push_back(0);
  }
  return result;

}

} // namespace FCCAnalyses::Vertexing
