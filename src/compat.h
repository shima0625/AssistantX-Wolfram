// The iOS 5.1 SDK does not declare the subscripting methods iOS 6 provides.
#ifdef __OBJC__
#import <Foundation/Foundation.h>
#undef YES
#undef NO
#define YES __objc_yes
#define NO __objc_no
#ifndef NS_ENUM
#define NS_ENUM(type, name) enum name : type name; enum name : type
#endif
@interface NSDictionary (AXSubscript) - (id)objectForKeyedSubscript:(id)key; @end
@interface NSMutableDictionary (AXSubscript) - (void)setObject:(id)object forKeyedSubscript:(id)key; @end
@interface NSArray (AXSubscript) - (id)objectAtIndexedSubscript:(NSUInteger)index; @end
#endif
