#include <assert.h>
#include "../src/AXCalc.h"
static void ok(const char *t, double w) { char e[512]; double v; int r = axCalculate(t, e, 512, &v); if (!r || fabs(v - w) > 1e-9) { printf("FAIL %s -> %d %g [%s]\n", t, r, v, e); exit(1); } }
static void no(const char *t) { char e[512]; double v; if (axCalculate(t, e, 512, &v)) { printf("FAIL accepted %s\n", t); exit(1); } }
int main(void) {
    ok("what is the square root of 144?", 12); ok("144の平方根は", 12); ok("ルート2", sqrt(2)); ok("what's 12 times 12", 144);
    ok("12×12", 144); ok("12かける12は?", 144); ok("100割る8はいくつ", 12.5); ok("2+3*4", 14); ok("(2+3)*4", 20); ok("1,234 plus 1", 1235);
    ok("2^10", 1024); ok("5の2乗", 25); ok("円周率は", M_PI); ok("10引く3引く2", 5); ok("-5+3", -2);
    no("東京の天気"); no("what is the weather"); no("12"); no("1/0"); no("アップルの株価"); no("5+"); no("明日7時に起こして"); no(""); no("090-abc");
    puts("計算の読み取りテストに成功しました。"); return 0;
}
