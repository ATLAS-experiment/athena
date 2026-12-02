/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/// @author Nils Krumnack


#ifndef COLUMNAR_CORE_MOMENTUM_ACCESSORS_H
#define COLUMNAR_CORE_MOMENTUM_ACCESSORS_H

#include <ColumnarCore/ColumnAccessor.h>
#include <TruthUtils/ParticleConstants.h>
#include <xAODBase/ObjectType.h>
#include <Math/Vector4D.h>
#include <Math/GenVector/eta.h>
#include <cmath>
#include <stdexcept>

namespace columnar
{
  /// @file a generic interface for accessing the momentum of columnar
  /// objects
  ///
  /// There are a couple of challenges with accessing the momentum of
  /// columnar objects:
  /// * the way the momentum is stored will depend on the type of object,
  ///   e.g. for jets it is stored as pt, eta, phi, m; while for muons the
  ///   mass is hard-coded; and for truth particles it is stored as px, py,
  ///   pz, e
  /// * there are various derived quantities that are derived from the
  ///   primary variables from the file, and the calculation will change
  ///   depending on what the primary variables are
  /// * we don't have an ability to attach virtual methods to the columnar
  ///   objects, as we can for regular xAOD objects, all this functionality
  ///   has to be implemented externally in an accessor class
  /// * there are often multiple different momentum definitions for the
  ///   same object, e.g. for jets you can access both the regular
  ///   momentum and the "dressed" momentum. in xAOD code there is only
  ///   the primary momentum definition and the rest has to be done with
  ///   individual accessors, but since we anyways have to do external
  ///   accessors it would be useful to treat them in a uniform way.
  /// * the implementation of the accessors will still have to be
  ///   specialized for the different container IDs columnar modes, as
  ///   that's the way columnar accessors work
  ///
  /// In general momentum accessors aren't expected to be used that much
  /// in columnar tools, as the "stereotypical" columnar tool is
  /// something like a pt-eta lookup tool which can take its input
  /// variables directly from PHYSLITE, without having to calculate any
  /// other momentum variables based on them. However some tools do need
  /// full momentum support, e.g. MET and some of the calibration tools.
  /// Should it become more widely used, we may consider cleaning up the
  /// underlying implementation.
  ///
  /// The cartesian components (px, py, pz) are part of the virtual
  /// interface as well, so that they only need a single virtual call,
  /// and so that representations that store them natively (e.g. truth
  /// particles, which store px, py, pz, e) can return them directly
  /// instead of converting them back and forth.
  ///
  /// The general design is that there is a `MomentumAccessors` class
  /// that can interface with the different underlying momentum
  /// definitions. I had also played around with some versions in which
  /// the user could also instantiate momentum accessors that were
  /// statically configured to a specific type of particle, but it
  /// didn't seem to be worth the effort. It added quite a bit of
  /// complexity, it was a bit awkward to select the right
  /// implementation class, and for my test cases it didn't seem to do a
  /// lot for performance (i.e. a few ns/call).
  ///
  /// The underlying implementation of `MomentumAccessors` is a
  /// type-erased implementation that can be reset to different particle
  /// types at configuration time. This seems to work well/fast in my
  /// tests, makes it easy to add extra momentum representations, and
  /// keeps the implementation relatively clean. It also makes it easier
  /// to check how an accessor without a virtual redirect would perform.
  ///
  /// Note that in columnar mode an alternate approach would be to
  /// precalculate all the relevant momentum variables and feed them in
  /// as extra input columns. However, in xAOD mode that is not
  /// practical, and we have no infrastructure to support such split
  /// command paths.
  ///
  /// There is a fair chance that this accessor will request more
  /// columns than it actually uses. That would be very hard to avoid in
  /// the current ecosystem, and there is a fair chance the user (or
  /// other tools) will request those columns anyway. So I don't try to
  /// optimize that away.

