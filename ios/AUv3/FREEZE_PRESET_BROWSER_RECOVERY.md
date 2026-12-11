# Freeze bug fixing — preset browser recovery
Run 48734910761 at 1974df302719f65710ea69094ac9c1df95f029f2: six jobs green,
standard iPhone simulator failed one assertion at RegistrationUITests.swift:138.
Immediately after saving, the counter reported 1 / 201 sons instead of
1 sons utilisateur. The same test subsequently relaunched the application,
found the saved user sound, selected it and verified its name and load status.
This establishes persistence, not the exact cause of the transient count.
After successful save explicitly clear factory/favorites filters, category
and search, then switch to user mode and publish confirmation. UI test waits
for exact saved confirmation and exact required count, verifies the new row
before termination, and retains all relaunch/load assertions. No retry of
save, no weakened assertion, no change to storage or DSP. Full seven-job
qualification remains enabled. Root timing diagnosis and fix require CI.
