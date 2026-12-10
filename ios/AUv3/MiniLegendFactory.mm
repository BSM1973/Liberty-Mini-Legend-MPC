#import "MiniLegendFactory.h"
#import "MiniLegendAudioUnit.h"
#import "MiniLegendAU-Swift.h"
#import <os/log.h>

@implementation MiniLegendFactory {
    AUAudioUnit* _editorUnit;
    UIViewController* _editor;
}
- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = [UIColor colorWithWhite:0.09 alpha:1];
    [self connectEditorIfReady];
}
- (void)connectEditorIfReady {
    NSAssert([NSThread isMainThread], @"UI must be installed on main");
    if (!self.isViewLoaded) return;
    AUAudioUnit* unit;
    @synchronized(self) { unit = _editorUnit; }
    if (!unit || _editor) return;
    UIViewController* controller = [MLNativeEditor makeControllerWithUnit:unit];
    if (!controller) return;
    [self addChildViewController:controller];
    controller.view.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:controller.view];
    [NSLayoutConstraint activateConstraints:@[
        [controller.view.leadingAnchor constraintEqualToAnchor:self.view.leadingAnchor],
        [controller.view.trailingAnchor constraintEqualToAnchor:self.view.trailingAnchor],
        [controller.view.topAnchor constraintEqualToAnchor:self.view.topAnchor],
        [controller.view.bottomAnchor constraintEqualToAnchor:self.view.bottomAnchor]
    ]];
    [controller didMoveToParentViewController:self];
    self.preferredContentSize = CGSizeMake(680,520);
    _editor = controller;
    os_log(OS_LOG_DEFAULT, "MiniLegendFactory native editor attached");
}
- (AUAudioUnit*)createAudioUnitWithComponentDescription:(AudioComponentDescription)description
                                                  error:(NSError**)error {
    os_log(OS_LOG_DEFAULT, "MiniLegendFactory createAudioUnit");
    @try {
        AUAudioUnit* unit;
        @synchronized(self) {
            if (_editorUnit) return _editorUnit;
            unit = [[MiniLegendAudioUnit alloc] initWithComponentDescription:description options:0 error:error];
            _editorUnit = unit;
        }
        os_log(OS_LOG_DEFAULT, "MiniLegendFactory initialization result: %{public}d", unit != nil);
        if (!unit && error && *error)
            os_log_error(OS_LOG_DEFAULT, "MiniLegendFactory initialization failed: %{public}@", *error);
        if (unit) {
            __weak MiniLegendFactory* weakSelf = self;
            dispatch_async(dispatch_get_main_queue(), ^{ [weakSelf connectEditorIfReady]; });
        }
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
