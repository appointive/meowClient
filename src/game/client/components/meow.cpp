#include "meow.h"

#include <base/str.h>

#include <engine/graphics.h>
#include <engine/textrender.h>

#include <algorithm>
#include <cmath>

namespace
{
	void Quad(IGraphics *pG, vec2 A, vec2 B, vec2 C, vec2 D, ColorRGBA Color)
	{
		pG->SetColor(Color);
		IGraphics::CFreeformItem Item(A, B, C, D);
		pG->QuadsDrawFreeform(&Item, 1);
	}

	void Disc(IGraphics *pG, vec2 Pos, float Radius, ColorRGBA Color)
	{
		pG->SetColor(Color);
		pG->DrawCircle(Pos.x, Pos.y, Radius, 16);
	}

	ColorRGBA Prism(float Hue, float Alpha)
	{
		return color_cast<ColorRGBA>(ColorHSLA(Hue - std::floor(Hue), 0.96f, 0.69f, Alpha));
	}
}

void Meow::DrawTitle(IGraphics *pG, ITextRender *pText, const char *pTitle, vec2 BottomCenter, float MaxWidth, float Time)
{
	char aText[sizeof(g_Config.m_MeowTitle)];
	str_utf8_truncate(aText, sizeof(aText), str_utf8_skip_whitespaces(pTitle), MAX_TITLE_CHARS);
	str_sanitize_cc(aText);
	str_utf8_trim_right(aText);
	if(!aText[0])
		return;

	const auto &Palette = TRAIL_PALETTES[g_Config.m_MeowTitlePalette];
	const ColorRGBA aCustom[] = {color_cast<ColorRGBA>(ColorHSLA(g_Config.m_MeowTitleStart)), color_cast<ColorRGBA>(ColorHSLA(g_Config.m_MeowTitleEnd))};
	const int Count = Palette.m_Count ? Palette.m_Count : 2;
	auto Stripe = [&](int i) { return Palette.m_Count ? Palette.Color(i) : aCustom[i % 2]; };
	const int Motion = g_Config.m_MeowTitleMotion;
	const float Phase = Motion == 0 ? 0.0f : std::fmod(Time * g_Config.m_MeowTitleSpeed / 500.0f, 1.0f);
	const int Chars = (int)str_utf8_offset_bytes_to_chars(aText, str_length(aText));
	CTextCursor Cursor;
	Cursor.m_vColorSplits.reserve(Chars);
	for(int i = 0, Byte = 0; i < Chars; ++i, Byte = str_utf8_forward(aText, Byte))
	{
		const float Across = Chars == 1 || Motion == 2 ? 0.0f : (float)i / (Motion == 1 ? Chars : Chars - 1);
		const float Position = Phase * Count + Across * (Motion == 1 ? Count : Count - 1);
		const int Band = (int)Position;
		const float Blend = Position - Band;
		const ColorRGBA A = Stripe(Band);
		const ColorRGBA B = Stripe(Band + 1);
		ColorRGBA Color(mix(A.r, B.r, Blend), mix(A.g, B.g, Blend), mix(A.b, B.b, Blend));
		// Keep dark flag bands legible against the badge. The strip uses the exact colors.
		const float Brightness = 0.25f * Color.r + 0.6f * Color.g + 0.15f * Color.b;
		const float Lift = Brightness < 0.57f ? (0.57f - Brightness) / (1.0f - Brightness) : 0.0f;
		Color = ColorRGBA(mix(Color.r, 1.0f, Lift), mix(Color.g, 1.0f, Lift), mix(Color.b, 1.0f, Lift));
		// Text color splits use UTF-8 byte offsets, one per rendered character.
		Cursor.m_vColorSplits.emplace_back(Byte, 1, Color);
	}

	const unsigned OldFlags = pText->GetRenderFlags();
	pText->SetRenderFlags(TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | TEXT_RENDER_FLAG_NO_FIRST_CHARACTER_X_BEARING | TEXT_RENDER_FLAG_NO_LAST_CHARACTER_ADVANCE);
	float Size = g_Config.m_MeowTitleSize;
	float Width = pText->TextWidth(Size, aText);
	if(Width > MaxWidth)
	{
		Size *= MaxWidth / Width;
		Width = pText->TextWidth(Size, aText);
	}
	const float X = BottomCenter.x - Width / 2;
	const float Y = BottomCenter.y - Size - 7;
	if(g_Config.m_MeowTitleBadge)
	{
		pG->DrawRect(X - 9, Y - 4, Width + 18, Size + 11, ColorRGBA(0.03f, 0.04f, 0.10f, 0.88f), IGraphics::CORNER_ALL, 7);
		const float BandWidth = (Width + 2.0f) / Count;
		pG->TextureClear();
		pG->QuadsBegin();
		for(int i = 0; i < Count; ++i)
		{
			pG->SetColor(Stripe(i));
			IGraphics::CQuadItem Band(X - 1 + i * BandWidth, BottomCenter.y - 4, BandWidth, 2);
			pG->QuadsDrawTL(&Band, 1);
		}
		pG->QuadsEnd();
	}
	const ColorRGBA OldOutline = pText->GetTextOutlineColor();
	pText->TextOutlineColor(0, 0, 0, 0.8f);
	Cursor.SetPosition(vec2(X, Y));
	Cursor.m_FontSize = Size;
	Cursor.m_Flags = TEXTFLAG_RENDER | TEXTFLAG_DISALLOW_NEWLINE;
	pText->TextEx(&Cursor, aText);
	pText->TextOutlineColor(OldOutline);
	pText->SetRenderFlags(OldFlags);
}

