# v0.1.2.4.4 candidate
Green baseline 6ec9561485ecf3063316519e8d5ddc45b2b9c668, run 48269641082.
45 configurations and 7200 timed buffers per quantum.
Quantum / median p95 fraction / max p95 fraction / deadline overruns:
16 / 0.060289 / 0.181500 / 1
8 / 0.075156 / 0.170250 / 2
4 / 0.106941 / 0.246750 / 5
1 / 0.224625 / 0.593937 / 4
Default remains 16. Native host tests compare 16 and 8. Shared runners
are not physical device realtime certification. No timing threshold relaxed.
Manual edits use preallocated lock-free last-value mailboxes, drained at
the next valid callback before scheduled host events. Host events at
their sample positions take precedence. Provider reads pending or last
published value. Multiple manual edits within a buffer coalesce by design.
This does not guarantee sample-accurate manual edits, nor validate concurrent
resource allocation or future preset/state restoration. Mailbox stress and
AU host manual cancellation are new tests. No changes to MPC main.
