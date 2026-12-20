#ifndef GAME_CLIENT_COMPONENTS_MEOW_H
#define GAME_CLIENT_COMPONENTS_MEOW_H

#include <base/color.h>
#include <base/vmath.h>

#include <engine/shared/config.h>

class IGraphics;
class ITextRender;

namespace Meow
{
	inline const ColorRGBA COLORS[] = {
		ColorRGBA(1.0f, 0.30f, 0.55f),
		ColorRGBA(0.65f, 0.52f, 1.0f),
		ColorRGBA(0.22f, 0.83f, 0.83f),
		ColorRGBA(1.0f, 0.63f, 0.25f)};

	inline ColorRGBA Accent() { return COLORS[g_Config.m_MeowAccent]; }

	struct CTrailPalette
	{
		const char *m_pName;
		int m_Count;
		unsigned m_aColors[7];

		ColorRGBA Color(int Stripe) const
		{
			return m_Count ? ColorRGBA(m_aColors[Stripe % m_Count]) : Accent();
		}
	};

	// Indices are stored in settings_meow.cfg. Repeated colors give wider bands.
	inline constexpr CTrailPalette TRAIL_PALETTES[] = {
		{"Accent", 0, {}},
		{"Rainbow", 7, {0xff5252, 0xff9f40, 0xffed57, 0x58ee82, 0x52dfff, 0x906cff, 0xff65cf}},
		{"Trans flag", 5, {0x5bcefa, 0xf5a9b8, 0xffffff, 0xf5a9b8, 0x5bcefa}},
		{"Pride flag", 6, {0xe40303, 0xff8c00, 0xffed00, 0x008026, 0x004dff, 0x750787}},
		{"Bisexual", 5, {0xd60270, 0xd60270, 0x9b4f96, 0x0038a8, 0x0038a8}},
		{"Pansexual", 3, {0xff218c, 0xffd800, 0x21b1ff}},
		{"Lesbian", 5, {0xd52d00, 0xff9a56, 0xffffff, 0xd362a4, 0xa30262}},
		{"Nonbinary", 4, {0xfff430, 0xffffff, 0x9c59d1, 0x2d2d2d}},
		{"Asexual", 4, {0x000000, 0xa3a3a3, 0xffffff, 0x800080}},
		{"Genderfluid", 5, {0xff76a4, 0xffffff, 0xc011d7, 0x000000, 0x2f3cbe}},
		{"Aurora", 5, {0x5effc3, 0x2de1ef, 0x528aff, 0x9762ff, 0xe9a4ff}},
		{"Sunset", 5, {0xffdf71, 0xff984d, 0xff576e, 0xd74aaa, 0x883fd5}}};

	inline int TrailPalette()
	{
		// Older builds saved rainbow as a ribbon shape.
		return g_Config.m_MeowTrailStyle == 1 && g_Config.m_MeowTrailPalette == 0 ? 1 : g_Config.m_MeowTrailPalette;
	}

	inline constexpr int MAX_TITLE_CHARS = 24;
	void DrawTitle(IGraphics *pG, ITextRender *pText, const char *pTitle, vec2 BottomCenter, float MaxWidth, float Time);

	// The following drawing functions take part in an untextured quad batch.
	void Star(IGraphics *pG, vec2 Pos, float Radius, float Angle, ColorRGBA Color, int Points = 5);
	void Heart(IGraphics *pG, vec2 Pos, float Radius, ColorRGBA Color);
	void Buddy(IGraphics *pG, vec2 Pos, float Radius, float Time, int Side);
	void Burst(IGraphics *pG, vec2 Pos, float Age, float Size);
	void Trail(IGraphics *pG, vec2 From, vec2 To, vec2 &Edge, float Fade, float Time, float Size, int Sample);
	void Weather(IGraphics *pG, vec2 Origin, vec2 Size, float Time, float Scale);
}

#endif
