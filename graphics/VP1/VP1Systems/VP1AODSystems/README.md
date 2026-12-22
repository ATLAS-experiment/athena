# VP1 Analysis system

Analysis draws xAOD objects. In **Extrapolate from 1st parameter** mode, the
track-particle display starts from the perigee using the same configured
Athena tool and single-parameter path sampler as Tracks. If that fails,
Analysis tries the optional extrapolation engine configured by
`VP1.UseLegacyAnalysisExtrapolation=True`. It then falls back to the stored
parameters or a 10 cm direction segment. **Use existing track parameters**
uses those last two drawing methods directly.

See the [VP1 README](../../README.md#drawing-xaod-tracks) for launcher and
ComponentAccumulator examples. The `VP1AlgConfig` CTest checks the legacy
engine opt-in. The `TrackDisplay` CTest checks track drawing when neither
engine is configured.

For the full track and segment collection list and the `--easy` preset,
see the [Tracks system README](../VP1TrackSystems/README.md).
