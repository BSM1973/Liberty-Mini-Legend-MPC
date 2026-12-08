#import "MiniLegendFactory.h"
#import "MiniLegendAudioUnit.h"
@implementation MiniLegendFactory
- (AUAudioUnit*)createAudioUnitWithComponentDescription:(AudioComponentDescription)description
                                                  error:(NSError**)error {
    return [[MiniLegendAudioUnit alloc] initWithComponentDescription:description options:0 error:error];
}
@end
