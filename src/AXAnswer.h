#import "AXJapanese.h"
#import <CoreGraphics/CoreGraphics.h>
#import <ImageIO/ImageIO.h>
#include <pthread.h>
#ifndef AX_IMAGES
#define AX_IMAGES @"/var/mobile/Library/Caches/AssistantXWolfram"
#endif
// Pods of a Full Results API reply: {title, text, image}.
@interface AXPods : NSObject <NSXMLParserDelegate> { @public NSMutableArray *pods; NSMutableDictionary *pod; NSMutableString *text; BOOL success; } @end
@implementation AXPods
- (id)init { if ((self = [super init])) pods = [[NSMutableArray alloc] init]; return self; }
- (void)dealloc { [pods release]; [pod release]; [text release]; [super dealloc]; }
- (void)parser:(NSXMLParser *)p didStartElement:(NSString *)name namespaceURI:(NSString *)u qualifiedName:(NSString *)q attributes:(NSDictionary *)a {
    if ([name isEqual:@"queryresult"]) success = [[a objectForKey:@"success"] isEqual:@"true"];
    else if ([name isEqual:@"pod"]) { [pod release]; pod = [[NSMutableDictionary alloc] init]; [pod setValue:[a objectForKey:@"title"] forKey:@"title"]; }
    else if ([name isEqual:@"img"] && ![pod objectForKey:@"image"]) [pod setValue:[a objectForKey:@"src"] forKey:@"image"];
    else if ([name isEqual:@"plaintext"] && ![pod objectForKey:@"text"]) { [text release]; text = [[NSMutableString alloc] init]; }
}
- (void)parser:(NSXMLParser *)p foundCharacters:(NSString *)s { [text appendString:s]; }
- (void)parser:(NSXMLParser *)p didEndElement:(NSString *)name namespaceURI:(NSString *)u qualifiedName:(NSString *)q {
    if ([name isEqual:@"plaintext"] && text) { [pod setObject:text forKey:@"text"]; [text release]; text = nil; }
    else if ([name isEqual:@"pod"] && pod) { if ([pod objectForKey:@"title"] && ([pod objectForKey:@"image"] || [[pod objectForKey:@"text"] length])) [pods addObject:pod]; [pod release]; pod = nil; }
}
@end
static NSArray *axParsePods(NSData *xml) {
    AXPods *reader = [[[AXPods alloc] init] autorelease];
    NSXMLParser *parser = [[[NSXMLParser alloc] initWithData:xml] autorelease];
    parser.delegate = reader;
    if (![parser parse] || !reader->success || !reader->pods.count) return nil;
    return reader->pods;
}
// Replies are drawn on white. Turn white into transparency so the paper shows through.
static NSURL *axPaperImage(NSData *data, NSUInteger index) {
    CGImageSourceRef source = data ? CGImageSourceCreateWithData((CFDataRef)data, NULL) : NULL;
    CGImageRef image = source ? CGImageSourceCreateImageAtIndex(source, 0, NULL) : NULL;
    if (source) CFRelease(source);
    if (!image) return nil;
    size_t w = CGImageGetWidth(image), h = CGImageGetHeight(image);
    if (w > 560) { h = h * 560 / w; w = 560; } // graphs ignore the width limit
    NSURL *result = nil;
    if (w && h && w <= 2048 && h <= 4096) {
        NSMutableData *pixels = [NSMutableData dataWithLength:w * h * 4];
        CGColorSpaceRef rgb = CGColorSpaceCreateDeviceRGB();
        CGContextRef c = CGBitmapContextCreate(pixels.mutableBytes, w, h, 8, w * 4, rgb, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
        CGContextSetInterpolationQuality(c, kCGInterpolationHigh);
        CGContextSetRGBFillColor(c, 1, 1, 1, 1); CGContextFillRect(c, CGRectMake(0, 0, w, h));
        CGContextDrawImage(c, CGRectMake(0, 0, w, h), image);
        unsigned char *p = pixels.mutableBytes;
        // iOS 7 may put the card on a dark background, where black writing needs its white paper.
        BOOL opaque = [NSClassFromString(@"SAAnswerObjectLine") instancesRespondToSelector:NSSelectorFromString(@"setImageInverted:")];
        for (size_t i = 0; !opaque && i < w * h; ++i, p += 4) {
            unsigned char white = MIN(p[0], MIN(p[1], p[2]));
            p[0] -= white; p[1] -= white; p[2] -= white; p[3] = 255 - white;
        }
        CGImageRef clear = CGBitmapContextCreateImage(c);
        NSURL *file = [NSURL fileURLWithPath:[AX_IMAGES stringByAppendingFormat:@"/%.0f-%lu.png", [NSDate timeIntervalSinceReferenceDate] * 1000, (unsigned long)index]];
        CGImageDestinationRef out = CGImageDestinationCreateWithURL((CFURLRef)file, CFSTR("public.png"), 1, NULL);
        if (out) { CGImageDestinationAddImage(out, clear, NULL); if (CGImageDestinationFinalize(out)) result = file; CFRelease(out); }
        CGImageRelease(clear); CGContextRelease(c); CGColorSpaceRelease(rgb);
    }
    CGImageRelease(image);
    return result;
}
static void *axRun(void *work) { @autoreleasepool { ((void (^)(void))work)(); [(id)work release]; } return NULL; }
// Card sections from pods; `load` fetches an image. Values are NSString or NSURL.
static NSArray *axPodCard(NSArray *pods, BOOL japanese, NSString **spoken, NSData *(^load)(NSString *)) {
    [[NSFileManager defaultManager] removeItemAtPath:AX_IMAGES error:NULL]; // results are never kept
    [[NSFileManager defaultManager] createDirectoryAtPath:AX_IMAGES withIntermediateDirectories:YES attributes:nil error:NULL];
    NSUInteger count = MIN(pods.count, 9);
    NSURL **images = calloc(count, sizeof(NSURL *));
    // The queues would run only two at a time on this hardware, and nearly all of this is waiting for the network.
    pthread_t threads[9]; BOOL started[9] = {0};
    for (NSUInteger i = 0; i < count; ++i) {
        NSString *source = [[pods objectAtIndex:i] objectForKey:@"image"];
        if (!source) continue;
        void (^work)(void) = [^{ @autoreleasepool { images[i] = [axPaperImage(load(source), i) retain]; } } copy];
        started[i] = pthread_create(&threads[i], NULL, axRun, work) == 0;
        if (!started[i]) [work release];
    }
    for (NSUInteger i = 0; i < count; ++i) if (started[i]) pthread_join(threads[i], NULL);
    NSMutableArray *card = [NSMutableArray array]; NSString *answer = nil;
    for (NSUInteger i = 0; i < count; ++i) {
        NSDictionary *pod = [pods objectAtIndex:i]; NSString *text = [pod objectForKey:@"text"];
        id value = images[i] ? (id)[images[i] autorelease] : text.length ? text : nil;
        if (value) { [card addObject:[pod objectForKey:@"title"]]; [card addObject:value]; }
        if (!answer && ![[pod objectForKey:@"title"] hasPrefix:@"質問"] && ![[pod objectForKey:@"title"] hasPrefix:@"Input"] && text.length) answer = text;
    }
    free(images);
    if (spoken) {
        BOOL brief = answer.length && answer.length < 80 && [answer rangeOfString:@"\n"].location == NSNotFound && [answer rangeOfString:@"|"].location == NSNotFound;
        if (brief && japanese) answer = axCell(answer, nil); // the voice is Japanese even when the card is not
        if (japanese && axStillEnglish(answer ? answer : @"")) brief = NO;
        if (brief) answer = axSub(answer, @"( ?(（[^）]*）|\\([^)]*\\)))+$", ^(NSArray *g) { return @""; });
        *spoken = brief ? [NSString stringWithFormat:japanese ? @"答えは%@です。" : @"The answer is %@.", answer] : japanese ? @"こちらが見つかりました。" : @"This might answer your question.";
    }
    return card.count ? card : nil;
}
// The answer as text, for an iOS whose card cannot be made.
static NSString *axPlain(NSArray *card, NSArray *pods) {
    NSMutableArray *lines = [NSMutableArray array];
    for (NSDictionary *pod in pods) {
        NSString *title = [pod objectForKey:@"title"], *text = [pod objectForKey:@"text"];
        if (text.length && ![title hasPrefix:@"Input"] && ![title hasPrefix:@"質問"] && lines.count < 3) [lines addObject:[NSString stringWithFormat:@"%@: %@", title, text]];
    }
    for (NSUInteger i = 2; !pods && i + 1 < card.count; i += 2) [lines addObject:[NSString stringWithFormat:@"%@: %@", [card objectAtIndex:i], [card objectAtIndex:i + 1]]];
    return lines.count ? [lines componentsJoinedByString:@"\n"] : nil;
}
static NSString *axPage(NSString *question) { return [@"https://www.wolframalpha.com/input?i=" stringByAppendingString:axEscape(question)]; }
static NSArray *axAsk(NSString *question, NSString *shown, NSString *appID, BOOL japanese, BOOL translate, NSDate *deadline, NSString **spoken, NSString **plain, int *status) {
    if (!question.length || !appID.length) return nil;
    // The service stops early enough to leave time for the images. Unit conversions need a longer scan.
    double limit = MAX(3, [deadline timeIntervalSinceNow]), share = limit / 4, scan = [question hasPrefix:@"convert"] ? limit / 2 : share;
    NSString *url = [NSString stringWithFormat:@"https://api.wolframalpha.com/v2/query?input=%@&appid=%@&format=image,plaintext&width=560&maxwidth=580&plotwidth=480&mag=2&units=%@&reinterpret=true&formattimeout=%.1f&scantimeout=%.1f&podtimeout=%.1f&totaltimeout=%.1f",
        axEscape(question), axEscape(appID), japanese || [[[NSLocale currentLocale] objectForKey:NSLocaleUsesMetricSystem] boolValue] ? @"metric" : @"nonmetric", share, scan, share, limit * 0.65];
    NSData *xml = axGet([NSURL URLWithString:url], deadline, status);
    NSArray *pods = xml ? axParsePods(xml) : nil;
    // The service often omits the kilometre result itself and only returns metres.
    if ([question hasPrefix:@"convert"] && [question hasSuffix:@"to kilometers"] && pods.count > 1 && ![[pods valueForKey:@"title"] containsObject:@"Result"]) {
        NSString *metres = [[pods objectAtIndex:1] objectForKey:@"text"];
        if (axMatch(@"^[\\d.]+ meters$", metres ? metres : @"")) {
            NSMutableArray *more = [[pods mutableCopy] autorelease];
            [more insertObject:[NSDictionary dictionaryWithObjectsAndKeys:@"Result", @"title", [NSString stringWithFormat:@"%.8g km (kilometers)", [metres doubleValue] / 1000], @"text", nil] atIndex:1];
            pods = more;
        }
    }
    if (pods && japanese && translate) pods = axJapanesePods(pods, shown, deadline);
    if (!pods) return nil;
    if (plain) *plain = axPlain(nil, pods);
    return axPodCard(pods, japanese, spoken, ^NSData *(NSString *source) { return axGet([NSURL URLWithString:source], deadline, NULL); });
}
