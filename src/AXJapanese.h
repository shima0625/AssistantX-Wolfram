#import "AXQuestion.h"
// Words WolframAlpha's plain-text answers in Japanese, on the device.
static NSString *axSub(NSString *text, NSString *pattern, NSString *(^make)(NSArray *)) {
    NSRegularExpression *e = [NSRegularExpression regularExpressionWithPattern:pattern options:0 error:NULL];
    NSMutableString *result = [[text mutableCopy] autorelease];
    for (NSTextCheckingResult *m in [[e matchesInString:text options:0 range:NSMakeRange(0, text.length)] reverseObjectEnumerator]) {
        NSMutableArray *groups = [NSMutableArray array];
        for (NSUInteger i = 0; i < m.numberOfRanges; ++i) { NSRange r = [m rangeAtIndex:i]; [groups addObject:r.length && r.location != NSNotFound ? [text substringWithRange:r] : @""]; }
        [result replaceCharactersInRange:m.range withString:make(groups)];
    }
    return result;
}
#define AX_G(i) ((NSString *)[g objectAtIndex:i])
static NSString *axJapaneseTitle(NSString *title) {
    if ([title hasPrefix:@"Exchange history"]) return @"為替の推移";
    if ([title hasPrefix:@"Additional currency"]) return @"ほかの通貨";
    if ([title hasPrefix:@"Standard Atmosphere"]) return @"この高さの標準大気";
    return [axPairs(@"Result=答え|Nearby cities=近くの都市|Nearby airports=近くの空港|Comparison=比較|Comparisons=比較|Comparisons as length=長さの比較|Comparisons as height=高さの比較|Comparisons as thickness=厚さの比較|Comparisons as depth=深さの比較|Comparison as radius=半径の比較|Comparison as diameter=直径の比較|Comparisons as area=面積の比較|Comparisons as mass=質量の比較|Comparisons as temperature=温度の比較|Comparisons as speed=速さの比較|Corresponding quantities=対応する量|Notable facts=おもな功績|Nobel prize=ノーベル賞|Familial relationships=家族|Current local time=現地時刻|Current weather=現在の天気|Current forecast=予報|Weather forecast=天気予報|History & forecast=推移と予報|Weather station information=観測所|Nutrition facts=栄養成分|Daily value ranking=1日の目安に対する割合|Comparison to reference daily intake=1日の摂取目安との比較|Ranking among common foods=食品の中での順位|Highest nutrients compared to other foods=特に多い栄養素|Calories=カロリー|Eclipse times=日食の時刻|Maximum eclipse information=最大食の情報|Eclipse sequence=日食の系列|Blackbody information=黒体放射|Calendar=カレンダー|Electromagnetic frequency range=電磁波の周波数帯|Word frequency history=使用頻度の推移|Word origin=語源|Hyphenation=音節|First known use in English=英語での初出|Synonyms=類義語|Antonyms=対義語|Narrower terms=下位語|Broader terms=上位語|Scientific contributions=科学への貢献|Unit conversions=別の単位|Unit conversion=別の単位|Additional conversions=別の単位|Definition=定義（英語）|Definitions=定義（英語）|Population=人口|Populations=人口|Population history=人口の推移|Metropolitan area population=都市圏の人口|"
        "Location=場所|Map=地図|Local map=周辺の地図|Administrative regions=所在地|Image=画像|Images=画像|Basic information=基本情報|Timeline=年表|Physical characteristics=身体|Sizes=大きさ|Direct travel times=移動時間の目安|"
        "Physical properties=性質|Thermodynamic properties=熱的性質|Eclipse date=日付|Eclipse type=種類|Eclipse path=見える範囲|Date=日付|History=推移|Plot=グラフ|Plots=グラフ|Solution=解|Solutions=解|Decimal approximation=小数近似|"
        "Local elevation=標高|Elevation=標高|Flag=国旗|Decimal form=小数|Indefinite integral=不定積分|Derivative=微分|Capital city=首都|Currency=通貨|Languages=言語|Orbital properties=軌道|Basic elemental properties=基本情報|"
        "Structure diagram=構造式|Alternate form=別の形|Alternate forms=別の形|Exact result=厳密な値|Conversion=換算|Moon phase=月の形|Phase of the Moon=月の形") objectForKey:title];
}
static NSString *axCount(double v) {
    if (v >= 1e12) return [NSString stringWithFormat:@"%.6g兆", v / 1e12];
    if (v >= 1e8) return [NSString stringWithFormat:@"%.6g億", v / 1e8];
    return [NSString stringWithFormat:@"%.6g万", v / 1e4];
}
static NSString *axCell(NSString *cell, NSDictionary *names) {
    NSString *t = [cell stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    static NSDictionary *words; static dispatch_once_t once;
    dispatch_once(&once, ^{ words = [axPairs(@"full name=氏名|date of birth=生年月日|place of birth=出生地|date of death=死亡日|place of death=死亡地|height=身長|weight=体重|average radius=平均半径|equatorial radius=赤道半径|polar radius=極半径|"
        "average diameter=平均直径|equatorial diameter=赤道直径|polar diameter=極直径|equatorial circumference=赤道周長|angular diameter=視直径|mass=質量|volume=体積|density=密度|serving volume=体積|serving density=密度|phase at STP=標準状態|"
        "solid=固体|liquid=液体|gas=気体|melting point=融点|boiling point=沸点|melting point T_m=融点|boiling point T_b=沸点|city population=市の人口|metro area population=都市圏の人口|region=地域|country=国|county=郡|state=州|"
        "sound=音|light in fiber=光（光ファイバー）|light in vacuum=光（真空中）|annular=金環日食|total=皆既食|partial=部分食|hybrid=金環皆既日食|penumbral=半影月食|1-year minimum=1年間の最安|1-year maximum=1年間の最高|1-year average=1年間の平均|"
        "atomic number=原子番号|atomic mass=原子量|symbol=元素記号|full moon=満月|new moon=新月|yes=はい|no=いいえ|today=今日|tomorrow=明日|elevation=標高|area=面積|total area=総面積|land area=陸地面積|population=人口|"
        "waning gibbous moon=欠けていく月|waxing gibbous moon=満ちていく月|waxing crescent moon=三日月|(data not available)=データなし") retain]; });
    if ([words objectForKey:t]) return [words objectForKey:t];
    if ([names objectForKey:t]) return [names objectForKey:t];
    t = axSub(t, @"^aircraft \\((\\d+) km/h\\)$", ^(NSArray *g) { return [NSString stringWithFormat:@"飛行機（時速%@km）", AX_G(1)]; });
    t = axSub(t, @"(?:(Sun|Mon|Tues|Wednes|Thurs|Fri|Satur)day, )?(January|February|March|April|May|June|July|August|September|October|November|December) (\\d+)(?:, (\\d+))?", ^(NSArray *g) {
        NSArray *months = [@"January February March April May June July August September October November December" componentsSeparatedByString:@" "], *days = [@"Sun Mon Tues Wednes Thurs Fri Satur" componentsSeparatedByString:@" "];
        NSUInteger day = [days indexOfObject:AX_G(1)];
        return [NSString stringWithFormat:@"%@%lu月%@日%@", AX_G(4).length ? [AX_G(4) stringByAppendingString:@"年"] : @"", (unsigned long)[months indexOfObject:AX_G(2)] + 1, AX_G(3),
            day == NSNotFound ? @"" : [NSString stringWithFormat:@"（%@）", [@"日月火水木金土" substringWithRange:NSMakeRange(day, 1)]]]; });
    t = axSub(t, @"([\\d.]+) (million|billion|trillion)", ^(NSArray *g) { return axCount([AX_G(1) doubleValue] * ([AX_G(2) isEqual:@"million"] ? 1e6 : [AX_G(2) isEqual:@"billion"] ? 1e9 : 1e12)); });
    t = axSub(t, @" ?people\\b", ^(NSArray *g) { return @"人"; });
    t = axSub(t, @" ?\\((country |world |)rank: (\\d+)(?:st|nd|rd|th)\\)", ^(NSArray *g) { return [NSString stringWithFormat:@"（%@%@位）", [AX_G(1) hasPrefix:@"c"] ? @"国内" : [AX_G(1) hasPrefix:@"w"] ? @"世界" : @"", AX_G(2)]; });
    t = axSub(t, @" ?\\((\\d{4}) estimate\\)", ^(NSArray *g) { return [NSString stringWithFormat:@"（%@年の推計）", AX_G(1)]; });
    t = axSub(t, @" ?\\(age: (\\d+) years?\\)", ^(NSArray *g) { return [NSString stringWithFormat:@"（%@歳）", AX_G(1)]; });
    t = axSub(t, @" ?\\(measured at ([\\d.]+ kPa)\\)", ^(NSArray *g) { return [NSString stringWithFormat:@"（%@での値）", AX_G(1)]; });
    t = axSub(t, @" ?\\([^()]* metro area\\)", ^(NSArray *g) { return @""; });
    t = axSub(t, @"(\\d(?: ?[^ ()|]+)?) \\([A-Za-z ]+\\)", ^(NSArray *g) { return AX_G(1); }); // "km (kilometers)"
    t = axSub(t, @"¥([\\d.,]+)", ^(NSArray *g) { return [AX_G(1) stringByAppendingString:@"円"]; });
    t = axSub(t, @"(\\d) (year|month|week|day|hour|minute|second)s?\\b ?", ^(NSArray *g) { return [AX_G(1) stringByAppendingString:[axPairs(@"year=年|month=か月|week=週間|day=日|hour=時間|minute=分|second=秒") objectForKey:AX_G(2)]]; });
    t = [t stringByReplacingOccurrencesOfString:@"from now" withString:@"後"];
    t = axSub(t, @"([年月間日分秒]) ?ago\\b", ^(NSArray *g) { return [AX_G(1) stringByAppendingString:@"前"]; });
    t = axSub(t, @"(\\d) (meters?|feet|miles?|inches|yards?|grams?|pounds?|ounces?|liters?|acres?|tons?|centimeters?|kilometers?|kilograms?)\\b", ^(NSArray *g) {
        NSString *unit = AX_G(2); if ([unit hasSuffix:@"s"] && ![unit isEqual:@"inches"]) unit = [unit substringToIndex:unit.length - 1];
        return [AX_G(1) stringByAppendingString:[axPairs(@"meter=メートル|feet=フィート|mile=マイル|inches=インチ|yard=ヤード|gram=グラム|pound=ポンド|ounce=オンス|liter=リットル|acre=エーカー|ton=トン|centimeter=センチメートル|kilometer=キロメートル|kilogram=キログラム") objectForKey:unit]]; });
    t = axSub(t, @"(\\d) Cal\\b", ^(NSArray *g) { return [AX_G(1) stringByAppendingString:@" kcal"]; });
    t = axSub(t, @"\\^(-?)(\\d+)", ^(NSArray *g) {
        NSMutableString *s = [NSMutableString stringWithString:AX_G(1).length ? @"⁻" : @""];
        for (NSUInteger i = 0; i < AX_G(2).length; ++i) [s appendString:[@"⁰¹²³⁴⁵⁶⁷⁸⁹" substringWithRange:NSMakeRange([AX_G(2) characterAtIndex:i] - '0', 1)]];
        return (NSString *)s; });
    t = axSub(t, @" ?\\(([^()]*[ぁ-んァ-ヶ一-龠々][^()]*)\\)", ^(NSArray *g) { return [NSString stringWithFormat:@"（%@）", AX_G(1)]; });
    return [t stringByReplacingOccurrencesOfString:@"）（" withString:@"、"];
}
static BOOL axStillEnglish(NSString *t) {
    t = axSub(t, @"(?<![A-Za-z])(kPa|km/h|m/s|kg/m|g/cm|km|cm|mm|kg|mg|kJ|kcal|mL|ms|lb|eV|mi|ft|Hz|GHz|THz|MHz|sin|cos|tan|log|pi)(?![A-Za-z])", ^(NSArray *g) { return @""; });
    return axMatch(@"[A-Za-zÀ-ÿ]{2,}", t) != nil;
}
// Japanese article titles for names in answers: "Ulm, Tübingen, Germany" -> ドイツ・ウルム.
static NSDictionary *axJapaneseNames(NSArray *cells, NSDate *deadline) {
    NSMutableOrderedSet *parts = [NSMutableOrderedSet orderedSet];
    for (NSString *cell in cells) { NSArray *p = [cell componentsSeparatedByString:@", "]; if (p.count > 2) [parts addObject:[NSString stringWithFormat:@"%@, %@", [p objectAtIndex:0], [p objectAtIndex:1]]]; [parts addObject:[p objectAtIndex:0]]; [parts addObject:[p lastObject]]; }
    if (!parts.count) return nil;
    NSArray *wanted = [[parts array] subarrayWithRange:NSMakeRange(0, MIN(parts.count, 16))];
    NSURL *url = [NSURL URLWithString:[@"https://en.wikipedia.org/w/api.php?action=query&prop=langlinks&lllang=ja&lllimit=50&redirects=1&format=json&titles=" stringByAppendingString:axEscape([wanted componentsJoinedByString:@"|"])]];
    NSData *data = axGet(url, deadline, NULL);
    if (!data) data = axGet(url, deadline, NULL);
    id json = data ? [NSJSONSerialization JSONObjectWithData:data options:0 error:NULL] : nil;
    if (![json isKindOfClass:[NSDictionary class]]) return nil;
    NSMutableDictionary *moved = [NSMutableDictionary dictionary], *found = [NSMutableDictionary dictionary], *names = [NSMutableDictionary dictionary];
    for (NSString *kind in [NSArray arrayWithObjects:@"query.normalized", @"query.redirects", nil]) for (id r in [json valueForKeyPath:kind]) [moved setObject:[r objectForKey:@"to"] forKey:[r objectForKey:@"from"]];
    for (id page in [[json valueForKeyPath:@"query.pages"] allValues]) {
        id links = [page objectForKey:@"langlinks"];
        if ([links count]) [found setObject:axSub([[links objectAtIndex:0] objectForKey:@"*"], @" \\(.*\\)$", ^(NSArray *g) { return @""; }) forKey:[page objectForKey:@"title"]];
    }
    NSString *(^look)(NSString *) = ^(NSString *n) { NSString *head = [[n componentsSeparatedByString:@" "] objectAtIndex:0]; for (int i = 0; i < 3 && [moved objectForKey:n]; ++i) n = [moved objectForKey:n]; 
        // "Hermann Einstein" leads to "Einstein family": not a translation of the name.
        return [n rangeOfString:[head stringByTrimmingCharactersInSet:[NSCharacterSet punctuationCharacterSet]] options:NSCaseInsensitiveSearch | NSDiacriticInsensitiveSearch].length ? (NSString *)[found objectForKey:n] : nil; };
    for (NSString *cell in cells) {
        NSArray *p = [cell componentsSeparatedByString:@", "]; NSString *first = p.count > 2 ? look([NSString stringWithFormat:@"%@, %@", [p objectAtIndex:0], [p objectAtIndex:1]]) : nil; if (!first) first = look([p objectAtIndex:0]);
        NSString *last = p.count > 1 ? look([p lastObject]) : nil;
        if (first) [names setObject:last && ![last isEqual:first] ? [NSString stringWithFormat:@"%@・%@", last, first] : first forKey:cell];
    }
    return names;
}
static NSArray *axCells(NSString *row) { return [row componentsSeparatedByString:@" | "]; }
// Puts each pod into Japanese. A pod that cannot be translated completely keeps its original picture, so nothing is lost.
static NSArray *axJapanesePods(NSArray *pods, NSString *shown, NSDate *deadline) {
    NSMutableArray *unknown = [NSMutableArray array];
    for (NSDictionary *pod in pods) if (![[pod objectForKey:@"title"] hasPrefix:@"Definition"] && ![[pod objectForKey:@"title"] hasPrefix:@"Input"])
        for (NSString *row in [[pod objectForKey:@"text"] componentsSeparatedByString:@"\n"]) for (NSString *cell in axCells(row)) {
            NSString *t = axTrim(cell);
            if (t.length && t.length < 60 && ![unknown containsObject:t] && axStillEnglish(axCell(t, nil))) [unknown addObject:t];
        }
    NSDictionary *names = axJapaneseNames(unknown, deadline);
    NSMutableArray *result = [NSMutableArray arrayWithObject:[NSDictionary dictionaryWithObjectsAndKeys:@"質問", @"title", axTrim(shown), @"text", nil]];
    for (NSDictionary *pod in pods) {
        NSString *title = [pod objectForKey:@"title"], *local = axJapaneseTitle(title), *text = axTrim([pod objectForKey:@"text"] ? [pod objectForKey:@"text"] : @"");
        if ([title hasPrefix:@"Input"]) continue;
        NSMutableDictionary *entry = [[pod mutableCopy] autorelease];
        [entry setObject:local ? local : title forKey:@"title"];
        [result addObject:entry];
        if (!text.length || [title hasPrefix:@"Exchange history"]) continue;
        NSMutableArray *rows = [NSMutableArray array]; BOOL complete = YES;
        for (NSString *row in [text componentsSeparatedByString:@"\n"]) {
            NSMutableArray *cells = [NSMutableArray array];
            for (NSString *cell in axCells(row)) {
                NSString *c = axCell(cell, names);
                if (!c.length || axStillEnglish(c)) complete = NO; // an empty cell stands for a drawing
                [cells addObject:c];
            }
            [rows addObject:[cells componentsJoinedByString:cells.count == 2 ? @"：" : @" / "]];
        }
        if (!complete && [pod objectForKey:@"image"]) continue;
        [entry setObject:[rows componentsJoinedByString:@"\n"] forKey:@"text"];
        [entry removeObjectForKey:@"image"];
    }
    return result.count > 1 ? result : nil;
}