  namespace Detail
  {
    /// columnar momentum accessors that redirect to the @ref
    /// xAOD::IParticle interface internally
    ///
    /// This is mostly to allow a fallback version of columnar accessors
    /// that need to be configured at runtime, but haven't been
    /// configured (yet). Should this ever be used in actual columnar
    /// code, it will throw an exception when called.

    template<ContainerIdConcept CIVal, typename CMVal = ColumnarMode>
    class MomentumAccessorsIParticle
    {
    public:
      using CI = CIVal;
      using CM = CMVal;

      double pt (ObjectId<CI,CM> object) const {
        return object.getXAODObject().pt();}
      double eta (ObjectId<CI,CM> object) const {
        return object.getXAODObject().eta();}
      double phi (ObjectId<CI,CM> object) const {
        return object.getXAODObject().phi();}
      double m (ObjectId<CI,CM> object) const {
        return object.getXAODObject().m();}
      double e (ObjectId<CI,CM> object) const {
        return object.getXAODObject().e();}
      double rapidity (ObjectId<CI,CM> object) const {
        return object.getXAODObject().rapidity();}
      // `xAOD::IParticle` has no px/py/pz, so calculate them the same
      // way a PtEtaPhiM four-vector would
      double px (ObjectId<CI,CM> object) const {
        const auto& xaod = object.getXAODObject();
        return xaod.pt() * std::cos (xaod.phi());}
      double py (ObjectId<CI,CM> object) const {
        const auto& xaod = object.getXAODObject();
        return xaod.pt() * std::sin (xaod.phi());}
      double pz (ObjectId<CI,CM> object) const {
        const auto& xaod = object.getXAODObject();
        return xaod.pt() * std::sinh (xaod.eta());}
      ROOT::Math::PtEtaPhiMVector jetP4 (ObjectId<CI,CM> object) const {
        const auto& xaod = object.getXAODObject();
        return ROOT::Math::PtEtaPhiMVector (xaod.pt(), xaod.eta(), xaod.phi(), xaod.m());}
      bool isAvailable (ObjectId<CI,CM> /*object*/) const noexcept {
        return true;}
    };

    /// generic columnar momentum accessors that use a pt, eta, phi, m
    /// representation underneath
    ///
    /// This takes a template parameter for the implementation of a class
    /// that provides the accessors for pt, eta, phi, and m. That then
    /// allows to specialize it for different particle types which may
    /// have different implementations of the pt, eta, phi, and m
    /// accessors. Particularly m is different for each particle, but some
    /// particles may also vary other implementations, e.g. calorimeter
    /// eta for electrons and photons, or dressed properties for jets.

    template<typename CoreAccessors>
    class FullMomentumAccessorsPtEtaPhiM : public CoreAccessors
    {
    public:
      using CI = CoreAccessors::CI;
      using CM = typename CoreAccessors::CM;

      using CoreAccessors::CoreAccessors;

      double e (ObjectId<CI,CM> object) const
      {
        const double myPt = this->pt (object);
        const double myEta = this->eta (object);
        const double myM = this->m (object);

        // not reading phi, not part of the energy calculation
        const ROOT::Math::LorentzVector<ROOT::Math::PtEtaPhiM4D<double>> myP4 {myPt, myEta, 0, myM};
        return myP4.energy();
      }

      double rapidity (ObjectId<CI,CM> object) const
      {
        const double myEta = this->eta(object);
        const double myM = this->m(object);
        if (myM == 0)
          return myEta; // for massless particles, rapidity is the same as eta
        const double myPt = this->pt(object);

        // not reading phi, not part of the rapidity calculation
        const ROOT::Math::LorentzVector<ROOT::Math::PtEtaPhiM4D<double>> myP4 {myPt, myEta, 0, myM};
        return myP4.Rapidity();
      }

