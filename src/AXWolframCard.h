#import <Foundation/Foundation.h>
#include "AXCalc.h"
// Sections of the card: title, text, title, text, ...
static NSString *axNumber(double v, int digits) { return [NSString stringWithFormat:@"%.*g", digits, v]; }
static NSString *axPretty(const char *expression) {
    NSMutableString *s = [NSMutableString string];
    for (const char *p = expression; *p; ) {
        if (*p == ' ') { p++; continue; }
        if (!strncmp(p, "sqrt", 4)) { [s appendString:@"√"]; p += 4; }
        else if (!strncmp(p, "pi", 2)) { [s appendString:@"π"]; p += 2; }
        else if (*p == '*') { [s appendString:@" × "]; p++; }
        else if (*p == '/') { [s appendString:@" ÷ "]; p++; }
        else if (*p == '+') { [s appendString:@" + "]; p++; }
        else if (*p == '-') { [s appendString:s.length ? @" − " : @"−"]; p++; }
        else [s appendFormat:@"%c", *p++];
    }
    return s;
}
static NSString *axFactors(unsigned long long n) {
    NSMutableArray *parts = [NSMutableArray array]; int count = 0;
    NSString *digits[] = {@"⁰",@"¹",@"²",@"³",@"⁴",@"⁵",@"⁶",@"⁷",@"⁸",@"⁹"};
    for (unsigned long long d = 2; n > 1; d = d == 2 ? 3 : d + 2) {
        if (d * d > n) d = n;
        int power = 0; while (n % d == 0) { n /= d; power++; count++; }
        if (!power) continue;
        NSMutableString *text = [NSMutableString stringWithFormat:@"%llu", d];
        if (power > 1) for (const char *c = [[NSString stringWithFormat:@"%d", power] UTF8String]; *c; ++c) [text appendString:digits[*c - '0']];
        [parts addObject:text];
    }
    return count > 1 ? [parts componentsJoinedByString:@" × "] : nil;
}
static NSString *axRoman(int n) {
    static const int values[] = {1000,900,500,400,100,90,50,40,10,9,5,4,1};
    static const char *names[] = {"M","CM","D","CD","C","XC","L","XL","X","IX","V","IV","I"};
    NSMutableString *s = [NSMutableString string];
    for (int i = 0; i < 13; ++i) while (n >= values[i]) { [s appendFormat:@"%s", names[i]]; n -= values[i]; }
    return s;
}
static NSArray *axCard(NSString *shown, BOOL japanese, NSString **spoken) {
    NSString *text = [[shown precomposedStringWithCompatibilityMapping] lowercaseString];
    #define T(e, j) (japanese ? j : e)
    if ([text rangeOfString:@"wolfram"].length || [text rangeOfString:@"ウルフラム"].length) text = @"pi";
    char expression[512]; double v;
    if (!axCalculate([text UTF8String], expression, sizeof(expression), &v)) return nil;
    NSMutableArray *card = [NSMutableArray arrayWithObjects:T(@"Input", @"入力"), axPretty(expression), nil];
    NSString *result = axNumber(v, 10);
    BOOL pi = !strcmp(expression, "pi"), whole = v == floor(v) && fabs(v) < 1e15;
    if (whole) result = [NSString stringWithFormat:@"%.0f", v];
    if (pi) result = @"3.1415926535897932384626433832795…";
    [card addObjectsFromArray:[NSArray arrayWithObjects:whole ? T(@"Result", @"結果") : T(@"Decimal approximation", @"小数近似"), result, nil]];
    if (pi) [card addObjectsFromArray:[NSArray arrayWithObjects:T(@"Property", @"性質"), T(@"π is a transcendental number", @"πは超越数"),
        T(@"Continued fraction", @"連分数"), @"[3; 7, 15, 1, 292, 1, 1, 1, 2, …]", nil]];
    if (whole && v > 1 && v < 1e12) {
        NSString *factors = axFactors((unsigned long long)v);
        [card addObjectsFromArray:[NSArray arrayWithObjects:T(@"Prime factorization", @"素因数分解"), factors ? factors : T(@"prime number", @"素数"), nil]];
    }
    if (whole && v >= 1 && v < 4000) [card addObjectsFromArray:[NSArray arrayWithObjects:T(@"Roman numerals", @"ローマ数字"), axRoman((int)v), nil]];
    if (spoken) *spoken = [NSString stringWithFormat:T(@"The answer is %@.", @"答えは%@です。"), pi ? @"3.14159" : result];
    return card;
}
