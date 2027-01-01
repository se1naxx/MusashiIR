/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 KuroiLoliko (MusashiGBProject) */
/* Gift.h - ハチの話し方のひとつ：クリスタルの「ふしぎなおくりもの」（ゲームボーイカラー本体の赤外線、0.8.0 から）
 * 運ぶだけ。MusashiGB の中のクリスタルが決めた 58 文字を先に預かり、実機が話しかけてきたら答えて渡し、実機の 58 文字を受け取る。
 * 中身は作らない・書きかえない・ためない（1 回渡したら忘れる）。ハチはいつも答える役なので、ハチどうしでは始まらない。
 * 回数の決まり（同じ相手とは 1 日 1 回など）は、ゲームが自分で見ている。
 * Pinball.h の edge などを使うので、その後ろで読みこむ */
#pragma once

namespace gift {
using pinball::edge; using pinball::waitStart; using pinball::waitEnd; using pinball::due; using pinball::at;

const uint8_t A = 15, B = 43, CHARS = A + B;      // 2 つのまとまり。どちらにも、持ち主の番号と名前が入っている
// 読むとき。ゲームの間かく（始まりから始まりまで）は 0 = 183us、1 = 366us、印のあと = 748us か 916us
const uint16_t MID_US = 275, MARK_US = 600;       // [決] それぞれのまんなか
const uint16_t CALL_GAP = 732, CALL_SLACK = 80;   // [決] 呼びかけ：122us の光が 2 つ
// 出すとき。どれもゲームと同じ長さ。MusashiGB のコアで振ると、光る長さは 30〜170us、0 は 100〜250us、1 は 300〜680us まで読めた
const uint16_t BIT0 = 183, BIT1 = 366, ON_US = 65;
const uint16_t MARK_ON = 122, HEAD = 916, HEAD0 = 748, END_ON = 137, NEXT = 778;
// 相手の光が消えてから、こちらが光るまで。ゲームと同じ長さ
const uint16_t ANSWER_US = 1907, CALL_US = 2411, OK_US = 2563, MORE_US = 2579, TALK_US = 3952;
const uint16_t WAIT_US = 20000;                   // [仮] 相手が話し始めるのを待つ長さ。ゲームは長くても 4ms
const uint16_t ECHO_US = 300;                     // [仮] 自分の光の余韻が消えるまで。相手は 1.9ms より前には話さない
enum { T_DONE, T_NOBODY, T_BROKEN = 3, T_STOPPED, T_UNSURE };

uint8_t text[CHARS], chars;                       // 実機の中身と、読めた数
uint16_t lastEnd;                                 // 最後の光（相手のでも、こちらのでも）が消えた時刻

void flash(uint16_t onUs, uint16_t allUs) { at(due); led(true); at(due + onUs * 2); led(false); lastEnd = due + onUs * 2; due += allUs * 2; }
void part(const uint8_t *p, uint8_t n, bool last) {
  flash(MARK_ON, n ? HEAD : HEAD0);
  for (uint8_t k = 0; k < n; k++) for (uint8_t b = 0x80; b; b >>= 1) flash(ON_US, (p[k] & b) ? BIT1 : BIT0);
  flash(END_ON, last ? END_ON : NEXT);
}
// n 文字のまとまりを 1 つ読む
bool hear(uint8_t *to, uint8_t n, uint16_t firstUs) {
  uint16_t s, e, next;
  waitStart();
  if (!edge(s, firstUs)) return false;
  for (uint16_t k = 0; k <= (uint16_t)n * 8; k++) {
    waitEnd();   if (!edge(e, 500)) return false;
    waitStart(); if (!edge(next, 1300)) return false;
    uint16_t p = next - s; s = next;
    if (!k) { if (p < MARK_US * 2) return false; continue; }     // 始めの印
    if (p > MARK_US * 2) return false;
    uint8_t &c = to[(k - 1) / 8];
    c = (uint8_t)(c << 1 | (p > MID_US * 2));
  }
  waitEnd(); if (!edge(e, 500)) return false;                    // 終わりの印
  lastEnd = e;
  return true;
}
// 呼びかけの 2 つ目までを見る。1 つ目の光り始めの時刻は s
bool pairFrom(uint16_t s) {
  uint16_t e, s2;
  waitEnd();   if (!edge(e, 500)) return false;
  waitStart(); if (!edge(s2, 1300)) return false;
  waitEnd();   if (!edge(e, 500)) return false;
  uint16_t p = (uint16_t)(s2 - s) / 2;
  lastEnd = e;
  return p >= CALL_GAP - CALL_SLACK && p <= CALL_GAP + CALL_SLACK;
}
void two(uint16_t afterUs) { due = lastEnd + afterUs * 2; flash(MARK_ON, CALL_GAP); flash(MARK_ON, MARK_ON); waitUs(ECHO_US); }
bool callBack() {                                 // こちらから呼んで、答えを待つ（話す番が来た時だけ）
  uint16_t s;
  two(CALL_US); waitStart();
  return edge(s, WAIT_US) && pairFrom(s);
}
bool called() {                                   // 話の途中で、また呼ばれて答える
  uint16_t s;
  waitStart();
  if (!edge(s, WAIT_US) || !pairFrom(s)) return false;
  two(ANSWER_US);
  return true;
}
void yes() { static const uint8_t k = 0x6C; due = lastEnd + OK_US * 2; part(&k, 1, true); waitUs(ECHO_US); }
bool heardYes() { uint8_t k = 0; return hear(&k, 1, WAIT_US) && k == 0x6C; }

// 1 回の話を受け取る。1 = できた、0 = 切れた、2 = 中身のない話（相手が終わりにした）
uint8_t take(uint8_t *to, uint8_t n) {
  uint8_t h[2], s[2], got = 2; uint16_t sum = 0x5A;
  if (!hear(h, 2, WAIT_US) || h[0] != 0x5A) return 0;
  if (h[1]) {
    if (h[1] != n || !hear(to, n, 1300) || !hear(s, 2, 1300)) return 0;
    sum += n;
    for (uint8_t i = 0; i < n; i++) sum += to[i];
    if (s[0] != (uint8_t)sum || s[1] != (uint8_t)(sum >> 8)) return 0;      // 6C を返さないので、実機は何も変えない
    yes(); got = 1;
    if (!hear(h, 2, WAIT_US)) return 0;
  }
  if (h[0] != 0x5A || h[1] || !hear(h, 0, 1300) || !hear(s, 2, 1300) || s[0] != 0x5A || s[1]) return 0;
  yes();
  return got;
}
bool give(const uint8_t *p, uint8_t n) {
  static const uint8_t none[2] = { 0x5A, 0 };
  uint8_t h[2] = { 0x5A, n }, s[2]; uint16_t sum = 0x5A + n;
  for (uint8_t i = 0; i < n; i++) sum += p[i];
  s[0] = sum; s[1] = sum >> 8;
  due = lastEnd + TALK_US * 2;
  part(h, 2, false); part(p, n, false); part(s, 2, true); waitUs(ECHO_US);
  if (!heardYes()) return false;
  due = lastEnd + MORE_US * 2;
  part(none, 2, false); part(none, 0, false); part(none, 2, true); waitUs(ECHO_US);
  return heardYes();
}

// 実機の最初の呼びかけ。見えたら、割りこみを止めたまま戻る
bool first(uint16_t us) {
  uint16_t s;
  waitStart();
  if (!edge(s, us)) return false;
  noInterrupts();
  if (pairFrom(s)) return true;
  uint16_t k = 3000;                              // ほかの光。静かになるまで待つ
  do { waitStart(); } while (edge(s, pinball::QUIET_US) && --k);
  interrupts();
  return false;
}
// 呼びかけに答えて、最後まで話す。mine = 渡す 58 文字。先の 15 文字、あとの 43 文字の 2 回に分けて、同じ形で話す
uint8_t trade(const uint8_t *mine) {
  static const uint8_t CA = 0xCA, AC = 0xAC;
  uint8_t c = 0;
  chars = 0;
  two(ANSWER_US);
  for (uint8_t at0 = 0, n = A; ; at0 = A, n = B) {
    bool late = at0;                              // 2 回目
    if (take(&c, 1) != 1 || c != CA) return T_BROKEN;
    if (!callBack() || !give(&AC, 1) || !called() || take(text + at0, n) != 1) return T_BROKEN;
    chars = at0 + n;
    if (late && memcmp(text + 1, text + A + 1, A - 1)) return T_BROKEN;      // 2 つのまとまりの持ち主がちがう
    if (!callBack() || !give(&CA, 1) || !called() || take(&c, 1) != 1 || c != AC) return T_BROKEN;
    if (!callBack() || !give(mine + at0, n)) return late ? T_UNSURE : T_BROKEN;
    if (!called() || take(&c, 1) != 2) return late ? T_UNSURE : T_BROKEN;
    if (late) return T_DONE;
    if (!called()) return T_BROKEN;
  }
}
}  // namespace gift