      /// the cartesian components, calculated the same way as `Px()` etc.
      /// of a PtEtaPhiM four-vector
      double px (ObjectId<CI,CM> object) const {
        return this->pt (object) * std::cos (this->phi (object)); }
      double py (ObjectId<CI,CM> object) const {
        return this->pt (object) * std::sin (this->phi (object)); }
      double pz (ObjectId<CI,CM> object) const {
        return this->pt (object) * std::sinh (this->eta (object)); }

      /// the full four-momentum, as a PtEtaPhiM four-vector
      ROOT::Math::PtEtaPhiMVector jetP4 (ObjectId<CI,CM> object) const {
        return ROOT::Math::PtEtaPhiMVector (this->pt (object), this->eta (object), this->phi (object), this->m (object)); }
    };



    /// generic columnar momentum accessors that use a px, py, pz, e
    /// representation underneath
    ///
    /// This is the equivalent of @ref FullMomentumAccessorsPtEtaPhiM for
    /// particles that store their momentum in cartesian coordinates
    /// (e.g. truth particles).  The derived quantities are calculated
    /// the same way as in `xAOD::TruthParticle_v1` (bit-identical).  The mass is not
    /// derived here, it has to be provided by the core accessors (truth
    /// particles store it separately).

    template<typename CoreAccessors>
    class FullMomentumAccessorsPxPyPzE : public CoreAccessors
    {
    public:
      using CI = CoreAccessors::CI;
      using CM = typename CoreAccessors::CM;

      using CoreAccessors::CoreAccessors;

      double pt (ObjectId<CI,CM> object) const
      {
        const double myPx = this->px (object);
        const double myPy = this->py (object);
        return std::sqrt (myPx * myPx + myPy * myPy);
      }

      // the following replicate the formulas of the `PxPyPzE4D`
      // four-vector used by `TruthParticle_v1`, but only read the
      // components that are actually needed (which matters in xAOD
      // mode, where each read is a separate aux-store lookup)

      double eta (ObjectId<CI,CM> object) const {
        return ROOT::Math::Impl::Eta_FromRhoZ (pt (object), double (this->pz (object))); }

      double phi (ObjectId<CI,CM> object) const
      {
        const double myPx = this->px (object);
        const double myPy = this->py (object);
        return (myPx == 0.0 && myPy == 0.0) ? 0 : std::atan2 (myPy, myPx);
      }

      double rapidity (ObjectId<CI,CM> object) const
      {
        const double myE = this->e (object);
        const double myPz = this->pz (object);
        return 0.5 * std::log ((myE + myPz) / (myE - myPz));
      }

      /// the full four-momentum, converted to a PtEtaPhiM four-vector
      /// (using the derived pt, eta, phi and the stored mass)
      ROOT::Math::PtEtaPhiMVector jetP4 (ObjectId<CI,CM> object) const {
        return ROOT::Math::PtEtaPhiMVector (pt (object), eta (object), phi (object), this->m (object)); }
    };



    /// a core momentum accessor that reads pt, eta, phi from the file
    template<ContainerIdConcept CIVal,typename CMVal>
    struct CoreMomentumAccessorsPtEtaPhi
    {
      using CI = CIVal;
      using CM = CMVal;

      ColumnAccessor<CI,RetypeColumn<double,float>,CM> pt;
      ColumnAccessor<CI,RetypeColumn<double,float>,CM> eta;
      ColumnAccessor<CI,RetypeColumn<double,float>,CM> phi;

      CoreMomentumAccessorsPtEtaPhi (ColumnarTool<CM>& columnarTool)
        : pt (columnarTool, "pt"), eta (columnarTool, "eta"), phi (columnarTool, "phi")
      {}

