# File Browser: Compare SCL Revisions

**English** · [简体中文](sclcomparison.zh-CN.md)

1. Open two SCL files (SCD, ICD, CID, or SSD) in the standalone File Browser.
2. In the older revision's tab, choose **Compare Versions**, verify which file is old and which is new, then choose **Compare**. Comparison uses the loaded snapshots. If another program modifies either file, reload both files first.
3. Review added, removed, changed, and duplicate identities that could not be matched. Use the old or new revision's locate action to jump to the corresponding model-tree node. An attribute resolves to its containing data object. Duplicate identities are neither matched nor located by guesswork; an addition or removal cannot be located on a side where the object does not exist.
4. Comparison does not write or overwrite files and does not connect to devices.

Scope: IEDs; access points; parsed communication subnets and IP addresses, masks, gateways, and MAC addresses; data objects and attributes (reference, FC, type, CDC, unit, description, enums); datasets and their members and counts; and report names, types, RptID, datasets, triggers, optional fields, buffer times, integrity periods, configuration revisions, and instance and indexing settings. A rename appears as a removal and an addition, not a match based on XML line numbers. FCDA order within a dataset affects reporting semantics; a reorder is called out even if membership and counts stay the same. Other XML-only ordering differences are ignored. Comparison does not replace SCL validation or verification against a running IED.
