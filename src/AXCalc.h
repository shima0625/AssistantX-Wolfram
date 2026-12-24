// Small arithmetic reader. Input is UTF-8 text as Siri showed it.
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct { const char *from, *to; } AXWord;
static const AXWord axWords[] = {
    {"the square root of", " sqrt "}, {"square root of", " sqrt "}, {"square root", " sqrt "},
    {"ルート", " sqrt "}, {"√", " sqrt "},
    {"multiplied by", "*"}, {"times", "*"}, {"×", "*"}, {"かける", "*"}, {"掛ける", "*"},
    {"divided by", "/"}, {"÷", "/"}, {"割る", "/"}, {"わる", "/"}, {"over", "/"},
    {"plus", "+"}, {"プラス", "+"}, {"足す", "+"}, {"たす", "+"},
    {"minus", "-"}, {"マイナス", "-"}, {"引く", "-"}, {"ひく", "-"}, {"−", "-"},
    {"to the power of", "^"}, {"squared", "^2"}, {"cubed", "^3"}, {"の2乗", "^2"}, {"の二乗", "^2"}, {"の3乗", "^3"},
    {"what's", ""}, {"what is", ""}, {"how much is", ""}, {"calculate", ""}, {"equals", ""}, {"=", ""},
    {"を計算して", ""}, {"の答えは", ""}, {"の答え", ""}, {"はいくつ", ""}, {"はいくら", ""}, {"はなに", ""}, {"は何", ""}, {"は", ""},
    {"ですか", ""}, {"?", ""}, {"？", ""}, {"。", ""}, {",", ""}, {"、", ""}, {"π", "pi"}, {"円周率", "pi"},
};
static void axReplace(char *s, size_t cap, const char *from, const char *to) {
    size_t f = strlen(from), t = strlen(to);
    char *p = s;
    while ((p = strstr(p, from))) {
        size_t rest = strlen(p + f);
        if ((size_t)(p - s) + t + rest + 1 > cap) return;
        memmove(p + t, p + f, rest + 1); memcpy(p, to, t); p += t;
    }
}
typedef struct { const char *p; int bad, operators, depth; } AXRead;
static void axSkip(AXRead *r) { while (*r->p == ' ') r->p++; }
static double axSum(AXRead *r);
static double axAtom(AXRead *r) {
    axSkip(r);
    if (++r->depth > 64) { r->bad = 1; return 0; }
    double v = 0;
    if (*r->p == '-') { r->p++; v = -axAtom(r); }
    else if (*r->p == '(') { r->p++; v = axSum(r); axSkip(r); if (*r->p == ')') r->p++; else r->bad = 1; }
    else if (!strncmp(r->p, "sqrt", 4)) { r->p += 4; r->operators++; v = axAtom(r); if (v < 0) r->bad = 1; else v = sqrt(v); }
    else if (!strncmp(r->p, "pi", 2)) { r->p += 2; v = M_PI; }
    else if (isdigit((unsigned char)*r->p)) {
        char number[40]; size_t n = 0;
        while ((isdigit((unsigned char)*r->p) || *r->p == '.') && n < sizeof(number) - 1) number[n++] = *r->p++;
        number[n] = 0; char *end; v = strtod(number, &end); if (*end) r->bad = 1;
    } else r->bad = 1;
    axSkip(r);
    if (!r->bad && *r->p == '^') { r->p++; r->operators++; v = pow(v, axAtom(r)); }
    r->depth--;
    return v;
}
static double axProduct(AXRead *r) {
    double v = axAtom(r);
    for (;;) {
        axSkip(r);
        if (r->bad || (*r->p != '*' && *r->p != '/')) return v;
        char op = *r->p++; r->operators++;
        double w = axAtom(r);
        if (op == '*') v *= w; else if (w == 0) r->bad = 1; else v /= w;
    }
}
static double axSum(AXRead *r) {
    double v = axProduct(r);
    for (;;) {
        axSkip(r);
        if (r->bad || (*r->p != '+' && *r->p != '-')) return v;
        char op = *r->p++; r->operators++;
        double w = axProduct(r);
        v = op == '+' ? v + w : v - w;
    }
}
// Fills `expression` with the normalized text. Returns 0 when it is not arithmetic.
static int axCalculate(const char *text, char *expression, size_t cap, double *value) {
    if (strlen(text) + 1 > cap) return 0;
    strcpy(expression, text);
    for (size_t i = 0; i < sizeof(axWords) / sizeof(*axWords); ++i) axReplace(expression, cap, axWords[i].from, axWords[i].to);
    // "144の平方根"
    char *root = strstr(expression, "の平方根");
    if (root) {
        *root = 0;
        if (strlen(expression) + 6 > cap) return 0;
        memmove(expression + 5, expression, strlen(expression) + 1); memcpy(expression, "sqrt ", 5);
    }
    AXRead r = {expression, 0, 0, 0};
    *value = axSum(&r); axSkip(&r);
    return !r.bad && !*r.p && isfinite(*value) && (r.operators || strstr(expression, "pi"));
}