      /// a constructor that uses a prefix for the variables (used for jets)
      ///
      /// The options get applied to each of the columns.  If
      /// `isOptional` is set, the user has to check @ref isAvailable
      /// before using them.  Setting `replacesColumn` is not allowed, as
      /// it can't apply to all columns at once.
      CoreMomentumAccessorsPtEtaPhi (ColumnarTool<CM>& columnarTool, const std::string& prefix, const ColumnAccessorOptions& options = {})
        : pt (columnarTool, prefix + "pt", checkOptions (options)),
          eta (columnarTool, prefix + "eta", ColumnAccessorOptions (options)),
          phi (columnarTool, prefix + "phi", ColumnAccessorOptions (options))
      {}

      /// check that the options can be applied to all the columns, and
      /// return a copy of them
      static ColumnAccessorOptions checkOptions (const ColumnAccessorOptions& options)
      {
        if (!options.replacesColumn.empty())
          throw std::logic_error ("momentum accessors don't support replacesColumn: " + options.replacesColumn);
        return options;
      }

      bool isAvailable (ObjectId<CI,CM> object) const {
        return pt.isAvailable (object) && eta.isAvailable (object) && phi.isAvailable (object); }
    };

    /// a core momentum accessor that reads pt, eta, phi, and m from the file
    template<ContainerIdConcept CI, ColumnarModeConcept CM> struct CoreMomentumAccessorsPtEtaPhiReadM
      : CoreMomentumAccessorsPtEtaPhi<CI,CM>
    {
      ColumnAccessor<CI,RetypeColumn<double,float>,CM> m;

      CoreMomentumAccessorsPtEtaPhiReadM (ColumnarTool<CM>& columnarTool)
        : CoreMomentumAccessorsPtEtaPhi<CI,CM> (columnarTool), m (columnarTool, "m")
      {}

      CoreMomentumAccessorsPtEtaPhiReadM (ColumnarTool<CM>& columnarTool, const std::string& prefix, const ColumnAccessorOptions& options = {})
        : CoreMomentumAccessorsPtEtaPhi<CI,CM> (columnarTool, prefix, options), m (columnarTool, prefix + "m", ColumnAccessorOptions (options))
      {}

      bool isAvailable (ObjectId<CI,CM> object) const {
        return CoreMomentumAccessorsPtEtaPhi<CI,CM>::isAvailable (object) && m.isAvailable (object); }
    };

    /// a core momentum accessor that reads pt, eta, phi from the file, but
    /// uses a fixed value for m
    template<ContainerIdConcept CI, ColumnarModeConcept CM>
    struct CoreMomentumAccessorsPtEtaPhiFixedM : CoreMomentumAccessorsPtEtaPhi<CI,CM>
    {
      double mValue = 0;

      double m (ObjectId<CI,CM> /*object*/) const noexcept {
        return mValue; }

      CoreMomentumAccessorsPtEtaPhiFixedM (ColumnarTool<CM>& columnarTool, double val_mValue)
        : CoreMomentumAccessorsPtEtaPhi<CI,CM> (columnarTool), mValue (val_mValue)
      {}
    };


    /// a core momentum accessor that reads px, py, pz, e, and m from
    /// the file (e.g. for truth particles)
    template<ContainerIdConcept CIVal,typename CMVal>
    struct CoreMomentumAccessorsPxPyPzEm
    {
      using CI = CIVal;
      using CM = CMVal;

      ColumnAccessor<CI,RetypeColumn<double,float>,CM> px;
      ColumnAccessor<CI,RetypeColumn<double,float>,CM> py;
      ColumnAccessor<CI,RetypeColumn<double,float>,CM> pz;
      ColumnAccessor<CI,RetypeColumn<double,float>,CM> e;
      ColumnAccessor<CI,RetypeColumn<double,float>,CM> m;

      CoreMomentumAccessorsPxPyPzEm (ColumnarTool<CM>& columnarTool)
        : px (columnarTool, "px"), py (columnarTool, "py"), pz (columnarTool, "pz"),
          e (columnarTool, "e"), m (columnarTool, "m")
      {}

