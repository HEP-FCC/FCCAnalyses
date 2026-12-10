#ifndef FCCANALYSES_JETS_FLAVOUR_H
#define FCCANALYSES_JETS_FLAVOUR_H

#include <ROOT/RVec.hxx>

namespace FCCAnalyses {
  namespace JetFlavourUtils {
    namespace rv = ROOT::VecOps;
    using FCCAnalysesJetConstituentsData = rv::RVec<float>;
    using Variables = rv::RVec<FCCAnalysesJetConstituentsData>;

    /// Compute all weights given a collection of input variables
    /// \note This helper should not be used directly in RDataFrame examples
    rv::RVec<rv::RVec<float> > compute_weights(unsigned int slot, const rv::RVec<Variables>&);

    /// Setup the ONNXRuntime instance using Weaver-provided parameters
    void setup_weaver(const std::string&, const std::string&, const rv::RVec<std::string>&, unsigned int nSlots);
    /// Compute all weights given an unspecified collection of input variables
    template <typename... Args>
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<float> > get_weights(unsigned int slot, Args&&... args) {
      return compute_weights(slot, std::vector<Variables>{std::forward<Args>(args)...});
    }
    /// Get one specific weight previously computed
    rv::RVec<float> get_weight(const rv::RVec<rv::RVec<float> >&, int);
  }  // namespace JetFlavourUtils
}  // namespace FCCAnalyses


#include <ROOT/RVec.hxx>

namespace FCCAnalyses {
  namespace WeaverUtils {

    /// Compute all weights given a collection of input variables
    /// \note This helper should not be used directly in RDataFrame examples
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<float>> compute_weights(
        const ROOT::VecOps::RVec<ROOT::VecOps::RVec<ROOT::VecOps::RVec<float>>>&);

    /// Setup the ONNXRuntime instance using Weaver-provided parameters
    void setup_weaver(const std::string&, const std::string&, const ROOT::VecOps::RVec<std::string>&);

    /// Compute all weights given an unspecified collection of input variables
    template <typename... Args>
    ROOT::VecOps::RVec<ROOT::VecOps::RVec<float>> get_weights(Args&&... args) {
      return compute_weights(std::vector<ROOT::VecOps::RVec<ROOT::VecOps::RVec<float>>>{std::forward<Args>(args)...});
    }
    /// Get one specific weight previously computed
    ROOT::VecOps::RVec<float> get_weight(const ROOT::VecOps::RVec<ROOT::VecOps::RVec<float>>&, int);
  }  // namespace WeaverUtils
}  // namespace FCCAnalyses

#endif
