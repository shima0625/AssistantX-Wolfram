#import <UIKit/UIKit.h>
@interface PSViewController : UIViewController @end
@interface PSListController : PSViewController { id _specifiers; }
- (id)loadSpecifiersFromPlistName:(NSString *)name target:(id)target;
@end
@interface AXWolframSettingsController : PSListController @end
@implementation AXWolframSettingsController
- (id)specifiers {
    if (!_specifiers) _specifiers = [[self loadSpecifiersFromPlistName:@"Settings" target:self] retain];
    return _specifiers;
}
@end
