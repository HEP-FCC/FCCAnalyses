#ifndef FCCANALYSES_VERTEXING_FITTERACTS_H
#define FCCANALYSES_VERTEXING_FITTERACTS_H

#include <cmath>
#include <vector>
#include "edm4hep/TrackState.h"
#include "ROOT/RVec.hxx"
#include <TMatrixD.h>
#include <TMatrixDSym.h>
#include "FCCAnalyses/Vertexing.h"
#include "edm4hep/ReconstructedParticleData.h"

namespace FCCAnalyses{

namespace VertexFitterActs{

  VertexingUtils::FCCAnalysesVertex VertexFitterFullBilloir(ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recoparticles,
                                                            ROOT::VecOps::RVec<edm4hep::TrackState> tracks);

}//end NS VertexFitterActs

}//end NS FCCAnalyses
#endif
