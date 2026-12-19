#ifndef GAME_CLIENT_COMPONENTS_MEOW_WHEEL_H
#define GAME_CLIENT_COMPONENTS_MEOW_WHEEL_H

#include <game/client/component.h>

class CMeowWheel : public CComponent
{
	bool m_Active = false;
	vec2 m_Cursor = vec2(0, 0);
	int m_Selection = -1;
	bool CanOpen() const;

public:
	int Sizeof() const override { return sizeof(*this); }
	bool IsActive() const { return m_Active; }
	void OnConsoleInit() override;
	void OnReset() override;
	void OnRelease() override { OnReset(); }
	bool OnCursorMove(float x, float y, IInput::ECursorType CursorType) override;
	bool OnInput(const IInput::CEvent &Event) override;
	void OnRender() override;
};

#endif
