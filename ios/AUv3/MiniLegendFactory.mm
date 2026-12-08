#import "MiniLegendFactory.h"
#import "MiniLegendAudioUnit.h"
#import <os/log.h>

@implementation MiniLegendFactory
- (void)beginRequestWithExtensionContext:(NSExtensionContext*)context {
    // Audio Unit extension requests are completed by the AU host machinery.
    // Do not complete or cancel the extension context here.
    (void)context;
    os_log(OS_LOG_DEFAULT, "MiniLegendFactory beginRequest");
}
- (AUAudioUnit*)createAudioUnitWithComponentDescription:(AudioComponentDescription)description
                                                  error:(NSError**)error {
    os_log(OS_LOG_DEFAULT, "MiniLegendFactory createAudioUnit");
    @try {
        AUAudioUnit* unit = [[MiniLegendAudioUnit alloc] initWithComponentDescription:description options:0 error:error];
        os_log(OS_LOG_DEFAULT, "MiniLegendFactory initialization result: %{public}d", unit != nil);
        if (!unit && error && *error)
            os_log_error(OS_LOG_DEFAULT, "MiniLegendFactory initialization failed: %{public}@", *error);
        return unit;
    } @catch (NSException* exception) {
        os_log_error(OS_LOG_DEFAULT, "MiniLegendFactory exception: %{public}@ %{public}@", exception.name, exception.reason);
        if (error) *error = [NSError errorWithDomain:NSOSStatusErrorDomain
            code:kAudioUnitErr_FailedInitialization
            userInfo:@{NSLocalizedDescriptionKey:exception.reason ?: @"Audio Unit initialization exception"}];
        return nil;
    }
}
@end
