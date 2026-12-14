#include "FCCAnalyses/Core/MCParticle.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <type_traits>

TEST_CASE("get_pdg_returns_int", "[basics]") {
  ROOT::VecOps::RVec<edm4hep::MCParticleData> mc(2);
  mc[0].PDG = 13;
  mc[1].PDG = -13;
  auto pdgs = FCCAnalyses::Core::MCParticle::get_pdg(mc);
  static_assert(std::is_same_v<decltype(pdgs)::value_type, int>,
                "get_pdg must return RVec<int>, not RVec<float>");
  REQUIRE(pdgs[0] == 13);
  REQUIRE(pdgs[1] == -13);
}

TEST_CASE("get_genStatus_returns_int", "[basics]") {
  ROOT::VecOps::RVec<edm4hep::MCParticleData> mc(2);
  mc[0].generatorStatus = 1;   // stable final-state particle
  mc[1].generatorStatus = 21;  // incoming parton of hard subprocess
  auto statuses = FCCAnalyses::Core::MCParticle::get_genStatus(mc);
  static_assert(std::is_same_v<decltype(statuses)::value_type, int>,
                "get_genStatus must return RVec<int>, not RVec<float>");
  REQUIRE(statuses[0] == 1);
  REQUIRE(statuses[1] == 21);
}

TEST_CASE("get_simStatus_returns_int", "[basics]") {
  ROOT::VecOps::RVec<edm4hep::MCParticleData> mc(2);
  mc[0].simulatorStatus = 0;
  mc[1].simulatorStatus = 1;
  auto statuses = FCCAnalyses::Core::MCParticle::get_simStatus(mc);
  static_assert(std::is_same_v<decltype(statuses)::value_type, int>,
                "get_simStatus must return RVec<int>, not RVec<float>");
  REQUIRE(statuses[0] == 0);
  REQUIRE(statuses[1] == 1);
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
