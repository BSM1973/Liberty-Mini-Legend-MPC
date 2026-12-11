# Release architecture check recovery
Run 48789931941: six green jobs, device build failed at lipo -verify_arch.
Move input binary before -verify_arch arm64, whose trailing arguments are
architecture names. Use Xcode's lipo via xcrun. Verify both app and extension;
retain all bundle metadata checks, all seven jobs and unsigned Release build.
No change to engine, application features, component identity, signing or
MPC main. Qualification pending the new run.
