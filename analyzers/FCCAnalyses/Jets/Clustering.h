
#ifndef FCCANALYSES_JETS_CLUSTERING_H
#define FCCANALYSES_JETS_CLUSTERING_H

#include "Math/Vector4D.h"
#include "ROOT/RVec.hxx"


#include <cmath>
#include <vector>

#include "fastjet/AreaDefinition.hh"
#include "fastjet/ClusterSequence.hh"
#include "fastjet/ClusterSequenceArea.hh"
#include "fastjet/JetDefinition.hh"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-copy"
#include "fastjet/EECambridgePlugin.hh"
#include "fastjet/JadePlugin.hh"
#pragma GCC diagnostic pop

namespace fastjet::contrib {
  class ValenciaPlugin;
}

/** Jet clustering interface.
This represents a set functions and utilities to perfom jet clustering from a list of.
*/

namespace FCCAnalyses::Jets::Clustering {

/** \addtogroup grp_jets @{ */
  /** Structure to keep useful informations for the jets*/
  struct FCCAnalysesJet {
    std::vector<fastjet::PseudoJet> jets;
    std::vector<std::vector<int>> constituents;
    std::vector<float>
        exclusive_dmerge;  // vector of Nmax_dmerge  values associated with merging from n + 1 to n jets, for n =1, 2, ... 10
    std::vector<float> exclusive_dmerge_max;
  };

  /** @name JetClustering
   *  Jet clustering interface.
   This represents a set functions and utilities to perfom jet clustering from a list of.
  */
  ///@{

  ///Jet Clustering interface for kt

  struct clustering_kt {
  public:
    clustering_kt(float arg_radius = 0.5,
                  int arg_exclusive = 0,
                  float arg_cut = 5,
                  int arg_sorted = 0,
                  int arg_recombination = 0);
    FCCAnalysesJet operator()(const std::vector<fastjet::PseudoJet>& jets);

  private:
    float _radius;   ///< jet cone radius
    int _exclusive;  ///< flag for exclusive jet clustering. Possible choices are 0=inclusive clustering, 1=exclusive clustering that would be obtained when running the algorithm with the given dcut, 2=exclusive clustering when the event is clustered (in the exclusive sense) to exactly njets, 3=exclusive clustering when the event is clustered (in the exclusive sense) up to exactly njets, 4=exclusive jets obtained at the given ycut
    float _cut;  ///< pT cut for _exclusive=0, dcut for _exclusive=1, N jets for _exlusive=2, N jets for _exclusive=3, ycut for _exclusive=4
    int _sorted;         ///< pT ordering=0, E ordering=1
    int _recombination;  ///< E_scheme=0, pt_scheme=1, pt2_scheme=2, Et_scheme=3, Et2_scheme=4, BIpt_scheme=5, BIpt2_scheme=6
    fastjet::JetAlgorithm _jetAlgorithm{fastjet::JetAlgorithm::undefined_jet_algorithm};  ///<internal jet algorithm
    fastjet::RecombinationScheme _recombScheme;  ///<internal recombination scheme
    fastjet::ClusterSequence _cs;                ///<internal clustering sequence
    fastjet::JetDefinition _def;                 ///<internal jetdefinition sequence
  };

  ///Jet Clustering interface for antikt
  struct clustering_antikt {
  public:
    clustering_antikt(float arg_radius = 0.5,
                      int arg_exclusive = 0,
                      float arg_cut = 5.,
                      int arg_sorted = 0,
                      int arg_recombination = 0);
    FCCAnalysesJet operator()(const std::vector<fastjet::PseudoJet>& jets);

  private:
    float _radius;   ///< jet cone radius
    int _exclusive;  ///< flag for exclusive jet clustering. Possible choices are 0=inclusive clustering, 1=exclusive clustering that would be obtained when running the algorithm with the given dcut, 2=exclusive clustering when the event is clustered (in the exclusive sense) to exactly njets, 3=exclusive clustering when the event is clustered (in the exclusive sense) up to exactly njets, 4=exclusive jets obtained at the given ycut
    float _cut;  ///< pT cut for m_exclusive=0, dcut for m_exclusive=1, N jets for m_exlusive=2, N jets for m_exclusive=3, ycut for m_exclusive=4
    int _sorted;         ///< pT ordering=0, E ordering=1
    int _recombination;  ///< E_scheme=0, pt_scheme=1, pt2_scheme=2, Et_scheme=3, Et2_scheme=4, BIpt_scheme=5, BIpt2_scheme=6
    fastjet::JetAlgorithm _jetAlgorithm{fastjet::JetAlgorithm::undefined_jet_algorithm};  ///<internal jet algorithm
    fastjet::RecombinationScheme _recombScheme;  ///<internal recombination scheme
    fastjet::ClusterSequence _cs;                ///<internal clustering sequence
    fastjet::JetDefinition _def;                 ///<internal jetdefinition sequence
  };

