# v0.1.2.5.2 candidate — Factory preset browser
Green baseline ca279b7861ecbff57e0e4eee9e16bca830e5ec01, run 48301702928.
SwiftUI diagnostic containing-app sheet uses the actual AU factoryPresets
and currentPreset APIs, not copied sound data. Original index order and
eleven family counts are mapped from MiniLegend.cpp; Init is separate.
Accent/case insensitive search, category chips, result count and current
selection. Native UI test exercises 201 entries, 40 basses, name search,
actual preset selection, reopening and zero results. No changes to DSP.
This is the containing application's browser, not yet the embedded AUv3
view controller or final vintage interface. Audio must be stopped for
immediate preset changes. Favorites, user preset persistence, A/B and
fullState are future phases. No physical iPhone/iPad layout qualification.
Nine parallel CI jobs. MPC main unchanged.
