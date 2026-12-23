/* ButtonLayoutPanel.cpp
Copyright (c) 2026 by John Ralph P. Bone

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

Endless Sky is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "ButtonLayoutPanel.h"

#include "Color.h"
#include "Command.h"
#include "shader/FillShader.h"
#include "text/Font.h"
#include "text/FontSet.h"
#include "GameData.h"
#include "Information.h"
#include "Interface.h"
#include "shader/RingShader.h"
#include "Screen.h"
#include "shader/StarField.h"
#include "UI.h"

#include "opengl.h"

#include <algorithm>
#include <cmath>

using namespace std;

namespace {
	// The box with the controls is in the middle of the screen, which also keeps
	// buttons from being put on top of the flagship.
	const Point BOX_SIZE(340., 210.);
	const Rectangle BOX(Point(), BOX_SIZE);

	// The sliders, relative to the middle of the screen.
	constexpr double SLIDER_LEFT = -80.;
	constexpr double SLIDER_RIGHT = 100.;
	constexpr double SIZE_Y = -32.;
	constexpr double OPACITY_Y = 14.;

	const Rectangle RESET_BUTTON(Point(-108., 76.), Point(104., 40.));
	const Rectangle CANCEL_BUTTON(Point(0., 76.), Point(104., 40.));
	const Rectangle SAVE_BUTTON(Point(108., 76.), Point(104., 40.));

	constexpr double MIN_SCALE = .5;
	constexpr double MAX_SCALE = 2.;
	constexpr double MIN_OPACITY = .2;
	// A button must be large enough to touch, but not cover too much of the screen.
	constexpr double MIN_RADIUS = 22.;
	constexpr double MAX_RADIUS = 90.;

	double SliderValue(double x, double low, double high)
	{
		const double fraction = (x - SLIDER_LEFT) / (SLIDER_RIGHT - SLIDER_LEFT);
		return low + clamp(fraction, 0., 1.) * (high - low);
	}

	void DrawText(const string &text, const Point &center, const Color &color)
	{
		const Font &font = FontSet::Get(14);
		font.Draw(text, center - .5 * Point(font.Width(text), font.Height()), color);
	}

	void DrawSlider(const string &label, double y, double value, double low, double high, bool isEnabled)
	{
		const Color &color = *GameData::Colors().Get(isEnabled ? "bright" : "dim");
		const Font &font = FontSet::Get(14);
		font.Draw(label, Point(-154., y - .5 * font.Height()), color);
		FillShader::Fill(Point(.5 * (SLIDER_LEFT + SLIDER_RIGHT), y), Point(SLIDER_RIGHT - SLIDER_LEFT, 4.),
			*GameData::Colors().Get("dim"));
		if(!isEnabled)
			return;
		const double x = SLIDER_LEFT + (SLIDER_RIGHT - SLIDER_LEFT) * (value - low) / (high - low);
		RingShader::Draw(Point(x, y), 11., 0., color);
		font.Draw(to_string(lround(value * 100.)) + "%", Point(118., y - .5 * font.Height()), color);
	}

	// The parts of the screen that no button can cover.
	constexpr double TARGET_RADIUS = 72.;
	Point TargetCenter()
	{
		return Screen::TopLeft() + Point(75., 315.);
	}
	Rectangle DestinationBox()
	{
		return Rectangle::FromCorner(Screen::TopLeft() + Point(200., 0.), Point(180., 60.));
	}
	Rectangle FastForwardBox()
	{
		return Rectangle::FromCorner(Screen::TopLeft(), Point(48., 48.));
	}

	Point ToFraction(const Point &center)
	{
		return Point(center.X() / Screen::Width(), center.Y() / Screen::Height());
	}

	bool TouchesRectangle(const Point &center, double radius, const Rectangle &rect)
	{
		const Point nearest(clamp(center.X(), rect.Left(), rect.Right()), clamp(center.Y(), rect.Top(), rect.Bottom()));
		return center.Distance(nearest) < radius;
	}
}



ButtonLayoutPanel::ButtonLayoutPanel()
	: interface(ButtonLayout::InterfaceName()), original(ButtonLayout::Get(interface)), placements(original)
{
	SetIsFullScreen(true);
	SetInterruptible(false);
}



void ButtonLayoutPanel::Draw()
{
	glClear(GL_COLOR_BUFFER_BIT);
	GameData::Background().Draw(Point());

	// Show the displays that are on the screen while flying.
	GameData::Interfaces().Get("hud")->Draw(Information());

	// Show the other parts of the screen that respond to being touched, because no
	// button can be put on top of them.
	const Color &dim = *GameData::Colors().Get("dim");
	const Rectangle destination = DestinationBox();
	RingShader::Draw(TargetCenter(), TARGET_RADIUS, 1.5, 1., dim);
	DrawText("Target", TargetCenter(), dim);
	FillShader::Fill(destination, Color(.08f, .5f));
	DrawText("Destination", destination.Center(), dim);
	const Rectangle fastForward = FastForwardBox();
	FillShader::Fill(fastForward, Color(.08f, .5f));
	DrawText(">>", fastForward.Center(), dim);

	// Show every button, including the ones that this ship can't use right now.
	Information info;
	for(const string condition : {"can afterburner", "can scan", "can cloak", "has fleet", "can deploy",
			"has secondary", "secondary selected"})
		info.SetCondition(condition);
	GameData::Interfaces().Get(interface)->Draw(info);

	const Color &bright = *GameData::Colors().Get("bright");
	const Color &medium = *GameData::Colors().Get("medium");
	if(!selected.empty())
		RingShader::Draw(CenterOf(selected), RadiusOf(selected) + 3., 2., 1.,
			isBlocked ? *GameData::Colors().Get("ship target pointer hostile") : bright);

	FillShader::Fill(Point(), BOX_SIZE + Point(2., 2.), *GameData::Colors().Get("dim"));
	FillShader::Fill(Point(), BOX_SIZE, Color(.08f, .98f));
	DrawText(isBlocked ? "There is no room here" : selected.empty() ? "Touch a button to change it" : selected,
		Point(0., -78.), bright);

	const bool hasSelection = !selected.empty();
	const ButtonLayout::Placement placement = hasSelection ? PlacementOf(selected) : ButtonLayout::Placement();
	DrawSlider("Size", SIZE_Y, placement.scale, MIN_SCALE, MAX_SCALE, hasSelection);
	DrawSlider("Opacity", OPACITY_Y, placement.opacity, MIN_OPACITY, 1., hasSelection);

	for(const auto &[rect, label] : {pair{RESET_BUTTON, "Reset all"}, pair{CANCEL_BUTTON, "Cancel"},
			pair{SAVE_BUTTON, "Save"}})
	{
		FillShader::Fill(rect.Center(), rect.Dimensions(), Color(.2f, 1.f));
		DrawText(label, rect.Center(), rect.Contains(SAVE_BUTTON.Center()) ? bright : medium);
	}
}



bool ButtonLayoutPanel::KeyDown(SDL_Keycode key, Uint16 mod, const Command &command, bool isNewPress)
{
	if(key == SDLK_ESCAPE || key == SDLK_AC_BACK || command.Has(Command::MENU))
		Cancel();
	else if(key == SDLK_RETURN || key == SDLK_KP_ENTER)
		Finish();
	else
		return false;
	return true;
}



bool ButtonLayoutPanel::Click(int x, int y, MouseButton button, int clicks)
{
	if(button != MouseButton::LEFT)
		return false;
	mouse = Point(x, y);
	Press(mouse);
	return true;
}



bool ButtonLayoutPanel::Drag(double dx, double dy)
{
	mouse += Point(dx, dy);
	Move(mouse);
	return true;
}



bool ButtonLayoutPanel::Release(int x, int y, MouseButton button)
{
	EndPress();
	return true;
}



bool ButtonLayoutPanel::FingerDown(int x, int y, int fid)
{
	// Only one finger at a time can change things.
	if(finger == -1)
	{
		finger = fid;
		Press(Point(x, y));
	}
	return true;
}



bool ButtonLayoutPanel::FingerMove(int x, int y, int fid)
{
	if(fid == finger)
		Move(Point(x, y));
	return true;
}



bool ButtonLayoutPanel::FingerUp(int x, int y, int fid)
{
	if(fid == finger)
	{
		finger = -1;
		EndPress();
	}
	return true;
}



void ButtonLayoutPanel::Press(const Point &point)
{
	if(RESET_BUTTON.Contains(point))
		Reset();
	else if(CANCEL_BUTTON.Contains(point))
		Cancel();
	else if(SAVE_BUTTON.Contains(point))
		Finish();
	else if(BOX.Contains(point))
	{
		if(selected.empty())
			return;
		if(abs(point.Y() - SIZE_Y) < 22.)
			action = Action::SIZE;
		else if(abs(point.Y() - OPACITY_Y) < 22.)
			action = Action::OPACITY;
		Move(point);
	}
	else
	{
		selected.clear();
		for(const Interface::Button &button : GameData::Interfaces().Get(interface)->Buttons())
			if(point.Distance(CenterOf(button.name)) <= RadiusOf(button.name))
			{
				selected = button.name;
				action = Action::MOVE;
				grabOffset = CenterOf(selected) - point;
				lastFit = PlacementOf(selected);
				break;
			}
	}
}



void ButtonLayoutPanel::Move(const Point &point)
{
	if(selected.empty())
		return;

	if(action == Action::SIZE)
		SetSize(SliderValue(point.X(), MIN_SCALE, MAX_SCALE));
	else if(action == Action::OPACITY)
	{
		ButtonLayout::Placement placement = PlacementOf(selected);
		placement.opacity = round(100. * SliderValue(point.X(), MIN_OPACITY, 1.)) * .01;
		Place(selected, placement);
	}
	else if(action == Action::MOVE)
	{
		// Keep the entire button on the screen.
		const double radius = RadiusOf(selected);
		const Point limit = .5 * Screen::Dimensions() - Point(radius, radius);
		Point center = point + grabOffset;
		center = Point(clamp(center.X(), -limit.X(), limit.X()), clamp(center.Y(), -limit.Y(), limit.Y()));

		ButtonLayout::Placement placement = PlacementOf(selected);
		placement.position = ToFraction(center);
		isBlocked = !Fits(selected, center, radius);
		if(!isBlocked)
			lastFit = placement;
		Place(selected, placement);
	}
}



void ButtonLayoutPanel::EndPress()
{
	// If the button was let go where it doesn't fit, it returns to the last place
	// where it did.
	if(action == Action::MOVE && isBlocked && !selected.empty())
		Place(selected, lastFit);
	isBlocked = false;
	action = Action::NONE;
}



ButtonLayout::Placement ButtonLayoutPanel::PlacementOf(const string &name) const
{
	auto it = placements.find(name);
	if(it != placements.end())
		return it->second;

	ButtonLayout::Placement placement;
	for(const Interface::Button &button : GameData::Interfaces().Get(interface)->Buttons())
		if(button.name == name)
			placement.position = ToFraction(button.center);
	return placement;
}



Point ButtonLayoutPanel::CenterOf(const string &name) const
{
	return PlacementOf(name).position * Screen::Dimensions();
}



double ButtonLayoutPanel::RadiusOf(const string &name) const
{
	for(const Interface::Button &button : GameData::Interfaces().Get(interface)->Buttons())
		if(button.name == name)
			return button.radius * PlacementOf(name).scale;
	return 0.;
}



void ButtonLayoutPanel::Place(const string &name, const ButtonLayout::Placement &placement)
{
	placements[name] = placement;
	// Changes are shown right away, but they are only saved when the player is done.
	ButtonLayout::Set(interface, placements);
}



bool ButtonLayoutPanel::Fits(const string &name, const Point &center, double radius) const
{
	const Point limit = .5 * Screen::Dimensions() - Point(radius, radius) + Point(.5, .5);
	if(abs(center.X()) > limit.X() || abs(center.Y()) > limit.Y())
		return false;

	for(const Interface::Button &button : GameData::Interfaces().Get(interface)->Buttons())
		if(button.name != name && center.Distance(CenterOf(button.name)) < radius + RadiusOf(button.name) - .5)
			return false;

	// These parts of the screen also respond to being touched.
	return !TouchesRectangle(center, radius, BOX)
		&& center.Distance(TargetCenter()) >= radius + TARGET_RADIUS
		&& !TouchesRectangle(center, radius, DestinationBox())
		&& !TouchesRectangle(center, radius, FastForwardBox());
}



void ButtonLayoutPanel::SetSize(double scale)
{
	ButtonLayout::Placement placement = PlacementOf(selected);
	const double base = RadiusOf(selected) / placement.scale;
	scale = clamp(scale, max(MIN_SCALE, MIN_RADIUS / base), min(MAX_SCALE, MAX_RADIUS / base));
	scale = round(100. * scale) * .01;

	// A button can only grow until it touches something else.
	const Point center = CenterOf(selected);
	const double requested = scale;
	while(scale > placement.scale && !Fits(selected, center, base * scale))
		scale -= .01;
	isBlocked = (scale < requested - .005);
	placement.scale = max(scale, min(requested, placement.scale));
	Place(selected, placement);
}



void ButtonLayoutPanel::Reset()
{
	selected.clear();
	placements.clear();
	ButtonLayout::Set(interface, placements);
}



void ButtonLayoutPanel::Cancel()
{
	ButtonLayout::Set(interface, original);
	GetUI().Pop(this);
}



void ButtonLayoutPanel::Finish()
{
	ButtonLayout::Set(interface, placements);
	ButtonLayout::Save();
	GetUI().Pop(this);
}
