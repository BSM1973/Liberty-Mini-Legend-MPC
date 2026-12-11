# TestFlight upload recovery
Central run 48828849204: both distribution profiles passed (including shared
App Group), signed archive and IPA export succeeded. Apple upload rejected
bundle with code 90474: no supported interface orientations. Add explicit
source plist with four orientation strings, both general and iPad-specific,
merged with existing generated app Info.plist. Require actual arrays in built
plist. No change to DSP, AUv3 identity, App Groups, certificates, profiles or
existing Apple credentials. No upload from CI push. The UI still needs
physical rotation and multitasking testing. Apple also warned that iOS 27 SDK
will be required from April 2027; this warning did not cause the failure.
