#include "FCCAnalyses/Tracks.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

TEST_CASE("d0", "[basics]") {
  TVector3 x(1., 0., 0.);
  TVector3 p1(1., 0., 0.);
  TVector3 p2(1., 1., 0.);
  REQUIRE(FCCAnalyses::Tracks::get_d0(x, p1) == Catch::Approx(0.));
  REQUIRE(FCCAnalyses::Tracks::get_d0(x, p2) == Catch::Approx(-1./sqrt(2.)));
}

TEST_CASE("z0", "[basics]") {
  TVector3 x(1., 0., 0.);
  TVector3 p1(1., 0., 0.);
  TVector3 p2(1., 0., 1.);
  REQUIRE(FCCAnalyses::Tracks::get_z0(x, p1) == Catch::Approx(0.));
  REQUIRE(FCCAnalyses::Tracks::get_z0(x, p2) == Catch::Approx(-1.));
}