      /// a constructor that uses a prefix for the variables
      ///
      /// The options get applied to each of the columns.  If
      /// `isOptional` is set, the user has to check @ref isAvailable
      /// before using them.  Setting `replacesColumn` is not allowed, as
      /// it can't apply to all columns at once.
      CoreMomentumAccessorsPxPyPzEm (ColumnarTool<CM>& columnarTool, const std::string& prefix, const ColumnAccessorOptions& options = {})
        : px (columnarTool, prefix + "px", CoreMomentumAccessorsPtEtaPhi<CI,CM>::checkOptions (options)),
          py (columnarTool, prefix + "py", ColumnAccessorOptions (options)),
          pz (columnarTool, prefix + "pz", ColumnAccessorOptions (options)),
          e (columnarTool, prefix + "e", ColumnAccessorOptions (options)),
          m (columnarTool, prefix + "m", ColumnAccessorOptions (options))
      {}

      bool isAvailable (ObjectId<CI,CM> object) const {
        return px.isAvailable (object) && py.isAvailable (object) && pz.isAvailable (object) && e.isAvailable (object) && m.isAvailable (object); }
    };


    /// a virtual interface for columnar momentum accessors
    ///
    /// This needs to be specialized for the different container IDs,
    /// because the columnar accessors need to be specialized for a
    /// specific container. I may put in some effort to avoid
    /// specializing this for each container ID, but that would need a
    /// serious extension of the underlying infrastructure. So for now
    /// this is the way to go.
    template<ContainerIdConcept CI, ColumnarModeConcept CM = ColumnarMode>
    class IMomentumAccessors
    {
    public:
      virtual ~IMomentumAccessors () = default;

      virtual double pt (ObjectId<CI,CM> object) const = 0;
      virtual double eta (ObjectId<CI,CM> object) const = 0;
      virtual double phi (ObjectId<CI,CM> object) const = 0;
      virtual double m (ObjectId<CI,CM> object) const = 0;
      virtual double e (ObjectId<CI,CM> object) const = 0;
      virtual double rapidity (ObjectId<CI,CM> object) const = 0;
      virtual double px (ObjectId<CI,CM> object) const = 0;
      virtual double py (ObjectId<CI,CM> object) const = 0;
      virtual double pz (ObjectId<CI,CM> object) const = 0;
      virtual ROOT::Math::PtEtaPhiMVector jetP4 (ObjectId<CI,CM> object) const = 0;

      /// whether all the underlying columns are available for the
      /// given object (always true unless the accessors were configured
      /// with optional columns)
      virtual bool isAvailable (ObjectId<CI,CM> object) const = 0;
    };

    /// the implementation of @ref IMomentumAccessors that wraps a static
    /// accessor class
    template<typename CoreAccessors>
    class MomentumAccessorsImp : public IMomentumAccessors<typename CoreAccessors::CI,typename CoreAccessors::CM>
    {
    public:
      using CI = CoreAccessors::CI;
      using CM = typename CoreAccessors::CM;

      template<typename... Args>
      MomentumAccessorsImp (Args&&... args)
        : m_coreAccessors (std::forward<Args> (args)...) {}

      virtual double pt (ObjectId<CI,CM> object) const override {
        return m_coreAccessors.pt (object); }
      virtual double eta (ObjectId<CI,CM> object) const override {
        return m_coreAccessors.eta (object); }
      virtual double phi (ObjectId<CI,CM> object) const override {
        return m_coreAccessors.phi (object); }
      virtual double m (ObjectId<CI,CM> object) const override  {
        return m_coreAccessors.m (object); }
      virtual double e (ObjectId<CI,CM> object) const override {
        return m_coreAccessors.e (object); }
      virtual double rapidity (ObjectId<CI,CM> object) const override {
        return m_coreAccessors.rapidity (object); }
      virtual double px (ObjectId<CI,CM> object) const override {
        return m_coreAccessors.px (object); }
      virtual double py (ObjectId<CI,CM> object) const override {
        return m_coreAccessors.py (object); }
      virtual double pz (ObjectId<CI,CM> object) const override {
        return m_coreAccessors.pz (object); }
      virtual ROOT::Math::PtEtaPhiMVector jetP4 (ObjectId<CI,CM> object) const override {
        return m_coreAccessors.jetP4 (object); }
      virtual bool isAvailable (ObjectId<CI,CM> object) const override {
        return m_coreAccessors.isAvailable (object); }

