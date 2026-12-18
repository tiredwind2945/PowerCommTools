# PowerComm104 Field Acceptance Checklist

[简体中文](iec104-field-checklist.zh-CN.md)

Use this checklist for acceptance and handoff, not as a list of known defects. The documentation was checked against `80ecc79`; the items below were not executed on site in this round. Prefer synthetic point lists, sanitized offline logs and existing acceptance records. Where communication is needed, use an approved, isolated test environment.

## Implementation and Local Regression Tests

The [IEC 104 module guide](iec104.md) covers indication changes/SOE history, counters (integrated totals), bulk gateway simulation, and per-session troubleshooting. See tests for [indication history](../tests/iec104client/tstiec104eventhistory.cpp), [client troubleshooting](../tests/iec104client/tstiec104triage.cpp), [server troubleshooting](../tests/iec104server/tstiec104servertriage.cpp), and [bulk simulation](../tests/iec104server/tstiec104serversimulation.cpp). These are reproducible implementation and test references, not evidence that the target build passed field acceptance.

## Acceptance Pending

| Scenario | Expected behavior | Evidence to retain |
|---|---|---|
| One point has a GI snapshot, an ordinary change, and a timestamped spontaneous record | Distinguish GI from changes; the latest value does not replace history. Check source timestamps and local processing order; do not treat untimestamped data as SOE. | Same IOA and COT, before/after values, source timestamp, and history export |
| Reference data includes counters TI 15/16/37 | These belong under Counters, not Measurements. Check signed values. If the point list has no name, display the point as unnamed rather than guessing. | Sanitized frame, IOA, signed count, and matching UI row |
| Client lacks evidence, or STARTDT succeeded before a link dropped | Insufficient evidence is not a normal result. A link lost after STARTDT was confirmed must not be treated as an unconfirmed handshake. Check command confirmations and causes separately. | Events, linked frames and troubleshooting result from the same session |
| One session is healthy and another shows no outbound application data | When selecting the affected session, use only its application frames. Other sessions, aggregate connections and link control frames are not substitutes. | Separate exports of both sessions for the same time range |
| Isolated simulator uses a known small list and fixed bulk settings | Check number of changed values, variation and receiver evidence. Distinguish local value updates from peer receipt. Stopping must prevent new simulation rounds. | Settings, list size, before/after comparison, receiver logs and timestamps |

**Limits:** Indication history is bounded per connection in memory and is not kept after exit. Export before handoff and record any evictions. Offline logs and evidence bundles are application-layer records, not PCAPs containing TCP or link-layer headers.

**Sign-off:** Record the version and commit SHA (or package digest), peer model/firmware, point-list revision, observation period, session, evidence files, and result. Mark each item Pass, Fail, or Not Verified; a working connection does not pass the whole checklist.
