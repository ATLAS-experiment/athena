<!-- Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration -->

# Tracking geometry in VP1

In **3DCocktail → TrkGeo**, check the tracking geometry conditions key
(default `AtlasTrackingGeometry`) and click **Retrieve**. Enable the volumes,
layers or surfaces you want to inspect in the available detector categories.

## Clipping the geometry

Open **Display Options** and enable **Clip Plane**. Choose one plane through
the origin. Hover over **Clip Plane** for a reminder of which half is hidden.

| Plane | Visible region | View |
| --- | --- | --- |
| YZ (default) | X ≥ 0 | Longitudinal cut along the beam |
| XZ | Y ≥ 0 | Longitudinal cut along the beam |
| XY | Z ≥ 0 | Transverse cut across the beam |

The cut applies to the Inner Detector, Calorimeter and Muon Spectrometer
in TrkGeo. Switching planes leaves the detector orientation, camera and other
systems unchanged. Clear **Clip Plane** to see both halves again.

For orientation, turn on the [coordinate axis labels](../VP1GuideLineSystems/README.md).
Each arrow points toward the positive side of its axis.

## Muon supports and services

Under **Muon Spectrometer → Inert Material**, select **Feet → Envelopes**
to isolate the feet. Geo selects the `Feet` assembly. TrkGeo also recognises
its individual plates, struts and girders because the tracking geometry
builder can store them without the parent name.

**Other volumes** collects detached muon volumes that have no matching
category, including unclassified services and supports. Use **Envelopes**
to inspect their outlines or **DenseVols/Layers** to see the material inside.
Each control is enabled only when the retrieved geometry contains matching
objects.

If categories are empty despite configured detector geometry, the yellow
notice lists their names. Select the notice text and press **Ctrl+C** to
include it in a problem report. **Save retrieval report** provides the full
geometry inventory.
