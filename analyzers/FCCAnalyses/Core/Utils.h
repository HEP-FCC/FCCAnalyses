#ifndef FCCANALYSES_CORE_UTILS_H
#define FCCANALYSES_CORE_UTILS_H

#include <cmath>

#include "ROOT/RVec.hxx"

namespace FCCAnalyses {
  namespace Core::Utils {

    template<typename T> inline auto getsize( T& vec){ return vec.size();};
    template<typename T> inline ROOT::VecOps::RVec<ROOT::VecOps::RVec<T> >  as_vector(const ROOT::VecOps::RVec<T>& in){return ROOT::VecOps::RVec<ROOT::VecOps::RVec<T> >(1, in);};                                                                                                                                                                              
  }
}

namespace FCCAnalyses::Core::Utils {

  float get_min(ROOT::VecOps::RVec<float> in,
		float val);
  float get_max(ROOT::VecOps::RVec<float> in,
		float val);
  float get_ave(ROOT::VecOps::RVec<float> in,
		float val);

  float get_min(ROOT::VecOps::RVec<float> in,
		ROOT::VecOps::RVec<int> ispv,
		int index);
  float get_max(ROOT::VecOps::RVec<float> in,
		ROOT::VecOps::RVec<int> ispv,
		int index);
  float get_ave(ROOT::VecOps::RVec<float> in,
		ROOT::VecOps::RVec<int> ispv,
		int index);

} // namespace FCCAnalyses::Core::Utils

#endif
