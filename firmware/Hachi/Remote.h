/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 KuroiLoliko (MusashiGBProject)
 * etc_Plug-in: MusashiGB の公式プラグイン集 / official plugins for MusashiGB */
/* Remote.h — テレビなどのリモコンの光を、見えたとおりに写してパソコンへ送る（0.7.0 から）。Hachi.ino から読み込む。
 * どのリモコンか、どのボタンかは調べない。光がついた時刻と長さだけを測る。38kHz の細かい点めつは、1 つの光としてまとめる。 */
#ifndef REMOTE_H
#define REMOTE_H
namespace remote {

const uint16_t CARRIER_US = 24;                   // [決] 38kHz の暗い間は 18us より短い。これより暗ければ、光はそこで終わり
const uint16_t TALK_US = 60;                      // [決] 38kHz なら 26us ごとに光る。ゲームどうしの光は 105us より間があく
const uint16_t LONG_US = 200;                     // [決] ゲームどうしの光は 1 つ 112us まで。リモコンの最初の光は、短い形（デノンなど）でも 1 つ 264us ある
const uint16_t JOIN_US = 100;                     // [仮] 光っている間に、これより短い暗さがあっても、1 つの光とする。リモコンのすき間は 400us より長い
const uint16_t REST_US = 5000;                    // [仮] これだけ暗ければ、たまった分をすぐ送る
const uint32_t LEAVE_US = 300000;                 // [仮] これだけ暗ければ、リモコンは離れた
const uint32_t CUT_US = 100000;                   // 光りっぱなしの時は、ここで切って送る
const uint8_t  GROUP = 8;                         // 1 行に入れる光の数
const uint8_t  KEEP = 32;                         // 送るのを待てる数（2 のべき乗）

struct Burst { uint32_t at, len; };               // us
Burst  box[KEEP];
uint8_t head, tail;                               // tail から head の手前までが、まだ送っていない分
uint16_t lost;                                    // 送るのが間に合わず、捨てた数
uint16_t was; uint32_t ticks;                     // 0.5us ずつ進む時計を、32 ビットにのばす。33ms より前に、必ずもう一度読む

inline uint32_t now() { uint16_t t = TCNT1; ticks += (uint16_t)(t - was); was = t; return ticks >> 1; }

// いま光っているか、前に見てから光ったか。よそ見の間の短い光も、時計の部品（入力キャプチャ）が覚えている
inline bool seen() {
  bool s = light() || (TIFR1 & _BV(ICF1));
  if (s) TIFR1 = _BV(ICF1);
  return s;
}

void put(uint32_t at, uint32_t len) {
  if ((uint8_t)(head - tail) >= KEEP) { lost++; return; }
  Burst &b = box[head++ & (KEEP - 1)];
  b.at = at; b.len = len;
}

// ---- 送る。1 回に 1 文字だけ作って、すぐ光を見に戻る。まとめて作ると、その間の光を見のがす ----
// @B,<始まりの時刻 us、16進 8 けた>,<（そこからの時間、長さ）を 4us きざみの 16進 4 けたずつ、8 組まで>
uint8_t kind, pos, many, sum;                     // kind: 0 = 送っていない、'B'、'L'。many = この行に入れる光の数
uint16_t part;                                    // いま送っている 4 けた。上から 1 けたずつ使う
char hex(uint8_t v) { v &= 15; return v < 10 ? '0' + v : 'A' - 10 + v; }
void begin(uint8_t k) {
  kind = k; pos = 0; sum = 0; many = 0;
  uint32_t at = box[tail & (KEEP - 1)].at;
  if (k == 'B') while (many < GROUP && (uint8_t)(tail + many) != head && box[(tail + many) & (KEEP - 1)].at - at < 250000UL) many++;
}
char next() {
  uint8_t p = pos++, end = kind == 'B' ? 12 + many * 8 : 2;
  char c;
  if (p < end) {
    if (p == 0) return '@';
    if (p == 1) c = kind;
    else if (p == 2 || p == 11) c = ',';
    else {
      uint8_t k = p < 11 ? p - 3 : p - 12;        // 何けた目か
      if (!(k & 3)) {
        Burst &first = box[tail & (KEEP - 1)], &b = box[(tail + (k >> 3)) & (KEEP - 1)];
        if (p < 11) part = k ? (uint16_t)first.at : (uint16_t)(first.at >> 16);
        else part = (uint16_t)((k & 4 ? b.len : b.at - first.at) >> 2);
      }
      c = hex(part >> 12); part <<= 4;
    }
    sum ^= (uint8_t)c;
    for (uint8_t i = 0; i < 8; i++) sum = (sum & 0x80) ? (uint8_t)(sum << 1) ^ 0x07 : (uint8_t)(sum << 1);
    return c;
  }
  switch (p - end) {
    case 0: return '*';
    case 1: return hex(sum >> 4);
    case 2: return hex(sum);
    case 3: return '\r';
  }
  tail += many; kind = 0;
  return '\n';
}

// 光がついたところから、つづけて光っている長さを見る。リモコンなら true。start は、ついた時刻。
// 手紙の光は、まぶしいと余韻がのびて 1 つにつながって見える。だから、光りなおすまでの間も見て分ける
bool first(uint32_t &start) {
  TCCR1B &= ~_BV(ICES1); TIFR1 = _BV(ICF1);       // D8 は、光がつくと下がる
  uint16_t lit = was = TCNT1; ticks = 0; head = tail = 0; lost = 0; kind = 0;
  start = now();
  uint32_t last = start;
  for (;;) {
    uint32_t t = now();
    if (TIFR1 & _BV(ICF1)) {
      uint16_t at = ICR1; TIFR1 = _BV(ICF1);
      if ((uint16_t)(at - lit) > TALK_US * 2) return false;
      lit = at; last = t;
    }
    if (light()) { last = t; if (t - start >= LONG_US) return true; }
    else if (t - last > CARRIER_US) return false;
  }
}

// リモコンの光が続く間、写して送る
void run(uint32_t start) {
  bool on = true; uint32_t last = start, told = start - 1000000UL;
  for (;;) {
    uint32_t t = now();
    if (seen()) {
      if (!on) { on = true; start = t; }
      last = t;
      if (t - start >= CUT_US) { put(start, t - start); start = t; }
    } else if (on && t - last > JOIN_US) { on = false; if (last > start) put(start, last - start); }
    if (kind) { if (Serial.availableForWrite() > 0) Serial.write(next()); continue; }
    uint8_t n = head - tail;
    if (n >= GROUP || (n && !on && t - last > REST_US)) { begin('B'); continue; }
    if (t - told >= 200000UL) { told = t; begin('L'); continue; }   // 古いホタルのために、「光が見えた」も続ける
    if (!on && !n && t - last > LEAVE_US) return;
  }
}
}
#endif
