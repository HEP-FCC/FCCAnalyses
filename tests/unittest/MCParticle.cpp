#include "FCCAnalyses/Core/MCParticle.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

TEST_CASE("get_pdg_returns_int", "[basics]") {
  ROOT::VecOps::RVec<edm4hep::MCParticleData> mc(2);
  mc[0].PDG = 13;
  mc[1].PDG = -13;
  auto pdgs = FCCAnalyses::Core::MCParticle::get_pdg(mc);
  REQUIRE(pdgs[0] == 13);
  REQUIRE(pdgs[1] == -13);
}

TEST_CASE("MC_parent", "[basics]") {
  edm4hep::MCParticleData p;
  ROOT::VecOps::RVec<int> ind = {5, 3, 7,};

  REQUIRE(FCCAnalyses::Core::MCParticle::getMC_parent(0, p, ind) == -999);
  REQUIRE(FCCAnalyses::Core::MCParticle::getMC_parent(5, p, ind) == -999);

  p.parents_begin = 0;
  p.parents_end = 1;
  REQUIRE(FCCAnalyses::Core::MCParticle::getMC_parent(0, p, ind) == 5);
}
