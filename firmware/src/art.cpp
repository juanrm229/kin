#include "art.h"

namespace art {

// 14 x 15 sprite. '#' outline, 'o' body, 'X' eyes and mouth, '.' transparent
static const char* const KIN_SPRITE[15] = {
    "......##......", ".....#oo#.....", "......##......", "......#.......", "...########...",
    "..#oooooooo#..", ".#oooooooooo#.", ".#ooXXooXXoo#.", ".#ooXXooXXoo#.", ".#oooooooooo#.",
    ".#ooooXXoooo#.", "..#oooooooo#..", "...########...", "...#o#..#o#...", "...##....##..."};

struct Pen {
  Adafruit_GFX& g;
  uint16_t ink, paper;
  void px(int x, int y, int w, int h, bool dark) {
    g.fillRect(x * SCALE, SCENE_Y + y * SCALE, w * SCALE, h * SCALE, dark ? ink : paper);
  }
};

static void sprite(Pen& p, int x, int y, bool night, bool closed) {
  for (int r = 0; r < 15; r++)
    for (int c = 0; c < 14; c++) {
      char ch = KIN_SPRITE[r][c];
      if (ch == '.') continue;
      if (closed && r == 7 && ch == 'X') ch = 'o';
      bool dark;
      if (ch == 'o') dark = false;          // body is always light
      else if (ch == '#') dark = !night;    // outline vanishes into the dark room at night
      else dark = true;                     // eyes, mouth
      p.px(x + c, y + r, 1, 1, dark);
    }
}

void drawScene(Adafruit_GFX& g, const kin::World& W, uint16_t ink, uint16_t paper, int books) {
  Pen p{g, ink, paper};
  const int act = kin::activity(W);
  const bool night = act == 0;
  const bool fg = !night;  // dark lines by day, light lines by night
  const int n = kin::ownedCount(W);
  const uint32_t D = kin::dayOf(W.t);
  const bool rain = kin::isRainy(W, D);

  p.px(0, 0, 100, 62, night);
  // room
  p.px(1, 1, 98, 1, fg);
  p.px(1, 1, 1, 50, fg);
  p.px(98, 1, 1, 50, fg);
  p.px(1, 50, 98, 1, fg);
  for (int x = 4; x < 97; x += 8) p.px(x, 54, 4, 1, fg);

  // window
  p.px(6, 6, 19, 1, fg); p.px(6, 22, 19, 1, fg); p.px(6, 6, 1, 17, fg); p.px(24, 6, 1, 17, fg);
  p.px(15, 6, 1, 17, fg); p.px(6, 14, 19, 1, fg); p.px(5, 23, 21, 1, fg);
  if (night) {
    p.px(9, 9, 1, 1, false); p.px(20, 10, 1, 1, false); p.px(12, 18, 1, 1, false); p.px(21, 19, 1, 1, false);
  } else if (rain) {
    static const int RX[6] = {8, 11, 13, 17, 20, 22};
    for (int i = 0; i < 6; i++) p.px(RX[i], 8 + (i * 5) % 12, 1, 2, true);
  } else {
    p.px(19, 8, 3, 3, true); p.px(8, 18, 5, 1, true); p.px(9, 17, 3, 1, true);
  }
  if (n >= 10) {  // plant on the sill
    p.px(8, 20, 4, 3, fg); p.px(10, 16, 1, 4, fg); p.px(8, 17, 2, 1, fg); p.px(11, 15, 2, 1, fg);
  }
  if (n >= 3) {  // wall shelf with the museum on it
    p.px(30, 20, 24, 1, fg); p.px(31, 21, 1, 2, fg); p.px(52, 21, 1, 2, fg);
    int items = n < 6 ? n : 6;
    for (int i = 0; i < items; i++) {
      int h = 2 + (int)(kin::mix2(W.seed, (uint32_t)i, 11) % 3);
      p.px(31 + i * 4, 20 - h, 3, h, fg);
    }
  }
  // table
  p.px(32, 44, 14, 1, fg); p.px(33, 45, 1, 5, fg); p.px(44, 45, 1, 5, fg);
  if (W.museum[0].n) { p.px(35, 41, 3, 3, fg); p.px(38, 42, 1, 1, fg); }
  // books you finished lie on the table, the newest on top
  for (int i = 0; i < books && i < 4; i++) p.px(39 + (i & 1), 43 - i, 6 - (i & 1), 1, fg);
  if (W.museum[3].n) { p.px(8, 46, 9, 1, fg); p.px(9, 47, 1, 3, fg); p.px(15, 47, 1, 3, fg); }
  // bed or loft
  const bool loft = n >= 6;
  if (loft) {
    p.px(70, 24, 28, 1, fg);
    p.px(74, 21, 20, 3, fg); p.px(75, 22, 18, 1, !fg); p.px(75, 19, 4, 2, fg);
    p.px(66, 24, 1, 26, fg); p.px(69, 24, 1, 26, fg);
    for (int y = 28; y < 50; y += 4) p.px(66, y, 4, 1, fg);
  } else {
    p.px(72, 45, 25, 5, fg); p.px(73, 46, 23, 3, !fg); p.px(73, 43, 5, 2, fg);
  }
  // lamp
  if (W.museum[9].n) {
    p.px(52, 2, 1, 5, fg); p.px(50, 7, 5, 4, fg); p.px(51, 8, 3, 2, !fg);
    if (night)
      for (int y = 3; y < 24; y++)
        for (int x = 40; x < 64; x++) {
          int dx = x - 52, dy = y - 9, d2 = dx * dx + dy * dy;
          if (d2 > 16 && d2 < 49 && ((x + y) & 1) == 0) p.px(x, y, 1, 1, false);
          else if (d2 >= 49 && d2 < 110 && (x & 1) == 0 && (y & 1) == 0) p.px(x, y, 1, 1, false);
        }
  }
  // KIN
  if (night) {
    int bx = 79, by = loft ? 7 : 31;
    sprite(p, bx, by, true, true);
    p.px(bx - 2, by + 9, 18, 6, false);  // blanket, light on the dark room
    p.px(bx - 1, by + 10, 16, 1, true);
    int zx = 95, zy = by - 2;
    p.px(zx, zy, 3, 1, false); p.px(zx + 1, zy + 1, 1, 1, false); p.px(zx, zy + 2, 3, 1, false);
  } else {
    static const int AX[6] = {0, 47, 10, 38, 18, 47};
    sprite(p, AX[act], 35, false, false);
  }
}

}  // namespace art
