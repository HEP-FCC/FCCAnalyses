#ifndef FCCANALYSES_VERTEXING_FINDERACTS_H
#define FCCANALYSES_VERTEXING_FINDERACTS_H

#include <cmath>
#include <vector>
#include "edm4hep/TrackState.h"
#include "ROOT/RVec.hxx"
#include <TMatrixD.h>
#include <TMatrixDSym.h>
#include "FCCAnalyses/Vertexing.h"

namespace FCCAnalyses{

namespace VertexFinderActs{

  ROOT::VecOps::RVec<VertexingUtils::FCCAnalysesVertex> VertexFinderAMVF(ROOT::VecOps::RVec<edm4hep::TrackState> tracks);

}//end NS VertexFinderActs

}//end NS FCCAnalyses
#endif
