#include "FCCAnalyses/HeavyFlavour.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

TEST_CASE("Npos", "[basics]") {
  ROOT::VecOps::RVec<float> in1 {-1, 2, 4.5, 1e30};
  REQUIRE(FCCAnalyses::HeavyFlavour::get_Npos(in1) == 3);
}

TEST_CASE("Nneg", "[basics]") {
  ROOT::VecOps::RVec<float> in1 {-1, 2, -4.5, 1e30};
  REQUIRE(FCCAnalyses::HeavyFlavour::get_Nneg(in1) == 2);
}

TEST_CASE("FCCAnalysesComposite2_defaults", "[basics]") {
  FCCAnalyses::HeavyFlavour::FCCAnalysesComposite2 c;
  REQUIRE(c.vertex == -1);
  REQUIRE(c.charge == 0);
  REQUIRE(c.mc_index == -1);
}

TEST_CASE("FCCAnalysesComposite2_N", "[basics]") {
  ROOT::VecOps::RVec<FCCAnalyses::HeavyFlavour::FCCAnalysesComposite2> cVec;
  FCCAnalyses::HeavyFlavour::FCCAnalysesComposite2 c1;
  cVec.push_back(c1);
  FCCAnalyses::HeavyFlavour::FCCAnalysesComposite2 c2;
  cVec.push_back(c2);

  REQUIRE(FCCAnalyses::HeavyFlavour::getFCCAnalysesComposite_N(cVec) == 2);
}
