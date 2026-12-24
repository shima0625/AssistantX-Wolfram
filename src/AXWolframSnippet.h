#import "AXWolframCard.h"
#import <objc/runtime.h>
@interface NSObject (AXAnswerLine) - (void)setImageInverted:(NSURL *)url; @end
typedef id (*AXMaker)(NSString *className);
static id axNewObject(NSString *name) __attribute__((unused));
static id axNewObject(NSString *name) { return [[[NSClassFromString(name) alloc] init] autorelease]; }
// The WolframAlpha card Siri has shipped with since iOS 5 (domain com.apple.ace.answer).
static id axSnippet(NSArray *card, AXMaker make) {
    NSMutableArray *answers = [NSMutableArray array];
    for (NSUInteger i = 0; i + 1 < card.count; i += 2) {
        id line = make(@"SAAnswerObjectLine"), answer = make(@"SAAnswerObject");
        if (!line || !answer) return nil;
        id value = [card objectAtIndex:i + 1];
        BOOL picture = [value isKindOfClass:[NSURL class]];
        if (!picture) [line setValue:value forKey:@"text"];
        // WASnippetController adds every line's image to a set without a nil check,
        // so a line without one would crash SpringBoard. An empty file leaves the text.
        NSURL *image = picture ? value : [NSURL URLWithString:@"file:///dev/null"];
        [line setValue:image forKey:@"image"];
        if ([line respondsToSelector:@selector(setImageInverted:)]) [line setValue:image forKey:@"imageInverted"]; // iOS 7
        [answer setValue:[card objectAtIndex:i] forKey:@"title"];
        [answer setValue:[NSArray arrayWithObject:line] forKey:@"lines"];
        [answers addObject:answer];
    }
    id snippet = answers.count ? make(@"SAAnswerSnippet") : nil;
    [snippet setValue:answers forKey:@"answers"];
    return snippet;
}
