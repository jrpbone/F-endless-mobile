/* RadialSelectionPanel.cpp
Copyright (c) 2023 by Rian Shelley

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

Endless Sky is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <https://www.gnu.org/licenses/>.
*/
#include "RadialSelectionPanel.h"
#include "TouchScreen.h"
#include "Color.h"
#include "shader/FillShader.h"
#include "GameData.h"
#include "GamePad.h"
#include "shader/LineShader.h"
#include "shader/OutlineShader.h"
#include "shader/RingShader.h"
#include "data_structures/Set.h"
#include "image/Sprite.h"
#include "image/SpriteSet.h"
#include "shader/SpriteShader.h"
#include "UI.h"
#include "pi.h"
#include "text/Font.h"
#include "text/FontSet.h"
#include <SDL2/SDL.h>


namespace
{
	// How far to drag before an option is chosen by the direction of the drag.
	constexpr double DRAG_DISTANCE = 40.;
	// How close the cursor must be to an icon to choose it directly.
	constexpr double ICON_DISTANCE = 45.;
	// Lifting the finger within this many milliseconds counts as a tap.
	constexpr Uint32 TAP_TIME = 400;

	// Defining some functions here to handle circular math.

	// restrict to positive range from 0 to 2 PI
	float AngleClamp(float a)
	{
		a = fmod(a, 2 * PI);
		if(a < 0)
			a += 2 * PI;
		return a;
	}

	// get measurement between two angles
	float AngleDelta(float a, float b)
	{
		return b > a ? b - a : b + 2 * PI - a;
	}
}



void RadialSelectionPanel::ReleaseWithMouseUp(const Point& position, MouseButton button)
{
	// Default the position to the mouse position, and also cache the mouse
	// position for the selection logic
	m_position = position;
	m_mouse_pos = position;
	m_start_pos = position;
	m_triggered_mouse_button = static_cast<int>(button);
	MoveCursor(position);
}



void RadialSelectionPanel::ReleaseWithFingerUp(const Point& position, int fid)
{
	m_position = position;
	m_start_pos = position;
	m_open_time = SDL_GetTicks();
	m_triggered_finger_id = fid;
	MoveCursor(position);
}



void RadialSelectionPanel::ReleaseWithButtonUp(SDL_GameControllerButton button)
{
	// position defaults to the center of the screen (0, 0)
	m_triggered_button = button;
	MoveCursor({0, 0});
}



void RadialSelectionPanel::ReleaseWithAxisZero(SDL_GameControllerAxis axis)
{
	// position defaults to the center of the screen (0, 0)
	m_triggered_axis = axis;
	MoveCursor({0, 0});
}



void RadialSelectionPanel::AddOption(const std::string& icon, const std::string& description, std::function<void()> callback,
	bool enabled)
{
	m_options.emplace_back(Option {
		icon,
		description,
		callback,
		enabled
	});
	

	float range = AngleDelta(m_startAngle, m_stopAngle);

	m_angleDelta = range / (m_options.size() - 1);

	// if we do something stupid like use 355 degrees of range, then the
	// endpoints will only be 5 degrees apart. Detect this and increase the
	// number of splits if needed.
	if(2 * PI - range < m_angleDelta)
		m_angleDelta = range / m_options.size();

	float angle = m_startAngle;
	for(auto& option: m_options)
	{
		// unit vector points up
		option.position = Point(sin(angle), -cos(angle)) * m_radius;
		angle += m_angleDelta;
	}
}


void RadialSelectionPanel::AddOption(Command command)
{
	// Add the command. Set the next flag in the lambda, so that it applies the
	// command after this panel goes away (the engine will discard any keyboard
	// state on its first startup)
	AddOption(
		command.Icon(),
		command.Description(),
		[command]() { Command::InjectOnce(command, true); }
	);
}



void RadialSelectionPanel::SetStartAngle(float a)
{
	m_startAngle = AngleClamp(a);
	UpdateLabelPosition();
}



void RadialSelectionPanel::SetStopAngle(float a)
{
	m_stopAngle = AngleClamp(a);
	UpdateLabelPosition();
}



void RadialSelectionPanel::SetRadius(float r)
{
	m_radius = r;
	UpdateLabelPosition();
}



bool RadialSelectionPanel::Hover(int x, int y)
{
	if(m_triggered_mouse_button != -1)
	{
		MoveCursor(Point(x, y));
		return true;
	}
	return false;
}