  ///Jet Clustering interface for Cambridge
  struct clustering_cambridge {
  public:
    clustering_cambridge(float arg_radius = 0.5,
                         int arg_exclusive = 0,
                         float arg_cut = 5.,
                         int arg_sorted = 0,
                         int arg_recombination = 0);
    FCCAnalysesJet operator()(const std::vector<fastjet::PseudoJet>& jets);

  private:
    float _radius;   ///< jet cone radius
    int _exclusive;  ///< flag for exclusive jet clustering. Possible choices are 0=inclusive clustering, 1=exclusive clustering that would be obtained when running the algorithm with the given dcut, 2=exclusive clustering when the event is clustered (in the exclusive sense) to exactly njets, 3=exclusive clustering when the event is clustered (in the exclusive sense) up to exactly njets, 4=exclusive jets obtained at the given ycut
    float _cut;  ///< pT cut for m_exclusive=0, dcut for m_exclusive=1, N jets for m_exlusive=2, N jets for m_exclusive=3, ycut for m_exclusive=4
    int _sorted;         ///< pT ordering=0, E ordering=1
    int _recombination;  ///< E_scheme=0, pt_scheme=1, pt2_scheme=2, Et_scheme=3, Et2_scheme=4, BIpt_scheme=5, BIpt2_scheme=6, E0_scheme=10, p_scheme=11,
    fastjet::JetAlgorithm _jetAlgorithm{fastjet::JetAlgorithm::undefined_jet_algorithm};  ///<internal jet algorithm
    fastjet::RecombinationScheme _recombScheme;  ///<internal recombination scheme
    fastjet::ClusterSequence _cs;                ///<internal clustering sequence
    fastjet::JetDefinition _def;                 ///<internal jetdefinition sequence
  };

  ///Jet Clustering interface for ee_kt
  struct clustering_ee_kt {
  public:
    clustering_ee_kt(int arg_exclusive = 0, float arg_cut = 5., int arg_sorted = 0, int arg_recombination = 0);
    FCCAnalysesJet operator()(const std::vector<fastjet::PseudoJet>& jets);

    int _exclusive;  ///< flag for exclusive jet clustering. Possible choices are 0=inclusive clustering, 1=exclusive clustering that would be obtained when running the algorithm with the given dcut, 2=exclusive clustering when the event is clustered (in the exclusive sense) to exactly njets, 3=exclusive clustering when the event is clustered (in the exclusive sense) up to exactly njets, 4=exclusive jets obtained at the given ycut
    float _cut;  ///< pT cut for m_exclusive=0, dcut for m_exclusive=1, N jets for m_exlusive=2, N jets for m_exclusive=3, ycut for m_exclusive=4
    int _sorted;         ///< pT ordering=0, E ordering=1
    int _recombination;  ///< E_scheme=0, pt_scheme=1, pt2_scheme=2, Et_scheme=3, Et2_scheme=4, BIpt_scheme=5, BIpt2_scheme=6, E0_scheme=10, p_scheme=11
    fastjet::JetAlgorithm _jetAlgorithm{fastjet::JetAlgorithm::undefined_jet_algorithm};  ///<internal jet algorithm
    fastjet::RecombinationScheme _recombScheme;  ///<internal recombination scheme
    fastjet::ClusterSequence _cs;                ///<internal clustering sequence
    fastjet::JetDefinition _def;                 ///<internal jetdefinition sequence
  };

  ///Jet Clustering interface for ee_genkt
  struct clustering_ee_genkt {
  public:
    clustering_ee_genkt(float arg_radius = 0.5,
                        int arg_exclusive = 0,
                        float arg_cut = 5.,
                        int arg_sorted = 0,
                        int arg_recombination = 0,
                        float arg_exponent = 0.);
    FCCAnalysesJet operator()(const std::vector<fastjet::PseudoJet>& jets);