    private:
      CoreAccessors m_coreAccessors;
    };
  }

  /// a handle to hold a @ref IMomentumAccessors object
  ///
  /// In principle the user could also hold a (smart) pointer to the
  /// underlying `IMomentumAccessors`, but having it in a class like
  /// this allows some refactoring in the future.  Currently the
  /// expectation is that momentum accessors will not be widely used,
  /// but if it is I can then refactor this class without affecting the
  /// users.
  ///
  /// The implementation of this is essentially this is a variation on a
  /// type-erased interface. There are a number of variations and
  /// optimizations that could be done here. Most notably if one tried
  /// hard enough one could probably avoid the `ContainerId` template
  /// parameter for the virtual interface, which would cut down on the
  /// code bloat. However that would need some infrastructure support
  /// which is not available (as of 24 Jul 25).
  ///
  /// I'm not quite clear whether it would be a good idea to hide the
  /// underlying momentum accessors 
  ///
  /// Note that this is also always guaranteed to be valid, defaulting
  /// to the `IParticle` implementation (which is not available in
  /// columnar mode).

  template<ContainerIdConcept CI, ColumnarModeConcept CM = ColumnarMode>
  class MomentumAccessors final
  {
  public:

    MomentumAccessors () noexcept
    {
      reset (std::in_place_type<Detail::MomentumAccessorsIParticle<CI,CM>>);
    }

    template<typename MyMomentumAccessors,typename... Args>
    MomentumAccessors (std::in_place_type_t<MyMomentumAccessors>, Args&&... args)
    {
      reset (std::in_place_type<MyMomentumAccessors>, std::forward<Args> (args)...);
    }

    template<typename MyMomentumAccessors,typename... Args>
    void reset (std::in_place_type_t<MyMomentumAccessors>, Args&&... args)
    {
      m_accessors = std::make_shared<Detail::MomentumAccessorsImp<MyMomentumAccessors>> (std::forward<Args> (args)...);
    }

    /// the various momentum accessors
    [[nodiscard]] double pt (ObjectId<CI,CM> object) const {
      return m_accessors->pt (object); }
    [[nodiscard]] double eta (ObjectId<CI,CM> object) const {
      return m_accessors->eta (object); }
    [[nodiscard]] double phi (ObjectId<CI,CM> object) const {
      return m_accessors->phi (object); }
    [[nodiscard]] double m (ObjectId<CI,CM> object) const {
      return m_accessors->m (object); }
    [[nodiscard]] double e (ObjectId<CI,CM> object) const {
      return m_accessors->e (object); }
    [[nodiscard]] double rapidity (ObjectId<CI,CM> object) const {
      return m_accessors->rapidity (object); }

    /// @brief the full four-momentum as a PtEtaPhiM four-vector
    ///
    /// The name and return type follow `xAOD::Jet::jetP4()` (the type
    /// is the same as `xAOD::JetFourMom_t`), and for jets this gives
    /// the same result as `jetP4()` for the corresponding scale.  It is
    /// available for all object types though, and always returns a
    /// PtEtaPhiM four-vector, independent of the underlying momentum
    /// representation.
    [[nodiscard]] ROOT::Math::PtEtaPhiMVector jetP4 (ObjectId<CI,CM> object) const {
      return m_accessors->jetP4 (object); }

