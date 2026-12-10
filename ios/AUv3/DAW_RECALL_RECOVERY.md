# DAW document recall recovery
Run 48494250489: 14/15 jobs passed. simulator-8 first UI test timed out
at RegistrationUITests.swift:68 with status Searching. The seven subsequent
tests passed, including the native document roundtrip. Root cause of the
missing initial callback is not established by the available logs.
Recovery candidate: discovery and AU validation run off UI thread, bounded
18 second watchdog, one retry of the same out-of-process component on
timeout, stale completion token rejection, explicit failure after second
timeout. No fallback to in-process, no skipped assertions, no increased UI
test timeouts. All 15 jobs retained. DSP, preset state and MPC untouched.
A successful retry is a recovered initialization, not proof that the original
system stall was eliminated. Review logs for retry counts.