  private:
    float _radius;   ///< jet cone radius
    int _exclusive;  ///< flag for exclusive jet clustering. Possible choices are 0=inclusive clustering, 1=exclusive clustering that would be obtained when running the algorithm with the given dcut, 2=exclusive clustering when the event is clustered (in the exclusive sense) to exactly njets, 3=exclusive clustering when the event is clustered (in the exclusive sense) up to exactly njets, 4=exclusive jets obtained at the given ycut
    float _cut;  ///< pT cut for m_exclusive=0, dcut for m_exclusive=1, N jets for m_exlusive=2, N jets for m_exclusive=3, ycut for m_exclusive=4
    int _sorted;         ///< pT ordering=0, E ordering=1
    int _recombination;  ///< E_scheme=0, pt_scheme=1, pt2_scheme=2, Et_scheme=3, Et2_scheme=4, BIpt_scheme=5, BIpt2_scheme=6, E0_scheme=10, p_scheme=11
    float _exponent;     /// anti-kT algorithm=-1, cambridge algorithm=0, kT algorithm=1
    fastjet::JetAlgorithm _jetAlgorithm{fastjet::JetAlgorithm::undefined_jet_algorithm};  ///<internal jet algorithm
    fastjet::RecombinationScheme _recombScheme;  ///<internal recombination scheme
    fastjet::ClusterSequence _cs;                ///<internal clustering sequence
    fastjet::JetDefinition _def;                 ///<internal jetdefinition sequence
  };

  ///Jet Clustering interface for genkt
  struct clustering_genkt {
  public:
    clustering_genkt(float arg_radius = 0.5,
                     int arg_exclusive = 0,
                     float arg_cut = 5.,
                     int arg_sorted = 0,
                     int arg_recombination = 0,
                     float arg_exponent = 0.);
    FCCAnalysesJet operator()(const std::vector<fastjet::PseudoJet>& jets);

  private:
    float _radius;   ///< jet cone radius
    int _exclusive;  ///< flag for exclusive jet clustering. Possible choices are 0=inclusive clustering, 1=exclusive clustering that would be obtained when running the algorithm with the given dcut, 2=exclusive clustering when the event is clustered (in the exclusive sense) to exactly njets, 3=exclusive clustering when the event is clustered (in the exclusive sense) up to exactly njets, 4=exclusive jets obtained at the given ycut
    float _cut;  ///< pT cut for m_exclusive=0, dcut for m_exclusive=1, N jets for m_exlusive=2, N jets for m_exclusive=3, ycut for m_exclusive=4
    int _sorted;         ///< pT ordering=0, E ordering=1
    int _recombination;  ///< E_scheme=0, pt_scheme=1, pt2_scheme=2, Et_scheme=3, Et2_scheme=4, BIpt_scheme=5, BIpt2_scheme=6, E0_scheme=10, p_scheme=11
    float _exponent;     /// anti-kT algorithm=-1, cambridge algorithm=0, kT algorithm=1
    fastjet::JetAlgorithm _jetAlgorithm{fastjet::JetAlgorithm::undefined_jet_algorithm};  ///<internal jet algorithm
    fastjet::RecombinationScheme _recombScheme;  ///<internal recombination scheme
    fastjet::ClusterSequence _cs;                ///<internal clustering sequence
    fastjet::JetDefinition _def;                 ///<internal jetdefinition sequence
  };

  ///Jet Clustering interface for valencia
  struct clustering_valencia {
  public:
    clustering_valencia(float arg_radius = 0.5,
                        int arg_exclusive = 0,
                        float arg_cut = 5.,
                        int arg_sorted = 0,
                        int arg_recombination = 0,
                        float arg_beta = 1.,
                        float arg_gamma = 1.);
    FCCAnalysesJet operator()(const std::vector<fastjet::PseudoJet>& jets);

