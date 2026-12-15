# VP1 Tracks system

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
