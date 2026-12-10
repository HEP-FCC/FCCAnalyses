
#include "catch2/catch_test_macros.hpp"
#include "FCCAnalyses/HeavyFlavour.h"

TEST_CASE("Npos_large", "[basics]") {
  ROOT::VecOps::RVec<float> in1 {-1, 2, 4.5, 1e30};
  REQUIRE(FCCAnalyses::HeavyFlavour::get_Npos(in1) == 3);

}