  private:
    float _radius;   ///< jet cone radius
    int _exclusive;  ///< flag for exclusive jet clustering. Possible choices are 0=inclusive clustering, 1=exclusive clustering that would be obtained when running the algorithm with the given dcut, 2=exclusive clustering when the event is clustered (in the exclusive sense) to exactly njets, 3=exclusive clustering when the event is clustered (in the exclusive sense) up to exactly njets, 4=exclusive jets obtained at the given ycut
    float _cut;  ///< pT cut for m_exclusive=0, dcut for m_exclusive=1, N jets for m_exlusive=2, N jets for m_exclusive=3, ycut for m_exclusive=4
    int _sorted;         ///< pT ordering=0, E ordering=1
    int _recombination;  ///< E_scheme=0, pt_scheme=1, pt2_scheme=2, Et_scheme=3, Et2_scheme=4, BIpt_scheme=5, BIpt2_scheme=6, E0_scheme=10, p_scheme=11
    float _beta;         /// beta parameter
    float _gamma;        /// gamma parameter
    //fastjet::JetAlgorithm _jetAlgorithm {fastjet::JetAlgorithm::undefined_jet_algorithm};///<internal jet algorithm
    fastjet::contrib::ValenciaPlugin* _jetAlgorithm;
    fastjet::RecombinationScheme _recombScheme;  ///<internal recombination scheme
    fastjet::ClusterSequence _cs;                ///<internal clustering sequence
    fastjet::JetDefinition _def;                 ///<internal jetdefinition sequence
  };

  ///Jet Clustering interface for jade
  struct clustering_jade {
  public:
    clustering_jade(float arg_radius = 0.5,
                    int arg_exclusive = 0,
                    float arg_cut = 5.,
                    int arg_sorted = 0,
                    int arg_recombination = 0);
    FCCAnalysesJet operator()(const std::vector<fastjet::PseudoJet>& jets);

  private:
    float _radius;   ///< jet cone radius
    int _exclusive;  ///< flag for exclusive jet clustering. Possible choices are 0=inclusive clustering, 1=exclusive clustering that would be obtained when running the algorithm with the given dcut, 2=exclusive clustering when the event is clustered (in the exclusive sense) to exactly njets, 3=exclusive clustering when the event is clustered (in the exclusive sense) up to exactly njets, 4=exclusive jets obtained at the given ycut
    float _cut;  ///< pT cut for m_exclusive=0, dcut for m_exclusive=1, N jets for m_exlusive=2, N jets for m_exclusive=3, ycut for m_exclusive=4
    int _sorted;         ///< pT ordering=0, E ordering=1
    int _recombination;  ///< E_scheme=0, pt_scheme=1, pt2_scheme=2, Et_scheme=3, Et2_scheme=4, BIpt_scheme=5, BIpt2_scheme=6, E0_scheme=10, p_scheme=11
    //fastjet::JetAlgorithm _jetAlgorithm {fastjet::JetAlgorithm::undefined_jet_algorithm};///<internal jet algorithm
    fastjet::JadePlugin* _jetAlgorithm;
    fastjet::RecombinationScheme _recombScheme;  ///<internal recombination scheme
    fastjet::ClusterSequence _cs;                ///<internal clustering sequence
    fastjet::JetDefinition _def;                 ///<internal jetdefinition sequence
  };
  ///@}

}  // namespace FCCAnalyses::Jets::Clustering

#include "fastjet/JetDefinition.hh"

#include "TRandom3.h"

namespace FCCAnalyses {
  /**
   * @brief Jet clustering interface utilities.
   *
   * This represents a set functions and utilities to perform jet clustering
   * from a list of particles.
   */
  namespace Jets::Clustering {
    /**
     * Maximum number of d_{n, n+1} that are kept in FCCAnalysesJet
     */
    const int Nmax_dmerge = 10;

    /** Set fastjet pseudoJet for later reconstruction*/
    std::vector<fastjet::PseudoJet> set_pseudoJets(const ROOT::VecOps::RVec<float>& px,
                                                   const ROOT::VecOps::RVec<float>& py,
                                                   const ROOT::VecOps::RVec<float>& pz,
                                                   const ROOT::VecOps::RVec<float>& e);

    /** Set fastjet pseudoJet for later reconstruction using px, py, pz and m
     *
     * This version is to be preferred over the px,py,pz,E version when m is known
     * accurately, because it uses double precision to reconstruct the energy,
     * reducing the size of rounding errors on FastJet calculations (e.g. of
     * PseudoJet masses)
     *
    */
    std::vector<fastjet::PseudoJet> set_pseudoJets_xyzm(const ROOT::VecOps::RVec<float>& px,
                                                        const ROOT::VecOps::RVec<float>& py,
                                                        const ROOT::VecOps::RVec<float>& pz,
                                                        const ROOT::VecOps::RVec<float>& m);

