#ifndef GAME_CLIENT_COMPONENTS_MENUS_SETTINGS_MEOW_H
#define GAME_CLIENT_COMPONENTS_MENUS_SETTINGS_MEOW_H

#include "meow.h"

#include <base/str.h>

#include <engine/graphics.h>
#include <engine/textrender.h>

#include <game/client/ui.h>

#include <cmath>

namespace Meow
{
	inline const ColorRGBA PANEL(0x1b253f);
	inline const ColorRGBA INK(0x0b1124);
	inline const ColorRGBA SOFT(0xb2bfd9);
	inline const ColorRGBA WHITE(0xf5f8ff);

	inline CUIRect Row(CUIRect &Column, float Height, float Gap = 8.0f)
	{
		CUIRect Line;
		Column.HSplitTop(Height, &Line, &Column);
		Column.HSplitTop(Gap, nullptr, &Column);
		return Line;
	}

	class CSettingsStyle
	{
		CUi *m_pUi;
		IGraphics *m_pGraphics;
		ITextRender *m_pText;
		const ColorRGBA m_Outline;
		const ColorRGBA m_Accent = Accent();

	public:
		CSettingsStyle(CUi *pUi, IGraphics *pGraphics, ITextRender *pText) :
			m_pUi(pUi), m_pGraphics(pGraphics), m_pText(pText), m_Outline(pText->GetTextOutlineColor())
		{
			pText->TextOutlineColor(0, 0, 0, 0);
		}
		~CSettingsStyle() { m_pText->TextOutlineColor(m_Outline); }

		void Text(const CUIRect &Area, const char *pText, float Size, ColorRGBA Color = WHITE, int Align = TEXTALIGN_ML) const
		{
			SLabelProperties Props;
			Props.SetColor(Color);
			m_pUi->DoLabel(&Area, pText, Size, Align, Props);
		}

		bool Button(CButtonContainer &Id, CUIRect Area, const char *pText, bool Primary = false) const
		{
			const bool Hot = m_pUi->HotItem() == &Id;
			Area.Draw(Primary ? (Hot ? WHITE : m_Accent) : (Hot ? ColorRGBA(0x334261) : PANEL), IGraphics::CORNER_ALL, 6);
			CUIRect Label;
			Area.VMargin(5, &Label);
			Text(Label, pText, 13, Primary ? INK : WHITE, TEXTALIGN_MC);
			return m_pUi->DoButtonLogic(&Id, Primary, &Area, BUTTONFLAG_LEFT);
		}

		void Toggle(CUIRect Area, const char *pLabel, int &Value, const char *pDescription = nullptr) const
		{
			const bool Hot = m_pUi->HotItem() == &Value;
			Area.Draw(Hot ? ColorRGBA(0x263552) : ColorRGBA(0x161f36), IGraphics::CORNER_ALL, 6);
			CUIRect Label, Track;
			Area.VMargin(10, &Label);
			Label.VSplitRight(30, &Label, &Track);
			Label.VSplitRight(6, &Label, nullptr);
			Track.HMargin((Track.h - 16) / 2, &Track);
			Track.Draw(Value ? m_Accent : ColorRGBA(0x43506a), IGraphics::CORNER_ALL, 8);
			m_pGraphics->DrawRect(Track.x + (Value ? 16 : 2), Track.y + 2, 12, 12, Value ? INK : WHITE, IGraphics::CORNER_ALL, 6);
			if(pDescription)
			{
				CUIRect Detail;
				Label.HMargin(8, &Label);
				Label.HSplitMid(&Label, &Detail, 2);
				Text(Detail, pDescription, 12, SOFT);
			}
			Text(Label, pLabel, 14);
			if(m_pUi->DoButtonLogic(&Value, Value, &Area, BUTTONFLAG_LEFT))
				Value ^= 1;
		}

		template<size_t N>
		int Options(CUIRect Area, CButtonContainer (&aIds)[N], const char *const (&apNames)[N], int Selected) const
		{
			Area.Draw(PANEL, IGraphics::CORNER_ALL, 7);
			Area.Margin(3, &Area);
			const float W = Area.w / N;
			for(size_t i = 0; i < N; ++i)
			{
				const CUIRect Choice{Area.x + i * W, Area.y, W, Area.h};
				const bool Active = Selected == (int)i;
				if(Active || m_pUi->HotItem() == &aIds[i])
					Choice.Draw(Active ? m_Accent : ColorRGBA(0x334261), IGraphics::CORNER_ALL, 5);
				CUIRect Label;
				Choice.VMargin(3, &Label);
				Text(Label, apNames[i], 13, Active ? INK : WHITE, TEXTALIGN_MC);
				if(m_pUi->DoButtonLogic(&aIds[i], Active, &Choice, BUTTONFLAG_LEFT))
					Selected = (int)i;
			}
			return Selected;
		}

		void Slider(CUIRect Area, const char *pLabel, int &Value, int Min, int Max, const char *pSuffix = "", const char *pHint = nullptr) const
		{
			CUIRect Label, Bar, Readout;
			Area.VSplitLeft(std::min(134.0f, Area.w * 0.39f), &Label, &Bar);
			Bar.VSplitRight(65, &Bar, &Readout);
			Bar.HMargin((Bar.h - 12) / 2, &Bar);
			Text(Label, pLabel, 13);
			const float Relative = (Value - Min) / (float)(Max - Min);
			const float Y = Bar.Center().y - 2;
			m_pGraphics->DrawRect(Bar.x, Y, Bar.w, 4, PANEL, IGraphics::CORNER_ALL, 2);
			m_pGraphics->DrawRect(Bar.x, Y, 4 + Relative * (Bar.w - 8), 4, m_Accent, IGraphics::CORNER_ALL, 2);
			Value = Min + (int)std::round(m_pUi->DoScrollbarH(&Value, &Bar, Relative, &WHITE) * (Max - Min));
			char aValue[48];
			str_format(aValue, sizeof(aValue), "%d%s", Value, pSuffix);
			Text(Readout, aValue, 13, SOFT, TEXTALIGN_MR);
			if(pHint)
				m_pUi->DoToolTip(&Value, &Area, pHint);
		}

		void Key(CUIRect Line, const char *pText, ColorRGBA Color, bool Square = false) const
		{
			m_pGraphics->DrawRect(Line.x + 2, Line.Center().y - 4, 8, 8, Color, IGraphics::CORNER_ALL, Square ? 1 : 4);
			Line.VSplitLeft(18, nullptr, &Line);
			Text(Line, pText, 12, SOFT);
		}
	};
}

#endif
