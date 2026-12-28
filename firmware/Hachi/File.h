// KISS メニューの「送信」から、手紙のファイルを預かる（0.8.0 から）
//
// 送る側のゲームは、相手の「ファイルの棚」を順に動かす命令を送ってくる。ハチは、決まった順番の時だけ、
// 決まった返事をする。命令が指す場所には、何も書かない（書く棚を持っていない）。
// 預かるのは手紙だけ。大きさか頭の印がちがうファイルは、途中で返事をやめる。その時、実機のポイントは変わらない。
// 終わりまで進むと、実機のポイントと回数は、ふつうに友だちへ送った時と同じように動く。
namespace file {
const uint8_t NAME = 14, HEAD = 46, BODY = 136;
const uint8_t AT_HEAD = 1 + NAME, AT_BODY = AT_HEAD + HEAD, AT_LAST = AT_BODY + BODY, BYTES = AT_LAST + 1;
uint8_t box[BYTES];                            // 名前の長さ、名前、見出しの続き、本文、しめくくり
uint8_t stage;                                 // 何番目の命令を待っているか。0 = 始まっていない
bool got;                                      // 終わりまで預かった

bool answerWith(const uint8_t *a, uint8_t n) {
  if (!helloAsSender()) return false;
  uint8_t sum = 0;
  for (uint8_t i = 0; i < n; i++) { sendByte(a[i]); sum += a[i]; }
  sendByte((uint8_t)-sum);
  return true;
}
// 見出しの 256 文字。送る側は、中身を見ずに送り返してくるだけなので、0 を返す
void blank() { for (uint16_t i = 0; i <= 256; i++) sendByte(0); }
int skip(uint16_t cnt) {                       // 読むだけで、しまわない
  uint8_t sum = 0; int hole = 0;
  for (uint16_t i = 0; i <= cnt; i++) {
    int c = readByte();
    if (c == -1) return NG_BYTE;
    if (c == -2) { hole++; c = 0; }
    sum += c;
  }
  return hole > 1 ? NG_BYTE : !hole && sum ? NG_SUM : OK_NEXT;
}
int shelf(uint8_t a, uint8_t e, uint8_t f, uint8_t g, uint8_t h) {
  const uint8_t s[8] = { a, 0, 0, 0xC5, e, f, g, h };
  return answerWith(s, 8) ? OK_NEXT : NG_CALL;
}
int note() {                                   // 「いま何段目」の 1 文字
  uint8_t v; int r = readBlock(&v, 1);
  if (r == OK_NEXT) sendByte((uint8_t)-v);
  return r;
}
int part(uint8_t at, uint8_t cnt) {
  int r = readBlock(box + at, cnt);
  return r == OK_NEXT ? shelf(0x80, cnt, 0xC4, cnt, 0) : r;
}

// 命令 1 つ。順番も中身も、手紙のファイルの時と同じでなければ、答えない
int next() {
  static const uint8_t ORDER[] = { 0x08, 0x0B, 0x00, 0x02, 0x0B, 0x03, 0x08, 0x04, 0x0A, 0x0A, 0x04, 0x0A, 0x0B, 0x00 };
  if (stage >= sizeof ORDER || pk[1] != ORDER[stage]) return NG_CMD;
  uint8_t cnt = pk[6]; int r = NG_CMD;
  switch (stage) {
    case 0: {
      static const uint8_t me[16] = { 0, 2, 'G','B',' ','K','I','S','S',' ','M','E','N','U', 0x20, 1 };
      if (cnt == sizeof me) r = answerWith(me, sizeof me) ? OK_NEXT : NG_CALL;
      break;
    }
    case 1: case 4: case 12: if (cnt == 1) r = note(); break;
    case 2: r = OK_NEXT; break;
    case 3:                                    // 「この名前のファイルはある？」 → 「ない」
      if (cnt < 3 || cnt > NAME) break;
      memset(box, 0, BYTES); box[0] = cnt;
      r = readBlock(box + 1, cnt);
      if (r != OK_NEXT) break;
      if (box[1] != 0x81 || box[2] != 0x0F) { r = NG_CMD; break; }      // 手紙の印
      r = shelf(0x90, cnt, 0xC4, 0, 0);
      if (r == OK_NEXT) blank();
      break;
    case 5:                                    // 「作って」。手紙は、いつも本文 136 文字、1 エリア
      if (pk[4] != BODY || pk[5] || pk[7] != 1) break;
      r = skip(256);
      if (r == OK_NEXT) r = shelf(0x80, 0x0C, 0xC5, 0, 0x77);
      if (r == OK_NEXT) blank();
      break;
    case 6: {
      static const uint8_t where[2] = { 5, 2 };
      if (cnt == sizeof where) r = answerWith(where, sizeof where) ? OK_NEXT : NG_CALL;
      break;
    }
    case 7: case 10: r = shelf(0xC0, pk[4], pk[5], 0x37, 0); break;
    case 8: if (cnt == HEAD) r = part(AT_HEAD, HEAD); break;
    case 9: if (cnt == BODY) r = part(AT_BODY, BODY); break;
    case 11: if (cnt == 1) r = part(AT_LAST, 1); break;
    case 13: got = true; r = OK_CLOSE; break;
  }
  if (r == OK_NEXT) stage++;
  return r;
}
}