    /** Get fastjet pseudoJet after reconstruction from FCCAnalyses jets*/
    ROOT::VecOps::RVec<fastjet::PseudoJet> get_pseudoJets(const Jets::Clustering::FCCAnalysesJet& in);

    /** Get fastjet constituents after reconstruction from FCCAnalyses jets*/
    std::vector<std::vector<int>> get_constituents(const Jets::Clustering::FCCAnalysesJet& in);

    /// return the dmin corresponding to the recombination that went from n+1 to n jets
    float get_exclusive_dmerge(const Jets::Clustering::FCCAnalysesJet& in, int n);

    float get_exclusive_dmerge_max(const Jets::Clustering::FCCAnalysesJet& in, int n);

    /** Get jet px. Details. */
    ROOT::VecOps::RVec<float> get_px(const ROOT::VecOps::RVec<fastjet::PseudoJet>& in);

    /** Get jet py. Details. */
    ROOT::VecOps::RVec<float> get_py(const ROOT::VecOps::RVec<fastjet::PseudoJet>& in);

    /** Get jet pz. Details. */
    ROOT::VecOps::RVec<float> get_pz(const ROOT::VecOps::RVec<fastjet::PseudoJet>& in);

    /** Get jet energy. Details. */
    ROOT::VecOps::RVec<float> get_e(const ROOT::VecOps::RVec<fastjet::PseudoJet>& in);

    /** Get jet pt. Details. */
    ROOT::VecOps::RVec<float> get_pt(const ROOT::VecOps::RVec<fastjet::PseudoJet>& in);

    /** Get jet p. Details. */
    ROOT::VecOps::RVec<float> get_p(const ROOT::VecOps::RVec<fastjet::PseudoJet>& in);

    /** Get jet mass. Details. */
    ROOT::VecOps::RVec<float> get_m(const ROOT::VecOps::RVec<fastjet::PseudoJet>& in);

    /** Get jet eta. Details. */
    ROOT::VecOps::RVec<float> get_eta(const ROOT::VecOps::RVec<fastjet::PseudoJet>& in);

    /** Get jet phi. Details (range [0,2*pi]). */
    ROOT::VecOps::RVec<float> get_phi(const ROOT::VecOps::RVec<fastjet::PseudoJet>& in);

    /** Get jet phi. Details (range [-pi,pi]). */
    ROOT::VecOps::RVec<float> get_phi_std(const ROOT::VecOps::RVec<fastjet::PseudoJet>& in);


    /** Get jet theta. Details. */
    ROOT::VecOps::RVec<float> get_theta(const ROOT::VecOps::RVec<fastjet::PseudoJet>& in);

    ///Select clustered jets with transverse momentum greader than a minimum value [GeV]
    struct sel_pt {
      sel_pt(float arg_min_pt);
      float m_min_pt = 1.; //> transverse momentum threshold [GeV]
      ROOT::VecOps::RVec<fastjet::PseudoJet>  operator() (ROOT::VecOps::RVec<fastjet::PseudoJet> in);
    };

    /// Internal methods
    Jets::Clustering::FCCAnalysesJet initialise_FCCAnalysesJet();

    Jets::Clustering::FCCAnalysesJet build_FCCAnalysesJet(const std::vector<fastjet::PseudoJet>& in,
                                                       const std::vector<float>& dmerge,
                                                       const std::vector<float>& dmerge_max);

    std::vector<fastjet::PseudoJet> build_jets(fastjet::ClusterSequence& cs, int exclusive, float cut, int sorted);

    bool check(unsigned int n, int exclusive, float cut);

    fastjet::RecombinationScheme recomb_scheme(int recombination);

    std::vector<float> exclusive_dmerge(fastjet::ClusterSequence& cs, int do_dmarge_max);

    // build the resonance from 2 <fastjet::PseudoJet> objects. Keep the closest to the mass given as input
    struct resonanceBuilder {
      float m_resonance_mass;
      resonanceBuilder(float arg_resonance_mass);
      ROOT::VecOps::RVec<fastjet::PseudoJet> operator()(ROOT::VecOps::RVec<fastjet::PseudoJet> legs);
    };

    struct recoilBuilder {
      recoilBuilder(float arg_sqrts);
      float m_sqrts = 240.0;
      double operator() (ROOT::VecOps::RVec<fastjet::PseudoJet> in);
    };
/** @} */

  }  // namespace Jets::Clustering
}  // namespace FCCAnalyses

#endif
