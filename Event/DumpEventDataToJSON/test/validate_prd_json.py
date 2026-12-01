#!/usr/bin/env python3
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

"""Validate PRD data produced by a real DumpEventDataToJSON Athena run."""

import json
import pathlib
import sys


REQUIRED_COLLECTIONS = ("PixelClusters", "SCT_Clusters")


def validate_hit(collection: str, index: int, hit: object) -> None:
    assert isinstance(hit, dict), f"{collection}[{index}] is not an object"
    assert set(hit) == {"pos", "id"}, (
        f"{collection}[{index}] fields changed: {sorted(hit)}"
    )
    assert isinstance(hit["pos"], list) and len(hit["pos"]) == 3, (
        f"{collection}[{index}].pos is not a three-vector"
    )
    assert all(isinstance(value, (int, float)) for value in hit["pos"]), (
        f"{collection}[{index}].pos contains a non-numeric value"
    )
    assert isinstance(hit["id"], int), f"{collection}[{index}].id is not an integer"


def main() -> None:
    path = pathlib.Path(sys.argv[1])
    document = json.loads(path.read_text(encoding="utf-8"))
    assert document, "the dumper produced no events"

    event_label, event = next(iter(document.items()))
    assert "event number" in event, f"{event_label}: missing event number"
    assert "run number" in event, f"{event_label}: missing run number"
    assert "Hits" in event, f"{event_label}: missing Hits object"

    hits = event["Hits"]
    for collection in REQUIRED_COLLECTIONS:
        assert collection in hits, f"{event_label}: missing {collection}"
        assert hits[collection], f"{event_label}: {collection} is empty"
        for index, hit in enumerate(hits[collection]):
            validate_hit(collection, index, hit)

    print(
        f"Validated event {event_label}: "
        + ", ".join(
            f"{collection}={len(hits[collection])}"
            for collection in REQUIRED_COLLECTIONS
        )
    )


if __name__ == "__main__":
    main()