void Meow::Star(IGraphics *pG, vec2 Pos, float Radius, float Angle, ColorRGBA Color, int Points)
{
	const float Step = pi / Points;
	vec2 Last = Pos + direction(Angle - Step) * (Radius * 0.48f);
	for(int i = 0; i < Points; ++i)
	{
		const vec2 Tip = Pos + direction(Angle) * Radius;
		const vec2 Next = Pos + direction(Angle + Step) * (Radius * 0.48f);
		Quad(pG, Pos, Last, Next, Tip, Color);
		Last = Next;
		Angle += Step * 2;
	}
}

void Meow::Heart(IGraphics *pG, vec2 Pos, float Radius, ColorRGBA Color)
{
	for(int Side : {-1, 1})
		Disc(pG, Pos + vec2(Side * 0.42f, -0.29f) * Radius, Radius * 0.55f, Color);
	const vec2 Tip = Pos + vec2(0, Radius);
	Quad(pG, Pos + vec2(-0.88f, 0) * Radius, Pos + vec2(0.88f, 0) * Radius, Tip, Tip, Color);
}

void Meow::Buddy(IGraphics *pG, vec2 Pos, float Radius, float Time, int Side)
{
	const int Kind = g_Config.m_MeowBuddy;
	if(!Kind)
		return;

	Pos.y += std::sin(Time * 3.8f) * Radius * 0.22f;
	const ColorRGBA Ink(0.08f, 0.06f, 0.17f);
	const ColorRGBA Cream(1.0f, 0.94f, 0.94f);
	const ColorRGBA Fur = Kind == 1 ? Ink : Kind == 2 ? Accent() :
							    Cream;
	const ColorRGBA Eyes = Kind == 1 ? Cream : Ink;
	auto At = [&](float X, float Y) { return Pos + vec2(X * Side, Y) * Radius; };
	Disc(pG, Pos, Radius * 1.53f, Accent().WithAlpha(0.14f));
	if(Kind == 1)
	{
		for(int i = 0; i <= 8; ++i)
			Disc(pG, At(0.78f + 0.094f * i, 0.39f - 0.15f * std::sin(i * 0.65f + Time * 4)), Radius * 0.14f, Fur);
	}
	for(float Sign : {-1.0f, 1.0f})
	{
		if(Kind == 1)
		{
			const vec2 Tip = At(Sign * 0.87f, -1.31f);
			Quad(pG, Tip, Tip, At(Sign * 0.94f, -0.22f), At(Sign * 0.04f, -0.78f), Fur);
			const vec2 Inner = At(Sign * 0.76f, -1.07f);
			Quad(pG, Inner, Inner, At(Sign * 0.8f, -0.48f), At(Sign * 0.42f, -0.74f), Accent());
		}
		else if(Kind == 3)
		{
			for(int i = 0; i < 5; ++i)
				Disc(pG, At(Sign * (0.32f + 0.064f * i), -0.72f - i * 0.22f), Radius * 0.28f, Fur);
			Disc(pG, At(Sign * 0.56f, -1.55f), Radius * 0.16f, Accent());
		}
		else
			Disc(pG, At(Sign * 0.6f, 0.72f), Radius * 0.35f, Fur);
	}
	Disc(pG, Pos, Radius, Fur);
	for(float Sign : {-1.0f, 1.0f})
	{
		const float Blink = std::fmod(Time, 4.0f) < 0.12f ? 0.07f : 0.16f;
		Disc(pG, At(Sign * 0.36f - 0.12f, -0.1f), Radius * Blink, Eyes);
		Disc(pG, At(Sign * 0.57f - 0.12f, 0.17f), Radius * 0.115f, ColorRGBA(1, 0.48f, 0.61f));
	}
	Disc(pG, At(-0.12f, 0.17f), Radius * 0.09f, Eyes);
	if(Kind == 1)
	{
		Disc(pG, At(0, 0.72f), Radius * 0.35f, Accent());
		Disc(pG, At(-0.09f, 0.76f), Radius * 0.15f, ColorRGBA(1, 0.86f, 0.40f));
	}
}

