# VP1 Tracks system

## Collection names and geometry filters

VP1 discovers full `Trk::Track` and `Trk::Segment` collections by their
event-store keys. The standard launcher lists all discovered keys by default.
Use [`vp1 --easy`](../../README.md#track-collection-listing) to apply the
following case-sensitive filters. A matching key is omitted if any of its
required geometry is missing. A key that matches none of the rules stays listed.

| Collection key | Applies to | Required geometry |
| --- | --- | --- |
| Starts with `Converted`, or contains `MBoy`, `Moore`, `Mu`, or `Staco` | Tracks and segments | Muon |
| Contains `Id`, `ID`, `InDet`, or `Inner` | Tracks and segments | Pixel, SCT, and TRT |
| Is exactly `ExtendedTracks`, `ResolvedTracks`, or `Tracks` | Tracks | Pixel, SCT, and TRT |
| Contains `trt`, `TRT`, or `Trt` | Tracks and segments | TRT |

Both modes have the same initial geometry check. VP1 discovers these
collections when at least one of Pixel, SCT, TRT, or Muon geometry is
available. The preset controls the collection list. Enable each collection
you want to draw in the Tracks tab.

## Run 4 examples

| Key in the event store | Athena producer | Effect of geometry-based filtering |
| --- | --- | --- |
| `CombinedITkTracks` | Native Athena ITk tracking | Matches none of the name rules. |
| `CombinedInDetTracks` | ACTS-to-`Trk::Track` conversion of `InDetTrackParticles` in this Run 4 workflow | Contains `InDet`, so it may be hidden with `--easy` when Run 3 Pixel, SCT, or TRT geometry is absent. |

VP1 displays either key as written. `InDetTrackParticles` itself is an
xAOD track-particle collection and has its own entry and drawing settings.

## Selecting SQLite geometry for detailed tracks

When opening an ESD reconstructed with SQLite geometry, launch VP1 with
the same database. Full `Trk::Track` collections such as `CombinedMuonTracks`
can require the matching geometry when their measurements are read from
the ESD. See the [SQLite geometry options and Muon R4 example](../../README.md#selecting-sqlite-geometry).

For Run 4 SQLite geometry, VP1 uses the `MuonR4` detector manager to find
the stations associated with muon hits on detailed tracks. In 3D Cocktail,
enable the relevant muon geometry groups in **Geo**, leave automatic chamber
selection enabled, and select `CombinedMuonTracks` in **Tracks**. Geometry
then shows the touched stations within the enabled groups. This requires an
ESD that contains the full `CombinedMuonTracks` collection.
