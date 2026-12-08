# AUv3 registration recovery v0.1.2.1
Run 48136694428: device build passed; simulator discovered the extension,
but out-of-process instantiation failed with OSStatus 4097. Compiler
reported missing NSExtensionRequestHandling conformance on MiniLegendFactory.
Candidate implements beginRequestWithExtensionContext: and adds lifecycle
logging plus simulator system/crash diagnostics. The warning is concrete;
the causal link to the XPC error is not proven until retest. No fallback
to in-process registration, no relaxed assertions, no change to DSP.
Both device and simulator jobs must pass before MIDI promotion.