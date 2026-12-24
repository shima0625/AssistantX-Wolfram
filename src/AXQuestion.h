#import "AXHTTPS.h"
// Decides which questions belong to WolframAlpha and words them in English.
static NSString *axTrim(NSString *s) { return [s stringByTrimmingCharactersInSet:[NSCharacterSet characterSetWithCharactersInString:@" 　?？。.、!！"]]; }
static NSArray *axMatch(NSString *pattern, NSString *text) {
    NSRegularExpression *e = [NSRegularExpression regularExpressionWithPattern:pattern options:NSRegularExpressionCaseInsensitive error:NULL];
    NSTextCheckingResult *m = [e firstMatchInString:text options:0 range:NSMakeRange(0, text.length)];
    if (!m) return nil;
    NSMutableArray *groups = [NSMutableArray array];
    for (NSUInteger i = 0; i < m.numberOfRanges; ++i) { NSRange r = [m rangeAtIndex:i]; [groups addObject:r.length ? [text substringWithRange:r] : @""]; }
    return groups;
}
static NSDictionary *axPairs(NSString *list) { // "key=value|..."
    NSMutableDictionary *d = [NSMutableDictionary dictionary];
    for (NSString *pair in [list componentsSeparatedByString:@"|"]) { NSArray *p = [pair componentsSeparatedByString:@"="]; if (p.count == 2) [d setObject:[p objectAtIndex:1] forKey:[p objectAtIndex:0]]; }
    return d;
}
static NSString *axEnglishQuestion(NSString *text) {
    NSArray *named = axMatch(@"^(?:ask |search |hey )?wolfram ?(?:alpha)?(?: for)?[, ]+(.+)$", text);
    if (named) return [named objectAtIndex:1];
    if (axMatch(@"\\b(my|me|mine|i|i'm|you|your|we|our|stocks?|share price|alarm|timer|meeting|appointment|calendar|reminders?|notes?|e?mail|messages?|call|restaurants?|movies?|traffic|directions|score|playing|song|joke)\\b", text)) return nil;
    // AssistantX asks its Weather plugin first (see -priority), so weather arrives here only when that did not take it.
    if (axMatch(@"^(weather|forecast|temperature|humidity)\\b|^(is|will|was) (it|there) .*\\b(hot|cold|warm|windy|sunny|humid|cloudy|foggy|freezing|rain|raining|rainy|snow|snowing|snowy|storm|weather)\\b", text)) return text;
    if (axMatch(@"^what('s| is) the (time|date)|^what (time|day) is it|^who made|^where (is|are) (the )?(nearest|closest)", text)) return nil;
    if (axMatch(@"^(define|convert|what('s| is| are| was| were| does| do)|who('s| is| was)|when('s| is| was| did| does)|where (is|was)|which|how (many|much|tall|far|long|old|big|high|deep|heavy|hot|cold|fast|large|wide)|distance|population|calories|next|number of) .+", text)) return text;
    return nil;
}
// The English Wikipedia title of a Japanese article, e.g. 富士山 -> Mount Fuji.
static NSString *axEnglishName(NSString *name, NSDate *deadline) {
    if (!axMatch(@"[^\\x00-\\x7f]", name)) return name;
    NSDictionary *common = [NSDictionary dictionaryWithObjectsAndKeys:@"Tokyo", @"東京", @"New York City", @"ニューヨーク", @"United States", @"アメリカ", @"China", @"中国", @"Earth", @"地球", @"the Moon", @"月", @"the Sun", @"太陽", @"Christmas", @"クリスマス", @"light", @"光", @"sound", @"音", @"water", @"水", nil];
    if ([common objectForKey:name]) return [common objectForKey:name];
    NSArray *candidates = [NSArray arrayWithObjects:name, [name stringByAppendingString:@"市"], [name stringByAppendingString:@"県"], nil];
    NSURL *url = [NSURL URLWithString:[@"https://ja.wikipedia.org/w/api.php?action=query&prop=langlinks%7Cpageprops&ppprop=disambiguation&lllang=en&lllimit=10&redirects=1&format=json&titles=" stringByAppendingString:axEscape([candidates componentsJoinedByString:@"|"])]];
    NSData *data = axGet(url, deadline, NULL);
    if (!data) data = axGet(url, deadline, NULL); // one retry
    id json = data ? [NSJSONSerialization JSONObjectWithData:data options:0 error:NULL] : nil;
    if (![json isKindOfClass:[NSDictionary class]]) return nil;
    NSMutableDictionary *titles = [NSMutableDictionary dictionary], *redirects = [NSMutableDictionary dictionary];
    for (id r in [json valueForKeyPath:@"query.redirects"]) [redirects setObject:[r objectForKey:@"to"] forKey:[r objectForKey:@"from"]];
    for (id r in [json valueForKeyPath:@"query.normalized"]) [redirects setObject:[r objectForKey:@"to"] forKey:[r objectForKey:@"from"]];
    for (id page in [[json valueForKeyPath:@"query.pages"] allValues]) {
        id links = [page objectForKey:@"langlinks"];
        NSString *title = [links count] ? [[links objectAtIndex:0] objectForKey:@"*"] : nil;
        if (title && ![page objectForKey:@"pageprops"] && [title rangeOfString:@"(disambiguation)"].location == NSNotFound) [titles setObject:title forKey:[page objectForKey:@"title"]];
    }
    for (NSString *candidate in candidates) {
        for (int hop = 0; hop < 2 && [redirects objectForKey:candidate]; ++hop) candidate = [redirects objectForKey:candidate];
        NSString *title = [titles objectForKey:candidate];
        if (title) return [[title stringByReplacingOccurrencesOfString:@" (city)" withString:@""] stringByReplacingOccurrencesOfString:@" (fruit)" withString:@""];
    }
    return nil;
}
static NSString *axUnit(NSString *unit) {
    static NSString *const units[][2] = {
        {@"キロメートル", @"kilometers"}, {@"センチメートル", @"centimeters"}, {@"ミリメートル", @"millimeters"}, {@"センチ", @"centimeters"}, {@"ミリ", @"millimeters"},
        {@"メートル", @"meters"}, {@"マイル", @"miles"}, {@"フィート", @"feet"}, {@"インチ", @"inches"}, {@"ヤード", @"yards"},
        {@"キログラム", @"kilograms"}, {@"キロ", @"kilo"}, {@"グラム", @"grams"}, {@"ポンド", @"pounds"}, {@"オンス", @"ounces"}, {@"トン", @"metric tons"},
        {@"リットル", @"liters"}, {@"ガロン", @"US gallons"}, {@"米ドル", @"US dollars"}, {@"ドル", @"US dollars"}, {@"円", @"Japanese yen"}, {@"ユーロ", @"euros"}, {@"ウォン", @"Korean won"},
        {@"坪", @"tsubo"}, {@"平方メートル", @"square meters"}, {@"エーカー", @"acres"}, {@"ヘクタール", @"hectares"}, {@"摂氏", @"celsius"}, {@"華氏", @"fahrenheit"},
        {@"km", @"kilometers"}, {@"cm", @"centimeters"}, {@"mm", @"millimeters"}, {@"kg", @"kilograms"}, {@"g", @"grams"}, {@"m", @"meters"}, {@"$", @"US dollars"},
        {@"日", @"days"}, {@"時間", @"hours"}, {@"分", @"minutes"}, {@"秒", @"seconds"}, {@"週間", @"weeks"}, {@"年", @"years"}};
    for (size_t i = 0; i < sizeof(units) / sizeof(*units); ++i) if ([unit isEqualToString:units[i][0]]) return units[i][1];
    return nil;
}
static NSString *axJapaneseQuestion(NSString *text, NSDate *deadline) {
    NSArray *m = axMatch(@"^ウルフラム(?:アルファ)?(?:で|に|、| )+(.+?)(?:を(?:調べて|検索して|聞いて))?$", text);
    BOOL named = m != nil;
    if (m) text = [m objectAtIndex:1];
    if (axMatch(@"株価|アラーム|タイマー|予定|リマインダー|メモ|メール|電話|自宅|私|僕|俺|あなた|君", text)) return nil;
    if ((m = axMatch(@"^(?:(今日|明日|明後日|今夜|今週|週末)[のはも、]*)?(?:(.+?)[のはでって、]+){0,1}?(?:(今日|明日|明後日|今夜|今週|週末)[のはも、]*)?(天気|予報|最高気温|最低気温|気温|温度|湿度|傘|降水|雨|雪|晴れ|曇り|暑|寒|風)(?!景|邪|船|車|力|速)", text))) {
        NSString *place = [m objectAtIndex:2], *word = [m objectAtIndex:4], *day = [[m objectAtIndex:1] length] ? [m objectAtIndex:1] : [m objectAtIndex:3];
        BOOL star = [word isEqual:@"温度"] && axMatch(@"^(太陽|月|水星|金星|火星|木星|土星)$|表面$", place); // not the weather
        if (!star && !([word isEqual:@"温度"] && !place.length)) {
            NSString *kind = [axPairs(@"天気=weather|予報=weather forecast|最高気温=high temperature|最低気温=low temperature|気温=temperature|温度=temperature|暑=temperature|寒=temperature|湿度=humidity|傘=chance of rain|降水=chance of rain|雨=chance of rain|雪=chance of snow|晴れ=weather|曇り=weather|風=wind speed") objectForKey:word];
            NSString *when = day.length ? [axPairs(@"今日=today|明日=tomorrow|明後日=day after tomorrow|今夜=tonight|今週=this week|週末=this weekend") objectForKey:day] : @"";
            NSString *where = axMatch(@"^(外|ここ|この辺|現在地)?$", place) ? @"" : axEnglishName(place, deadline);
            if (!where) return nil;
            return axTrim([NSString stringWithFormat:@"%@%@%@ %@", kind, where.length ? @" in " : @"", where, when]);
        }
    }
    if ((m = axMatch(@"^次の(日食|月食|満月|新月)", text))) {
        NSString *k = [m objectAtIndex:1];
        return [k isEqual:@"日食"] ? @"next solar eclipse" : [k isEqual:@"月食"] ? @"next lunar eclipse" : [k isEqual:@"満月"] ? @"next full moon" : @"next new moon";
    }
    if ((m = axMatch(@"^([0-9.,]+) ?(.+?)(?:は|って|を|、)(?:だいたい|約)?何?(.+?)(?:ですか|か|に換算して|に変換して|に換算|に変換|で|になる)?$", text))) {
        NSString *from = axUnit([m objectAtIndex:2]), *to = axUnit([m objectAtIndex:3]);
        if (from && to) {
            if ([from isEqual:@"kilo"]) from = [to hasSuffix:@"miles"] || [to hasSuffix:@"meters"] || [to hasSuffix:@"feet"] ? @"kilometers" : @"kilograms";
            if ([to isEqual:@"kilo"]) to = [from hasSuffix:@"miles"] || [from hasSuffix:@"meters"] || [from hasSuffix:@"feet"] ? @"kilometers" : @"kilograms";
            return [NSString stringWithFormat:@"convert %@ %@ to %@", [m objectAtIndex:1], from, to];
        }
    }
    if ((m = axMatch(@"^(.+?)(?:から|と)(.+?)(?:まで)?の距離", text)) || (m = axMatch(@"^(.+?)から(.+?)まで(?:は)?(?:何キロ|どのくらい|どれくらい)", text))) {
        NSString *a = axEnglishName([m objectAtIndex:1], deadline), *b = axEnglishName([m objectAtIndex:2], deadline);
        return a && b ? [NSString stringWithFormat:@"distance from %@ to %@", a, b] : nil;
    }
    static NSString *const attributes[][2] = {
        {@"の(?:高さ|標高)", @"height of %@"}, {@"の人口", @"population of %@"}, {@"の面積|の広さ", @"area of %@"}, {@"の首都", @"capital of %@"}, {@"の長さ", @"length of %@"},
        {@"の深さ|の水深", @"depth of %@"}, {@"の(?:重さ|質量|体重)", @"mass of %@"}, {@"の直径|の大きさ", @"diameter of %@"}, {@"の半径", @"radius of %@"}, {@"の表面温度|(?<=太陽|月|水星|金星|火星|木星|土星)の温度", @"temperature of %@"}, {@"の(?:速さ|速度)", @"speed of %@"},
        {@"のカロリー|は何カロリー", @"calories in %@"}, {@"の栄養(?:素|成分)?", @"nutrition facts %@"}, {@"の(?:年齢|歳)|は何歳|はいくつ", @"age of %@"}, {@"の(?:誕生日|生年月日)|はいつ生まれ", @"birth date of %@"},
        {@"の身長", @"height of %@"}, {@"の通貨", @"currency of %@"}, {@"の(?:公用語|言語)", @"language of %@"}, {@"のGDP", @"GDP of %@"}, {@"の原子番号", @"atomic number of %@"}, {@"の(?:原子量|分子量)", @"molar mass of %@"},
        {@"の沸点", @"boiling point of %@"}, {@"の融点", @"melting point of %@"}, {@"の密度", @"density of %@"}, {@"の(?:化学式|構造式)", @"chemical formula of %@"}, {@"の寿命", @"lifespan of %@"},
        {@"の日の出", @"sunrise in %@"}, {@"の(?:日の入り|日没)", @"sunset in %@"}, {@"の時差", @"time difference %@ and Tokyo"}, {@"の(?:定義|意味)", @"define %@"},
        {@"まで(?:は)?(?:あと)?何日", @"days until %@"}, {@"(?:って|とは|は)(?:何|なに)(?:ですか|なの|だ)?$|とは$|って(?:誰|だれ)|は(?:誰|だれ)(?:ですか)?$|について(?:教えて)?$", @"%@"}};
    for (size_t i = 0; i < sizeof(attributes) / sizeof(*attributes); ++i) {
        m = axMatch([NSString stringWithFormat:@"^(.+?)(?:%@)", attributes[i][0]], text);
        if (!m) continue;
        NSString *subject = [m objectAtIndex:1];
        if (axMatch(@"^(これ|それ|あれ|ここ|今日|明日|昨日|今|名前|次)", subject)) return nil;
        NSString *name = axEnglishName(subject, deadline);
        return name ? [NSString stringWithFormat:attributes[i][1], name] : nil;
    }
    return named ? axEnglishName(text, deadline) : nil;
}
static NSString *axQuestion(NSString *shown, BOOL japanese, NSDate *deadline) {
    NSString *text = axTrim([[shown precomposedStringWithCompatibilityMapping] lowercaseString]);
    if (!text.length || text.length > 200) return nil;
    NSString *question = japanese ? axJapaneseQuestion(text, deadline) : nil;
    return question ? question : axEnglishQuestion(text);
}
