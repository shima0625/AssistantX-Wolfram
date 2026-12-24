#import "../src/AXQuestion.h"
int main(void) { @autoreleasepool {
    struct { const char *text; int ja; const char *want; } t[] = {
        {"富士山の高さは？",1,"height of Mount Fuji"}, {"フランスの首都は",1,"capital of Paris|capital of France"}, {"10マイルは何キロ",1,"convert 10 miles to kilometers"},
        {"100ドルは何円",1,"convert 100 US dollars to Japanese yen"}, {"5ポンドは何キロですか",1,"convert 5 pounds to kilograms"}, {"東京からニューヨークまでの距離",1,"distance from Tokyo to New York City"},
        {"次の日食はいつ",1,"next solar eclipse"}, {"バナナのカロリー",1,"calories in Banana"}, {"有糸分裂とは",1,"Mitosis"}, {"アインシュタインって誰",1,"Albert Einstein"}, {"月の直径",1,"diameter of the Moon"},
        {"明日の東京の天気は",1,"weather in Tokyo tomorrow"}, {"東京の明日の天気",1,"weather in Tokyo tomorrow"}, {"今日の最高気温は",1,"high temperature today"}, {"外は寒い",1,"temperature"}, {"風邪とは",1,"Common cold"}, {"明日の会議の予定",1,NULL}, {"東京の天気",1,"weather in Tokyo"}, {"明日は雨が降る",1,"chance of rain tomorrow"}, {"今日は傘がいる",1,"chance of rain today"}, {"週末は晴れる",1,"weather this weekend"}, {"東京の湿度は",1,"humidity in Tokyo"}, {"東京の温度は",1,"temperature in Tokyo"}, {"明日は寒い",1,"temperature tomorrow"}, {"What is the temperature in Tokyo",0,"what is the temperature in tokyo"}, {"Is it raining in London",0,"is it raining in london"}, {"光の速さは",1,"speed of light"}, {"太陽の温度は",1,"temperature of the Sun"}, {"アップルの株価",1,NULL}, {"明日の予定は何",1,NULL}, {"7時に起こして",1,NULL}, {"お母さんに電話",1,NULL}, {"これは何",1,NULL}, {"音楽をかけて",1,NULL}, {"自宅まで案内して",1,NULL},
        {"Define mitosis",0,"define mitosis"}, {"How tall is Mount Fuji?",0,"how tall is mount fuji"}, {"wolfram alpha integrate x squared",0,"integrate x squared"},
        {"What's the population of France",0,"what's the population of france"}, {"How many calories are in a banana",0,"how many calories are in a banana"}, {"Convert 10 miles to kilometers",0,"convert 10 miles to kilometers"},
        {"When is the next solar eclipse",0,"when is the next solar eclipse"}, {"Who was Albert Einstein",0,"who was albert einstein"}, {"What is the melting point of iron",0,"what is the melting point of iron"}, {"How far is it from Tokyo to Osaka",0,"how far is it from tokyo to osaka"},
        {"What's Apple's stock price",0,NULL}, {"Will it rain tomorrow",0,"will it rain tomorrow"}, {"Where is the nearest gas station",0,NULL}, {"What's on my calendar",0,NULL}, {"Play some music",0,NULL}, {"Remind me to buy milk",0,NULL}, {"What's the temperature outside",0,"what's the temperature outside"}, {"How hot is it today",0,"how hot is it today"}, {"How cold will it be tonight",0,"how cold will it be tonight"}, {"How hot is the sun",0,"how hot is the sun"},
        {"What's the weather in Tokyo",0,"what's the weather in tokyo"}, {"What time is it",0,NULL}, {"Who are you",0,NULL}, {"How is my day",0,NULL}, {"Call mom",0,NULL}, {"set a timer",0,NULL}};
    int bad = 0;
    for (size_t i = 0; i < sizeof(t) / sizeof(*t); ++i) {
        NSString *q = axQuestion([NSString stringWithUTF8String:t[i].text], t[i].ja, [NSDate dateWithTimeIntervalSinceNow:10]);
        BOOL ok = t[i].want ? q && [[[NSString stringWithUTF8String:t[i].want] componentsSeparatedByString:@"|"] containsObject:q] : !q;
        bad += !ok; printf("%s %s -> %s\n", ok ? "ok  " : "FAIL", t[i].text, q ? [q UTF8String] : "(Siri)");
    }
    int status; axGet([NSURL URLWithString:@"https://api.wolframalpha.com/v2/query?input=pi"], [NSDate dateWithTimeIntervalSinceNow:8], &status); printf("wolfram HTTP %d\n", status);
    axGet([NSURL URLWithString:@"https://wrong.host.badssl.com/"], [NSDate dateWithTimeIntervalSinceNow:8], &status); printf("wrong host HTTP %d (want 0)\n", status);
    axGet([NSURL URLWithString:@"https://self-signed.badssl.com/"], [NSDate dateWithTimeIntervalSinceNow:8], &status); printf("self-signed HTTP %d (want 0)\n", status);
    return bad; } }