bool RadialSelectionPanel::Drag(double dx, double dy)
{
	if(m_triggered_mouse_button != -1)
	{
		m_mouse_pos += Point(dx, dy);
		MoveCursor(m_mouse_pos);
		return true;
	}
	return false;
}



bool RadialSelectionPanel::Release(int x, int y, MouseButton button)
{
	if(m_triggered_mouse_button == static_cast<int>(button))
	{
		m_mouse_pos = Point(x, y);
		MoveCursor(m_mouse_pos);
		ActivateOption();
		return true;
	}
	return false;
}



void RadialSelectionPanel::Step()
{
	if(m_triggered_finger_id == -1)
		return;

	// A very quick tap can be over before this panel is ready to see it.
	for(const TouchScreen::Finger &finger : TouchScreen::Fingers())
		if(finger.id == m_triggered_finger_id)
			return;
	m_triggered_finger_id = -1;
	if(m_tap_to_open)
		m_waiting_for_tap = true;
	else
		GetUI().Pop(this);
}



bool RadialSelectionPanel::FingerDown(int x, int y, int fid)
{
	if(m_waiting_for_tap && m_triggered_finger_id == -1)
	{
		m_triggered_finger_id = fid;
		MoveCursor(Point(x, y));
	}
	return true;
}



bool RadialSelectionPanel::FingerMove(int x, int y, int fid)
{
	if(m_triggered_finger_id == fid)
	{
		MoveCursor(Point(x, y));
		return true;
	}
	return false;
}



bool RadialSelectionPanel::FingerUp(int x, int y, int fid)
{
	if(m_triggered_finger_id == fid)
	{
		MoveCursor(Point(x, y));
		if(m_tap_to_open && !m_waiting_for_tap && m_selected_idx == -1 && SDL_GetTicks() - m_open_time < TAP_TIME)
		{
			m_triggered_finger_id = -1;
			m_waiting_for_tap = true;
			m_cursor_pos = m_position;
		}
		else
			ActivateOption();
		return true;
	}
	return false;
}



bool RadialSelectionPanel::ControllerButtonUp(SDL_GameControllerButton button)
{
	if(m_triggered_button == button)
	{
		ActivateOption();
		return true;
	}
	return false;
}



bool RadialSelectionPanel::ControllerAxis(SDL_GameControllerAxis axis, int position)
{
	if(m_triggered_axis == axis)
	{
		if(SDL_abs(position) < GamePad::DeadZone())
		{
			ActivateOption();
			return true;
		}
	}
	else if (axis == SDL_CONTROLLER_AXIS_LEFTX ||
	         axis == SDL_CONTROLLER_AXIS_LEFTY)
	{
		MoveCursor(m_position + GamePad::LeftStick() * m_radius / 32767);
		return true;
	}
	else if (axis == SDL_CONTROLLER_AXIS_RIGHTX ||
	         axis == SDL_CONTROLLER_AXIS_RIGHTY)
	{
		MoveCursor(m_position + GamePad::RightStick() * m_radius / 32767);
		return true;
	}
	return false;
}



bool RadialSelectionPanel::ControllerTriggerReleased(SDL_GameControllerAxis axis, bool positive)
{
	if(m_triggered_axis == axis)
	{
		ActivateOption();
		return true;
	}
	return false;
}



void RadialSelectionPanel::MoveCursor(const Point& p)
{
	m_cursor_pos = p;
	m_selected_idx = -1;

	// If the cursor is on an icon, there is no doubt which one is wanted.
	double closest = m_waiting_for_tap ? ICON_DISTANCE * 1.3 : ICON_DISTANCE;
	for(int i = 0; i < static_cast<int>(m_options.size()); ++i)
	{
		double distance = p.Distance(m_position + m_options[i].position);
		if(distance < closest)
		{
			closest = distance;
			m_selected_idx = i;
		}
	}
	if(m_selected_idx != -1 || m_waiting_for_tap || m_options.empty())
		return;

	// Otherwise, a short drag toward an icon is enough. Going back to where the
	// drag started cancels.
	Point relativePosition = p - m_position;
	if(relativePosition.Length() >= DRAG_DISTANCE && p.Distance(m_start_pos) >= DRAG_DISTANCE)
	{
		// what angle are we pointing at?
		relativePosition = relativePosition.Unit();
		// 0 degrees is up, so args are rotated counter-clockwise 90 degrees
		float pointAngle = AngleClamp(SDL_atan2f(relativePosition.X(), -relativePosition.Y()));
		// Each option covers an equal slice, centered on its icon. Work out the
		// slice directly, so that there are no gaps between neighboring options.
		float relativeAngle = AngleClamp(pointAngle - (m_startAngle - m_angleDelta / 2));
		m_selected_idx = static_cast<int>(relativeAngle / m_angleDelta);
		if(m_selected_idx >= static_cast<int>(m_options.size()))
			m_selected_idx = -1;
	}
}



