# PowerComm61850 Field Acceptance Checklist

**English** · [简体中文](iec61850-field-checklist.zh-CN.md)

Use this checklist for a specific tool build, set of models, and set of devices. It does not carry forward issue rankings from earlier reviews. The documentation baseline is `80ecc79`; the tests below were not run on site in this review. Start with sanitized SCL and retained evidence. Verify device behavior only in an authorized, isolated environment. Do not disable interlocks or change operational equipment to obtain a passing result.

## Implemented features and local regression tests

The [client guide](iec61850client.md) and [server guide](iec61850server.md) describe point tables, model units and enumerations, device quality and timestamps, report history and export, and cancellation after selection. These are implemented features, not backlog items. See the [report-member mapping](../tests/iec61850/tstiec61850reportmapping.cpp), [client](../tests/iec61850/tstiec61850clientcontroller.cpp), and [server](../tests/iec61850/tstiec61850servercontroller.cpp) tests. Implementation and local tests do not establish interoperability with a vendor's equipment.

## Acceptance to be performed

| Condition | Expected observation | Evidence to retain |
|---|---|---|
| Select sanitized SCL from two or three different vendors, including scalar and structured setpoints and nested objects | Cross-check counts for indications, measurements, controls, and setpoints, full object references, engineering units and scaling, and enum labels against the model. Do not fabricate missing definitions. | SCL version or fingerprint, sample object references, rows with differences |
| Include examples with valid, abnormal, and missing device quality or timestamps | Check the value, q, t, and local receipt time separately. If data is absent or unreadable, the UI does not present unknown quality as good or substitute a source timestamp. | Raw values and quality bits, device time, comparison with the display |
| Compare report members with references, without references, and with structure mismatches | Match eligible members to SCL. Retain unmatched members in report entries with a reason, without guessing their destination. | RCB, dataset, member reference, mapping outcome |
| Compare high-rate reports, sessions before and after reconnect, and exports over an agreed interval | Verify the input against the displayed and exported scope, readability, and responsiveness. A new association does not include reports from the previous device. Confirm the receiving team's export-format needs. | Input rate, observation interval, counts, sample export, gaps |
| Nested control objects or select/cancel semantics need acceptance | Check complete references, control model, and responses. Do not equate request acceptance with execution. Record vendor return reasons and mark unauthorized operations as not tested. | De-identified test object, return code, independent readback |
| Device limits simultaneous associations or reconnection frequency | Check the allowable scope in vendor documentation and approved logs. Distinguish local state, remote rejection, and a successful association. Do not generalize from one reconnect. | Model and firmware, allowed limits, session times and outcomes |

**Known limitation:** When data-reference is absent, Core does not currently provide a reliable inclusion index to align with dataset positions. The tool cannot guess those positions to populate the point table; retaining unmapped entries is expected. Note missing timestamps, out-of-window evidence, and unverifiable results at handoff.

**Sign-off record:** Record the product version and SHA or package checksum, device model and firmware, SCL checksum, test role, evidence files, and a Pass / Fail / Not tested result for each item.
