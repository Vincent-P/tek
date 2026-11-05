#pragma once
#include <stdint.h>
#include "maths.h"

#define DD_POINTS_CAPACITY 128
#define DD_LINES_CAPACITY 1024

struct DebugDraw
{
	Float3 points[DD_POINTS_CAPACITY];
	uint32_t points_length;
	Float3 lines_from[DD_LINES_CAPACITY];
	Float3 lines_to[DD_LINES_CAPACITY];
	uint32_t lines_col[DD_LINES_CAPACITY];
	uint32_t lines_length;
};
extern struct DebugDraw g_dd;

// AABBGGRR
#define DD_RED   (uint32_t)0xff0000ff
#define DD_GREEN (uint32_t)0xff00ff00
#define DD_BLUE  (uint32_t)0xffff8800
#define DD_WHITE (uint32_t)0xffffffff
#define DD_BLACK (uint32_t)0xff000000

#define DD_HALF_ALPHA    (uint32_t)0x80ffffff
#define DD_QUARTER_ALPHA (uint32_t)0x40ffffff

void debug_draw_reset(void);
void debug_draw_point(Float3 p);
void debug_draw_line(Float3 from, Float3 to, uint32_t color);
void debug_draw_cylinder(Float3 center, float radius, float height, uint32_t color);