void RadialSelectionPanel::ActivateOption()
{
	GetUI().Pop(this); 	// quit the dialog
	if(m_selected_idx >= 0 && m_selected_idx < static_cast<int>(m_options.size())
			&& m_options[m_selected_idx].enabled)
		m_options[m_selected_idx].callback();
}



void RadialSelectionPanel::UpdateLabelPosition()
{
	float midAngle = AngleClamp(
		m_startAngle < m_stopAngle
			? (m_startAngle + m_stopAngle) / 2
			: (m_startAngle + m_stopAngle + 2 * PI) / 2
	);

	// unit vector points up
	m_labelPos = Point(sin(midAngle), -cos(midAngle)) * (m_radius / 2);
}



void RadialSelectionPanel::Draw()
{
	DrawBackdrop();
	if(m_zoom < 1)
		m_zoom = std::min(1.0, m_zoom + 8.0/60);
	else
		m_zoom = 1.0;
	
	const Color* color = GameData::Colors().Get("medium");
	const Color* colorBright = GameData::Colors().Get("bright");

	if(m_selected_idx >= 0 && m_selected_idx < static_cast<int>(m_options.size()))
		LineShader::Draw(m_position, m_position + m_options[m_selected_idx].position * m_zoom, 3, *color);
	else if(!m_waiting_for_tap)
		LineShader::Draw(m_position, m_cursor_pos, 1, *color);

	const Font &font = FontSet::Get(18);
	std::set<std::string> used_chars;

	for(int i = 0; i < static_cast<int>(m_options.size()); ++i)
	{
		Point draw_position = m_position + m_options[i].position * m_zoom;

		const bool isSelected = (i == m_selected_idx);
		const bool isEnabled = m_options[i].enabled;
		RingShader::Draw(draw_position, isSelected ? 38 : 35, isSelected ? 3 : 1.5, 1,
			!isEnabled ? *GameData::Colors().Get("dimmer") : isSelected ? *colorBright : *color);

		const Sprite *sprite = nullptr;
		if(!m_options[i].icon.empty() && (sprite = SpriteSet::Get(m_options[i].icon)))
		{
			// Fit the icon inside of the ring.
			const double scale = std::min(1., 46. / std::max(sprite->Width(), sprite->Height()));
			if(isEnabled)
				SpriteShader::Draw(sprite, draw_position, scale);
			else
				OutlineShader::Draw(sprite, draw_position, Point(sprite->Width(), sprite->Height()) * scale,
					*GameData::Colors().Get("dim"));
		}
		else
		{
			// no icon. just draw a circle with the first letter of the command in it.
			if(i == m_selected_idx)
			{
				RingShader::Draw(draw_position, 32, 28, *colorBright);
			}
			else
			{
				RingShader::Draw(draw_position, 32, 30, *color);
			}
			
			std::string icon_label = "?";

			// trim "Fleet: " off the front if it is present
			std::string description = m_options[i].description;
			if(description.substr(0, 7) == "Fleet: ")
				description = description.substr(7);

			for(char c: description)
			{
				auto result = used_chars.insert(std::string(1, c));
				if(result.second)
				{
					icon_label = *result.first;
					break;
				}
			}

			float posx = draw_position.X() - font.Width(icon_label) / 2.0;
			float posy = draw_position.Y() - font.Height() / 2.0;
			font.DrawAliased(icon_label, posx, posy, i == m_selected_idx ? *colorBright : *color);
		}
	}


	if(m_selected_idx >= 0 && m_selected_idx < static_cast<int>(m_options.size()))
	{
		const Option &option = m_options[m_selected_idx];
		// The "Fleet:" prefix is only useful in the list of key bindings.
		const std::string label = option.description.starts_with("Fleet: ")
			? option.description.substr(7) : option.description;
		float width = font.Width(label);
		float height = font.Height();
		float posx = m_position.X() + (m_labelPos.X() - width / 2.0);
		float posy = m_position.Y() + (m_labelPos.Y() - height / 2.0);
		FillShader::Fill(m_labelPos + m_position, {width + 12., height + 8.}, Color(0, .7));
		font.DrawAliased(label, posx, posy, option.enabled ? *colorBright : *color);
	}
}
