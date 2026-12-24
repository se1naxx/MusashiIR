/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 KuroiLoliko (MusashiGBProject) */
/* Pinball.h - ハチの話し方のひとつ：ポケモンピンボール（ゲームボーイカラー本体の赤外線）
 * 1. 光の試験: シリアルモニタから 1（見るだけ）か 2（返事をして、短い光を数える）を送ると始まる。0 で手紙に戻る。
 *    スコアは渡さず、「OK」も返さないので、実機のセーブは書きかわらない。
 * 2. 点のこうかん（0.6.0 から）: ホタルから預かった 134 文字を、実機の「そうしん」に答えて渡し、実機の 134 文字を受け取る。
 *    実機のハイスコアが書きかわる。始まるのは、使う人がホタルのボタンを押した時だけ。
 * Hachi.ino の waitUs と led を使うので、その後ろで読みこむ */
#pragma once

namespace pinball {

struct Range { uint16_t n, lo, hi; uint32_t sum; };
const uint16_t CALL_GAP = 325, CALL_SLACK = 25;   // 合図: 112us の光が 2 つ。始まりから始まりまで 325us
const uint16_t NOD_US = 112;                      // 返事: 112us 光る、112us 暗い、112us 光る
const uint16_t TAIL_US = 200;                     // [仮] 自分の光の余韻が消えるまで。相手は約 400us 後に話し始める
const uint16_t MID_US = 121;                      // 0 = 105us、1 = 138us の、まんなか
const uint16_t MARK_US = 180;                     // これより長い間かくは、まとまりの区切り
const uint16_t QUIET_US = 5000;                   // [仮] これだけ暗ければ、話は終わり
const uint16_t LIGHTS = 1078;                     // 全部読めた時の、光の数
const uint8_t  CHARS = 134;                       // 頭 2 + 中身 130 + 検算 2

// ---- 光の変わり目を、時計の部品（入力キャプチャ）で測る。0.5us きざみ ----
// D8 は、光が来ると LOW。次に待つ変わり目: 光り始め = 下がる、光り終わり = 上がる
static inline void waitStart() { TCCR1B &= ~_BV(ICES1); TIFR1 = _BV(ICF1); }
static inline void waitEnd()   { TCCR1B |= _BV(ICES1);  TIFR1 = _BV(ICF1); }
bool edge(uint16_t &at, uint16_t us) {            // us の間に変わり目が来なければ false
  uint16_t t = TCNT1;
  while (!(TIFR1 & _BV(ICF1))) if ((uint16_t)(TCNT1 - t) > us * 2) return false;
  at = ICR1;
  return true;
}

void clearR(Range &r) { r.n = 0; r.lo = 65535; r.hi = 0; r.sum = 0; }
void add(Range &r, uint16_t v) { r.n++; r.sum += v; if (v < r.lo) r.lo = v; if (v > r.hi) r.hi = v; }
void show(const Range &r) {                       // 中の数は 0.5us きざみ
  if (!r.n) { Serial.print(F("なし")); return; }
  Serial.print(r.sum / r.n / 2); Serial.print(F("us ("));
  Serial.print(r.lo / 2); Serial.print('-'); Serial.print(r.hi / 2); Serial.print(F(")  "));
  Serial.print(r.n); Serial.print(F("個"));
}

uint8_t text[CHARS];
uint16_t lights, chars, broken;                   // 見えた光、読めた文字、8 で割り切れなかったまとまり
Range on0, on1, gap0, gap1, call;                 // 光の長さと、間かく
uint16_t calls, others;

// 合図のあと、相手の話を最後まで読む
void readAll() {
  uint16_t s, e, next; uint8_t c = 0, bits = 0;
  lights = chars = broken = 0;
  clearR(on0); clearR(on1); clearR(gap0); clearR(gap1);
  waitStart();
  if (!edge(s, QUIET_US)) return;
  for (;;) {
    waitEnd();
    if (!edge(e, 2000)) return;
    waitStart();
    lights++;
    bool more = edge(next, QUIET_US);
    uint16_t w = e - s, p = next - s;
    if (!more || p > MARK_US * 2) {               // 区切り
      if (bits) broken++;
      bits = 0; c = 0;
      if (!more) return;
    } else {
      bool one = p > MID_US * 2;
      add(one ? on1 : on0, w); add(one ? gap1 : gap0, p);
      c = (uint8_t)(c << 1 | one);
      if (++bits == 8) { if (chars < CHARS) text[chars] = c; chars++; bits = 0; }
    }
    s = next;
  }
}

void score(const uint8_t *p) {                    // 6 文字、下の桁から。最後に 0 を 1 つ足すと画面の数字
  bool any = false;
  for (int8_t i = 5; i >= 0; i--)
    for (int8_t k = 4; k >= 0; k -= 4) {
      uint8_t d = (p[i] >> k) & 15;
      if (d || any) { Serial.print(d); any = true; }
    }
  Serial.println('0');
}

void report() {
  if (!lights) { Serial.println(F("返事をしましたが、続きの光が来ませんでした")); return; }
  uint16_t sum = 0;
  for (uint8_t i = 0; i < CHARS - 2; i++) sum += text[i];
  bool ok = chars == CHARS && !broken && text[0] == 0x5A && text[1] == 130 && text[132] == (uint8_t)sum && text[133] == (uint8_t)(sum >> 8);
  Serial.println(F("---- 受け取った光 ----"));
  Serial.print(F("光の数      : ")); Serial.print(lights); Serial.print(F(" / ")); Serial.println(LIGHTS);
  Serial.print(F("短い光 (25) : ")); show(on0); Serial.println();
  Serial.print(F("長い光 (40) : ")); show(on1); Serial.println();
  Serial.print(F("間かく (105): ")); show(gap0); Serial.println();
  Serial.print(F("間かく (138): ")); show(gap1); Serial.println();
  Serial.print(F("文字        : ")); Serial.print(chars); Serial.print(F(" / ")); Serial.println(CHARS);
  if (ok) {
    Serial.println(F("★ 合格！ 短い光を全部読めました（検算も OK）"));
    Serial.print(F("赤の 1 位: ")); score(text + 2);
    Serial.print(F("青の 1 位: ")); score(text + 2 + 65);
  } else Serial.println(F("まだ欠けています。距離を少し変えて、もう一度「そうしん」を押してください"));
  Serial.println();
}

uint8_t mode = 0;                                 // 0 = 手紙、1 = 見るだけ、2 = 返事をする
unsigned long shownAt;

void start(uint8_t m) {
  mode = m; calls = others = 0; clearR(call); shownAt = millis();
  if (m == 1) Serial.println(F("1 : ピンボールの光を見るだけ。0 で手紙に戻ります"));
  else if (m == 2) Serial.println(F("2 : ピンボールに返事をして、短い光を数えます。0 で手紙に戻ります"));
  else Serial.println(F("0 : いつものハチ（手紙）に戻りました"));
}

void run() {
  if (millis() - shownAt >= 2000) {               // 2 秒ごとに、見えたものを知らせる
    shownAt = millis();
    if (calls || others) {
      Serial.print(F("ピンボールの合図 ")); Serial.print(calls); Serial.print(F("回  光 ")); show(call);
      Serial.print(F("  ほかの光 ")); Serial.println(others);
    } else Serial.println(F("待っています…"));
    calls = others = 0; clearR(call);
    Serial.flush();
  }

  uint16_t s1, e1, s2, e2;
  bool got = false, read = false;
  waitStart();
  if (edge(s1, 10000)) {                          // 光が来るまでは、割りこみを止めない（millis が遅れるため）
    noInterrupts();
    got = true;
    waitEnd();
    bool pair = edge(e1, 2000);
    waitStart();
    pair = pair && edge(s2, 1000);
    if (pair) { waitEnd(); pair = edge(e2, 1000); }
    uint16_t p = (uint16_t)(s2 - s1) / 2;
    if (pair && p >= CALL_GAP - CALL_SLACK && p <= CALL_GAP + CALL_SLACK) {
      calls++; add(call, e1 - s1); add(call, e2 - s2);
      if (mode == 2) {
        waitUs(NOD_US);
        led(true); waitUs(NOD_US); led(false); waitUs(NOD_US);
        led(true); waitUs(NOD_US); led(false); waitUs(TAIL_US);
        readAll(); read = true;
      }
    } else {                                      // ほかの光。静かになるまで待つ
      others++;
      uint16_t k = 3000;
      do { waitStart(); } while (edge(s1, QUIET_US) && --k);
    }
    interrupts();
  }
  if (got) { digitalWrite(LED_BUILTIN, HIGH); }
  if (read) { report(); shownAt = millis(); calls = others = 0; clearR(call); }
  if (got) { digitalWrite(LED_BUILTIN, LOW); }
}

// ---- 点のこうかん（答える役） ----
// 出すとき。間かくは、始まりから始まりまで。ゲームが出す 105us と 138us は、ゲームが読める範囲のはしだったので、
// 試して見つけた範囲（0 = 98〜118us、1 = 138〜215us 以上）の内がわにする [決]
// 光る長さは、MusashiGB のコアでは、見える長さが 25〜90us なら読めた。実機でどう見えるかは、置き方で変わる。
// 渡しても「OK」が返らなかったら、次の「そうしん」で別の長さを試す。うまくいった長さは覚えておく [仮]
const uint16_t BIT0 = 108, BIT1 = 160;
const uint8_t WAYS = 5;
const uint8_t BIT_ONS[WAYS][2] = { {35, 35}, {30, 30}, {40, 40}, {25, 40}, {60, 60} };   // 0 と 1。実機で通ったのは 35us（2026-12-24）
const uint8_t MARK_ONS[WAYS] = { 98, 98, 98, 98, 112 };   // まとまりの始めと終わりの印
const uint8_t NOD_ONS[WAYS] = { 112, 80, 40, 150, 20 };     // 返事。始まりから始まりまでは、いつも 225us
uint8_t bitWay, nodWay;                           // 何番目の長さを使うか
const uint16_t HEAD = 240;                        // 始めの印の、始まりから次の始まりまで
const uint16_t AFTER_OK = 426, AFTER_HEAD = 230, AFTER_DATA = 235;   // 終わりの印から、次のまとまりまで
const uint16_t ANSWER_US = 160, REPLY_US = 150;   // 相手が話し終えてから、こちらが光るまで
enum { T_DONE, T_NOBODY, T_BROKEN = 3, T_STOPPED, T_UNSURE };

uint16_t due;                                     // 次に光り始める時刻
void at(uint16_t t) { while ((int16_t)(TCNT1 - t) < 0) {} }
void flash(uint16_t onUs, uint16_t allUs) {       // ずれがたまらないように、時刻を足していく
  at(due); led(true); at(due + onUs * 2); led(false); due += allUs * 2;
}
void say(const uint8_t *p, uint8_t n, uint16_t after) {
  const uint8_t *on = BIT_ONS[bitWay], mark = MARK_ONS[bitWay];
  flash(mark, HEAD);
  for (uint8_t k = 0; k < n; k++)
    for (uint8_t b = 0x80; b; b >>= 1) (p[k] & b) ? flash(on[1], BIT1) : flash(on[0], BIT0);
  flash(mark, after);
}
// n 文字読む。全部読めたら、最後の光が消えた時刻を end に入れる
uint8_t hear(uint8_t *to, uint8_t n, uint16_t &end, uint16_t firstUs) {
  uint16_t s, e, next; uint8_t c = 0, bits = 0, got = 0;
  waitStart();
  if (!edge(s, firstUs)) return 0;
  for (;;) {
    waitEnd();
    if (!edge(e, 1000)) return got;
    if (got == n) { end = e; return got; }        // 終わりの印まで来た
    waitStart();
    if (!edge(next, 1000)) return got;
    uint16_t p = next - s; s = next;
    if (p > MARK_US * 2) { if (bits) return got; continue; }
    c = (uint8_t)(c << 1 | (p > MID_US * 2));
    if (++bits == 8) { to[got++] = c; bits = 0; }
  }
}
bool sumOK(const uint8_t *p) {
  uint16_t sum = 0;
  for (uint8_t i = 0; i < CHARS - 2; i++) sum += p[i];
  return p[0] == 0x5A && p[1] == CHARS - 4 && p[132] == (uint8_t)sum && p[133] == (uint8_t)(sum >> 8);
}

bool called(uint16_t us) {                        // 実機の合図。見えたら、割りこみを止めたまま戻る
  uint16_t s1, e1, s2, e2;
  waitStart();
  if (!edge(s1, us)) return false;
  noInterrupts();
  waitEnd();
  bool pair = edge(e1, 2000);
  waitStart();
  pair = pair && edge(s2, 1000);
  if (pair) { waitEnd(); pair = edge(e2, 1000); }
  uint16_t p = (uint16_t)(s2 - s1) / 2;
  if (pair && p >= CALL_GAP - CALL_SLACK && p <= CALL_GAP + CALL_SLACK) { due = e2 + ANSWER_US * 2; return true; }
  uint16_t k = 3000;                              // ほかの光。静かになるまで待つ
  do { waitStart(); } while (edge(s1, QUIET_US) && --k);
  interrupts();
  return false;
}
// 合図に答えて、最後まで話す。mine = 渡す 134 文字、text = 受け取る 134 文字
uint8_t trade(const uint8_t *mine) {
  uint16_t end = 0; const uint8_t ok = 0; uint8_t back = 0xFF;
  const uint8_t on = NOD_ONS[nodWay];
  flash(on, NOD_US * 2 + 1); flash(on, on);
  waitUs(TAIL_US);
  chars = hear(text, CHARS, end, QUIET_US);
  if (!chars) nodWay = (nodWay + 1) % WAYS;        // 返事が届いていない
  if (chars != CHARS || !sumOK(text)) return T_BROKEN;   // 「OK」を返さないので、実機は何も変えない
  due = end + REPLY_US * 2;
  say(&ok, 1, AFTER_OK);
  say(mine, 2, AFTER_HEAD); say(mine + 2, CHARS - 4, AFTER_DATA); say(mine + CHARS - 2, 2, 0);
  waitUs(60);                                     // 自分の光の余韻が消えるまで。相手は約 160us 後に話し始める
  uint8_t n = hear(&back, 1, end, QUIET_US);
  if (n == 1 && back == 0) return T_DONE;
  bitWay = (bitWay + 1) % WAYS;
  return T_UNSURE;                                // 渡し終えたが、実機の「OK」が読めなかった
}

}  // namespace pinball