    /// @brief the cartesian momentum components
    ///
    /// These come from the underlying momentum representation: for a
    /// pt, eta, phi representation they are calculated (in double
    /// precision) the same as `p4().Px()` etc.  would for a PtEtaPhiM
    /// four-vector, for a px, py, pz, e representation they are read
    /// directly.  They get returned as float, following the xAOD
    /// classes that provide them (`Jet_v1` and `TruthParticle_v1`),
    /// which matters for tools that need to reproduce the xAOD results
    /// exactly (e.g. the MET tools).
    [[nodiscard]] float px (ObjectId<CI,CM> object) const {
      return m_accessors->px (object); }
    [[nodiscard]] float py (ObjectId<CI,CM> object) const {
      return m_accessors->py (object); }
    [[nodiscard]] float pz (ObjectId<CI,CM> object) const {
      return m_accessors->pz (object); }

    /// @brief whether the momentum is available for the given object
    ///
    /// This is always true, unless the accessors were configured with
    /// optional columns (e.g. via @ref resetJetScale), in which case
    /// this checks that all of the underlying columns are present.
    [[nodiscard]] bool isAvailable (ObjectId<CI,CM> object) const {
      return m_accessors->isAvailable (object); }

  private:

    /// the underlying accessors, which default to the `xAOD::IParticle`
    /// accessors in case they are not overridden
    std::shared_ptr<const Detail::IMomentumAccessors<CI,CM>> m_accessors;
  };

  /// reset the dynamic momentum accessors to various default implementations
  ///
  /// These are convenience functions to avoid the user having to know
  /// how a specific particle type is implemented. I decided to make
  /// them standalone functions, as that makes it seamless to define
  /// further specializations if needed in other packages. In particular
  /// tracking momentum accessors need some enums from xAODTracking for
  /// the xAOD hypothesis, which I don't want to include here.
  template<ContainerIdConcept CI, ColumnarModeConcept CM>
  void resetIParticle (MomentumAccessors<CI,CM>& accessors) {
    accessors.reset (std::in_place_type<Detail::MomentumAccessorsIParticle<CI,CM>>); }
  template<ContainerIdConcept CI, ColumnarModeConcept CM>
  void resetPtEtaPhiReadM (MomentumAccessors<CI,CM>& accessors, ColumnarTool<CM>& columnarTool) {
    accessors.reset (std::in_place_type<Detail::FullMomentumAccessorsPtEtaPhiM<Detail::CoreMomentumAccessorsPtEtaPhiReadM<CI,CM>>>, columnarTool); }
  template<ContainerIdConcept CI, ColumnarModeConcept CM>
  void resetPtEtaPhiFixedM (MomentumAccessors<CI,CM>& accessors, ColumnarTool<CM>& columnarTool, double mValue) {
    accessors.reset (std::in_place_type<Detail::FullMomentumAccessorsPtEtaPhiM<Detail::CoreMomentumAccessorsPtEtaPhiFixedM<CI,CM>>>, columnarTool, mValue); }
  /// @brief reset to a px, py, pz, e representation (plus a stored
  /// mass), i.e. the columns with the given prefix
  ///
  /// The options get applied to each of the five columns, as for @ref
  /// resetJetScale.
  template<ContainerIdConcept CI, ColumnarModeConcept CM>
  void resetPxPyPzEm (MomentumAccessors<CI,CM>& accessors, ColumnarTool<CM>& columnarTool, const std::string& prefix = "", const ColumnAccessorOptions& options = {}) {
    accessors.reset (std::in_place_type<Detail::FullMomentumAccessorsPxPyPzE<Detail::CoreMomentumAccessorsPxPyPzEm<CI,CM>>>, columnarTool, prefix, options); }
  template<ContainerIdConcept CI, ColumnarModeConcept CM>
  void resetJet (MomentumAccessors<CI,CM>& accessors, ColumnarTool<CM>& columnarTool) {
    resetPtEtaPhiReadM (accessors, columnarTool); }
  /// @brief reset to a jet momentum scale (signal state), i.e. the
  /// pt, eta, phi, m columns with the given prefix, e.g.
  /// `JetJMSScaleMomentumCalo_`
  ///
  /// The options get applied to each of the four columns, e.g. with
  /// `{.isOptional = true}` the columns are declared as optional and
  /// the user has to check `isAvailable` before reading the momentum.
  /// Setting `replacesColumn` is not allowed.
  template<ContainerIdConcept CI, ColumnarModeConcept CM>
  void resetJetScale (MomentumAccessors<CI,CM>& accessors, ColumnarTool<CM>& columnarTool, const std::string& prefix, const ColumnAccessorOptions& options = {}) {
    accessors.reset (std::in_place_type<Detail::FullMomentumAccessorsPtEtaPhiM<Detail::CoreMomentumAccessorsPtEtaPhiReadM<CI,CM>>>, columnarTool, prefix, options); }
  template<ContainerIdConcept CI, ColumnarModeConcept CM>
  void resetJetConstituentScale (MomentumAccessors<CI,CM>& accessors, ColumnarTool<CM>& columnarTool, const std::string& prefix = "JetConstitScaleMomentum_") {
    resetJetScale (accessors, columnarTool, prefix); }
  template<ContainerIdConcept CI, ColumnarModeConcept CM>
  void resetElectron (MomentumAccessors<CI,CM>& accessors, ColumnarTool<CM>& columnarTool) {
    resetPtEtaPhiFixedM (accessors, columnarTool, ParticleConstants::electronMassInMeV); }
  template<ContainerIdConcept CI, ColumnarModeConcept CM>
  void resetPhoton (MomentumAccessors<CI,CM>& accessors, ColumnarTool<CM>& columnarTool) {
    resetPtEtaPhiFixedM (accessors, columnarTool, ParticleConstants::photonMassInMeV); }
  template<ContainerIdConcept CI, ColumnarModeConcept CM>
  void resetEgamma (MomentumAccessors<CI,CM>& accessors, ColumnarTool<CM>& columnarTool) {
    resetPtEtaPhiReadM (accessors, columnarTool); }
  template<ContainerIdConcept CI, ColumnarModeConcept CM>
  void resetMuon (MomentumAccessors<CI,CM>& accessors, ColumnarTool<CM>& columnarTool) {
    resetPtEtaPhiFixedM (accessors, columnarTool, ParticleConstants::muonMassInMeV); }
  template<ContainerIdConcept CI, ColumnarModeConcept CM>
  void resetTau (MomentumAccessors<CI,CM>& accessors, ColumnarTool<CM>& columnarTool) {
    resetPtEtaPhiReadM (accessors, columnarTool); }