void Meow::Burst(IGraphics *pG, vec2 Pos, float Age, float Size)
{
	const int Style = g_Config.m_MeowBurst;
	if(!Style || Age < 0 || Age >= 0.55f)
		return;

	const float T = Age / 0.55f;
	for(int i = 0; i < 12; ++i)
	{
		const float A = pi * (i / 6.0f) + 0.17f;
		const float Radius = Size * (0.14f + (i % 3) * 0.035f) * (1 - 0.55f * T);
		const vec2 P = Pos + (direction(A) * (0.55f + (3 - T) * T) - vec2(0, T * (1.7f - T))) * Size;
		if(Style == 1)
			Star(pG, P, Radius, A + 5 * T, (i % 2 ? Accent() : ColorRGBA(1, 0.90f, 0.48f)).WithAlpha(1 - T));
		else if(Style == 2)
			Heart(pG, P, Radius, Accent().WithAlpha(1 - T));
		else
		{
			const vec2 D = direction(A + 9 * T) * Radius;
			const vec2 N = vec2(-D.y, D.x) * 0.48f;
			Quad(pG, P - D - N, P - D + N, P + D - N, P + D + N, Prism(i / 12.0f, 1 - T));
		}
	}
}

void Meow::Trail(IGraphics *pG, vec2 From, vec2 To, vec2 &Edge, float Fade, float Time, float Size, int Sample)
{
	const int Style = g_Config.m_MeowTrailStyle;
	const int PaletteId = TrailPalette();
	const auto &Palette = TRAIL_PALETTES[PaletteId];
	const vec2 Dir = normalize(From - To);
	const vec2 Normal(-Dir.y, Dir.x);
	if(Style >= 2)
	{
		if(Sample % 3 != 0)
			return;
		const vec2 P = To + Normal * (Size * std::sin(Sample * 3.54f + Time * 3) * 0.42f);
		const float R = Size * (Sample % 2 ? 0.24f : 0.16f) * Fade;
		const ColorRGBA Particle = PaletteId == 1 ? Prism(Time * 0.38f + Fade * 0.85f, 1) : Palette.Color(Sample / 3);
		if(Style == 2)
			Star(pG, P, R, Time * 4 + Sample, (!PaletteId && Sample % 2 == 0 ? ColorRGBA(1, 0.95f, 0.72f) : Particle).WithAlpha(Fade));
		else
		{
			Disc(pG, P, R, Particle.WithAlpha(Fade * (PaletteId ? 0.92f : 0.64f)));
			Disc(pG, P - vec2(R, R) * 0.34f, R * 0.28f, ColorRGBA(1, 1, 1, Fade));
		}
		return;
	}
	const bool Striped = PaletteId >= 2;
	vec2 Next = Normal * (Size * (Striped ? 0.55f * std::sqrt(Fade) : 0.4f * Fade));
	// Keep adjacent stripe edges on the same side through changes of direction.
	if(Striped && (Edge == vec2(0, 0) ? Next.y < 0 : dot(Edge, Next) < 0))
		Next = -Next;
	if(Edge == vec2(0, 0))
		Edge = Next;
	if(Striped)
	{
		const float Alpha = std::min(0.98f, Fade * 2.2f);
		for(int i = 0; i < Palette.m_Count; ++i)
		{
			const float A = 2.0f * i / Palette.m_Count - 1;
			const float B = 2.0f * (i + 1) / Palette.m_Count - 1;
			Quad(pG, From + Edge * A, From + Edge * B, To + Next * A, To + Next * B, Palette.Color(i).WithAlpha(Alpha));
		}
	}
	else
	{
		const ColorRGBA Color = PaletteId == 1 ? Prism(Time * 0.38f + Fade * 0.85f, 0.9f * Fade) : Accent().WithAlpha(0.75f * Fade);
		Quad(pG, From - Edge, From + Edge, To - Next, To + Next, Color);
	}
	Edge = Next;
}

