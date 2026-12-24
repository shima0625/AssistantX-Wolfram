#import "AssistantXPluginSDK.h"
#import "AXWolframSnippet.h"
#import "AXAnswer.h"

#define AX_SETTINGS @"/var/mobile/Library/Preferences/com.shima.assistantxwolfram.plist"
static void axRecord(const char *event) {
    FILE *f = fopen("/var/mobile/Library/Logs/AssistantXWolfram.log", "a");
    if (f) { fprintf(f, "%s\n", event); fclose(f); }
}

@interface AXWolframRequest : NSObject { @public NSArray *card; NSString *spoken, *plain, *page; } @end
@implementation AXWolframRequest
- (void)dealloc { [card release]; [spoken release]; [page release]; [plain release]; [super dealloc]; }
@end

@interface AXWolframParser : NSObject <AXParser> { @public BOOL japanese; } @end
@implementation AXWolframParser
- (id)requestForText:(NSString *)text {
    NSString *spoken = nil, *plain = nil;
    NSString *shown = AXRequestShownText();
    if (!shown.length) shown = text;
    NSString *page = @"http://www.wolframalpha.com/";
    NSDictionary *settings = [NSDictionary dictionaryWithContentsOfFile:AX_SETTINGS];
    BOOL translate = japanese && (![settings objectForKey:@"Translate"] || [[settings objectForKey:@"Translate"] boolValue]);
    NSArray *card = axCard(shown, japanese, &spoken); // arithmetic needs no connection
    if (card && !translate) card = axCard(shown, NO, NULL); // English card, spoken in Siri's language
    if (!card) {
        // Returning nil hands the question back to Siri, so every failure is harmless.
        NSString *appID = [axTrim([settings objectForKey:@"AppID"]) uppercaseString];
        double wait = [[settings objectForKey:@"WaitSeconds"] doubleValue];
        if (wait < 3 || wait > 30) wait = 10;
        if (!appID.length) return nil;
        NSDate *deadline = [NSDate dateWithTimeIntervalSinceNow:wait];
        NSString *question = axQuestion(shown, japanese, deadline);
        if (!question) return nil;
        int status = 0;
        @try { card = axAsk(question, shown, appID, japanese, translate, deadline, &spoken, &plain, &status); } @catch (NSException *error) { card = nil; }
        axRecord([[NSString stringWithFormat:@"wolfram HTTP %d, %lu sections", status, (unsigned long)card.count / 2] UTF8String]);
        if (!card) return nil;
        page = axPage(question);
    }
    else plain = axPlain(card, nil);
    AXWolframRequest *request = [[[AXWolframRequest alloc] init] autorelease];
    request->card = [card retain]; request->spoken = [spoken retain]; request->page = [page retain]; request->plain = [plain retain];
    return request;
}
@end

@interface AXWolframIntent : NSObject <AXLocalizedIntent> @end
@implementation AXWolframIntent
- (NSDictionary *)parsers {
    AXWolframParser *en = [[[AXWolframParser alloc] init] autorelease], *ja = [[[AXWolframParser alloc] init] autorelease];
    ja->japanese = YES;
    return [NSDictionary dictionaryWithObjectsAndKeys:en, @"en", ja, @"ja", nil];
}
- (NSInteger)priority { return -10; } // after the other plugins, Weather included
- (id)responseForRequest:(id)object refId:(NSString *)refId {
    AXWolframRequest *request = object;
    id snippet = nil;
    @try {
        snippet = axSnippet(request->card, AXCreateSAObject);
        id punchOut = AXCreateSAObject(@"SAUIAppPunchOut");
        [punchOut setValue:[NSURL URLWithString:request->page] forKey:@"punchOutUri"];
        [punchOut setValue:@"com.apple.mobilesafari" forKey:@"bundleId"];
        if (punchOut) [snippet setValue:punchOut forKey:@"answerPunchOut"];
    } @catch (NSException *error) { snippet = nil; }
    id utterance = AXBuildUtterance(snippet || !request->plain ? request->spoken : request->plain, request->spoken, @"WolframAnswer");
    axRecord(snippet ? "card" : "text-only");
    if (!utterance) return nil;
    return AXBuildAddViews([NSArray arrayWithObjects:utterance, snippet, nil], refId, YES);
}
@end

const AXPluginInterface *AXPluginMain(const AXHostAPI *host, uint32_t version) {
    if ((version >> 16) != AX_PLUGIN_ABI_MAJOR) return NULL;
    AXPluginSDKInit(host);
    AXRegisterIntent([[[AXWolframIntent alloc] init] autorelease]);
    static AXPluginInterface iface;
    iface.structSize = sizeof(iface);
    iface.abiVersion = AX_PLUGIN_ABI_VERSION;
    iface.identifier = "com.shima.assistantx.plugin.wolfram";
    iface.displayName = "WolframAlpha Card";
    iface.version = "0.6.0";
    axRecord("ready");
    return &iface;
}
