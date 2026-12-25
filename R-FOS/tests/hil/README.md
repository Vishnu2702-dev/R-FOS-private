# Bench acceptance procedure • unexecuted

Status for R-FOS 0.2.0-host: **no HIL run has been performed**. No board, probe, electrical interface, external time reference or calibrated fixture exists in this programme yet. The Python parser and its rejection rules were tested only with synthetic fixtures (`test_screen.py`, 2 tests); this is not HIL evidence. See `docs/HIL-and-Test-Procedures.md` for readiness criteria and the full evidence plan.

No hardware is accessed by this package. Use authorized lab procedures with a qualified test lead, isolated bus and inert load simulators. Disconnect flight actuators and RF transmitters. Independent inhibit, power limits and emergency stop must be verified before tests.

1. Freeze board serial, revision, errata, schematic, parts and harness revisions. Record CPU configuration, ABI, linker map, reset controller, oscillator and memory checks. Confirm executable identity, approved workload, safety limits and acceptance budgets.
2. Calibrate the external time reference against the trace port. Record resolution, drift, trigger offset, wrap handling and uncertainty. Map hardware trace channels to source events. Do not infer CPU timing from host timestamps.
3. Record hardware interrupt assertion to first ISR instruction, ready transition to dispatch, final save to first restored instruction, job entry to completion and release to completion. Collect raw synchronized counters under idle, saturated bus, cold and warm cache, memory scrub and co-runner interference. For the last metric use the relative deadline as budget. Include arrivals during critical sections.
4. Inject approved corrected and uncorrectable errors, missed beats, invalid frames, interrupted update, stale peer, conflicting grants, link loss, sensor failure and independent watchdog expiry. Verify actual inhibits and reset journal before each restart. Stop on lost instrumentation, unexpected output or protection failure.
5. Store raw trace, calibration IDs, immutable image digest, test procedure revision, operator and witness signatures. Export the five metrics to the CSV schema below. Use `python3 -B tests/hil/check_trace.py capture.csv` as a rejection screen. The screen checks row completeness, single board/image/calibration identity, SHA-256 image digest, marker ordering, positive budgets, uncertainty and complete metric coverage. A clean screen still requires review of sample sufficiency, response-time analysis, hazard coverage and margins. Observed maxima alone cannot establish WCET.

```text
board,image_sha256,calibration,run,metric,begin_ns,end_ns,uncertainty_ns,budget_ns
```

Use metric names irq, dispatch, context, execution, response. Store integer nanoseconds after calibration and wrap extension. One board, image and calibration per file. No hardware results distributed.