  template<ContainerIdConcept CI, ColumnarModeConcept CM>
  void resetTruthParticle (MomentumAccessors<CI,CM>& accessors, ColumnarTool<CM>& columnarTool) {
    resetPxPyPzEm (accessors, columnarTool); }

  template<ContainerIdConcept CI, ColumnarModeConcept CM>
  void resetObjectType (MomentumAccessors<CI,CM>& accessors, ColumnarTool<CM>& columnarTool, xAODType::ObjectType type)
  {
    switch (type)
    {
      case xAODType::ObjectType::Electron:
        resetElectron (accessors, columnarTool);
        break;
      case xAODType::ObjectType::Photon:
        resetPhoton (accessors, columnarTool);
        break;
      case xAODType::ObjectType::Muon:
        resetMuon (accessors, columnarTool);
        break;
      case xAODType::ObjectType::Tau:
        resetTau (accessors, columnarTool);
        break;
      case xAODType::ObjectType::Jet:
        resetJet (accessors, columnarTool);
        break;
      case xAODType::ObjectType::TruthParticle:
        resetTruthParticle (accessors, columnarTool);
        break;
      default:
        throw std::runtime_error ("Unknown object type for momentum accessors: " + std::to_string(static_cast<unsigned>(type)));
    }
  }
}

#endif