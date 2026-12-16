#pragma once
#include "app.h"

namespace glass {
enum Style { Header, Counter, Pad, Selected, Mistake, Arrow, Halo, FloorShade, Notice, Retry };
// Maps a glass panel to the heads-up display, with space for its outer bloom.
void panel(App&,Style,float cx,float cy,float w,float h,float alpha=1);
void floor(App&,int lane, Style,float center,float width,float lift,float part,float enter);
}
