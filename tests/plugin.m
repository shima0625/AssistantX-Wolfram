// Loads the built plugin like AssistantX does and asks it questions: plugin DYLIB LANG QUESTION...
// Uses the AppID saved on this device. Never prints it.
#import "../build/sdk/AssistantXPlugin.h"
#include <dlfcn.h>
static id intent; static NSString *shown;
static void keep(id i) { intent = [i retain]; }
static NSString *shownText(void) { return shown; }
static id utterance(NSString *text, NSString *speak, NSString *name) { return text; }
static id views(NSArray *v, NSString *ref, BOOL top) { return v; }
static id make(NSString *name) { return [[[NSClassFromString(name) alloc] init] autorelease]; }
static void note(const char *tag, NSString *message) {}
int main(int argc, char **argv) { @autoreleasepool {
    dlopen("/System/Library/PrivateFrameworks/SAObjects.framework/SAObjects", RTLD_NOW);
    void *h = dlopen(argv[1], RTLD_NOW); AXPluginMainFn start = h ? (AXPluginMainFn)dlsym(h, "AXPluginMain") : NULL;
    if (!start) { puts("cannot load"); return 1; }
    AXHostAPI host = {.structSize = sizeof host, .abiVersion = 0x10000, .registerIntent = keep, .logMessage = note, .buildUtterance = utterance, .buildAddViews = views, .createSAObject = make, .shownText = shownText};
    const AXPluginInterface *p = start(&host, 0x10000);
    if (!p || !intent) { puts("not registered"); return 1; }
    printf("priority %ld\n", (long)[intent priority]);
    int bad = 0;
    for (int i = 3; i < argc; ++i) { @autoreleasepool {
        shown = [NSString stringWithUTF8String:argv[i]];
        id request = [[[intent parsers] objectForKey:[NSString stringWithUTF8String:argv[2]]] requestForText:shown];
        if (!request) { printf("%s -> Siri\n", argv[i]); continue; }
        NSArray *v = [intent responseForRequest:request refId:@"test"]; id snippet = v.count > 1 ? [v objectAtIndex:1] : nil;
        NSArray *answers = [snippet valueForKey:@"answers"];
        printf("%s -> %s\n", argv[i], [[v objectAtIndex:0] UTF8String]);
        for (id a in answers) for (id line in [a valueForKey:@"lines"]) printf("   [%s] %s\n", [[a valueForKey:@"title"] UTF8String], [line valueForKey:@"text"] ? [[line valueForKey:@"text"] UTF8String] : "(picture)");
        printf("   link %s\n", [[[[snippet valueForKey:@"answerPunchOut"] valueForKey:@"punchOutUri"] absoluteString] UTF8String]);
        bad += !answers.count;
    } }
    return bad; } }