void Meow::Weather(IGraphics *pG, vec2 Origin, vec2 Size, float Time, float Scale)
{
	const int Kind = g_Config.m_MeowWeather;
	const int Count = Kind == 3 ? 9 : Kind == 1 ? 64 :
						      32;
	for(int i = 0; i < Count; ++i)
	{
		const float Phase = i * 2.4f;
		const float Speed = Kind == 3 ? 0.27f : 0.03f;
		const float Fall = std::fmod(i * 0.618f + Time * (Speed + (i % 5) * 0.005f), 1.0f);
		const float Angle = Time * 1.3f + Phase;
		const float Alpha = std::sin(Fall * pi);
		const float R = (1.7f + (i % 4) * 0.8f) * Scale;
		vec2 P = Origin + vec2(Size.x * (0.42f + (i % 13) * 0.055f - Fall * 0.16f) + 24 * Scale * std::sin(Angle), Size.y * Fall);
		if(Kind == 0)
		{
			const vec2 Axis = direction(0.6f * std::sin(Angle) - 0.65f) * R;
			const vec2 Side = vec2(-Axis.y, Axis.x) * (0.45f * std::abs(std::cos(Angle * 1.3f)));
			Quad(pG, P - Axis, P - Side, P + Side, P + Axis, ColorRGBA(1, 0.56f + 0.09f * (i % 3), 0.78f, 0.66f * Alpha));
		}
		else if(Kind == 1)
			Disc(pG, P, R * 0.55f, ColorRGBA(0.86f, 0.94f, 1, 0.84f * Alpha));
		else if(Kind == 2)
		{
			P.y += 14 * Scale * std::sin(Angle);
			const float Glow = Alpha * (0.65f + 0.35f * std::sin(Angle * 2.3f));
			Disc(pG, P, R * 2.1f, ColorRGBA(1, 0.84f, 0.24f, 0.14f * Glow));
			Disc(pG, P, R * 0.6f, ColorRGBA(1, 0.97f, 0.61f, Glow));
		}
		else
		{
			P.x = Origin.x + Size.x * (0.59f + (i % 7) * 0.10f - 0.53f * Fall);
			P.y = Origin.y + Size.y * (0.07f * (i % 5) + 0.64f * Fall);
			const vec2 Tail = P + normalize(vec2(Size.x * 0.53f, -Size.y * 0.64f)) * (R * 16);
			Quad(pG, P - vec2(0, Scale), P + vec2(0, Scale), Tail, Tail, ColorRGBA(0.81f, 0.76f, 1, 0.44f * Alpha));
			Star(pG, P, R * 1.36f, 0, ColorRGBA(1, 0.94f, 0.83f, Alpha), 4);
		}
	}
}
