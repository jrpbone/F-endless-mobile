/* ButtonLayoutPanel.h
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

#pragma once

#include "Panel.h"

#include "ButtonLayout.h"
#include "Point.h"
#include "Rectangle.h"

#include <string>



// A screen where the player can move the onscreen buttons, and change how large
// and how transparent they are.
class ButtonLayoutPanel : public Panel {
public:
	ButtonLayoutPanel();

	virtual void Draw() override;


protected:
	virtual bool KeyDown(SDL_Keycode key, Uint16 mod, const Command &command, bool isNewPress) override;
	virtual bool Click(int x, int y, MouseButton button, int clicks) override;
	virtual bool Drag(double dx, double dy) override;
	virtual bool Release(int x, int y, MouseButton button) override;
	virtual bool FingerDown(int x, int y, int fid) override;
	virtual bool FingerMove(int x, int y, int fid) override;
	virtual bool FingerUp(int x, int y, int fid) override;


private:
	enum class Action { NONE, MOVE, SIZE, OPACITY };

	// Mouse and touch events are handled in the same way.
	void Press(const Point &point);
	void Move(const Point &point);
	void EndPress();

	// Get where the given button is now, whether or not it has been changed.
	ButtonLayout::Placement PlacementOf(const std::string &name) const;
	Point CenterOf(const std::string &name) const;
	double RadiusOf(const std::string &name) const;
	void Place(const std::string &name, const ButtonLayout::Placement &placement);
	// Check if a button fits here, without covering anything else that can be touched.
	bool Fits(const std::string &name, const Point &center, double radius) const;

	void SetSize(double scale);
	void Reset();
	void Cancel();
	void Finish();


private:
	// The arrangement when this panel was opened, in case the player cancels.
	const std::string interface;
	const ButtonLayout::Placements original;
	ButtonLayout::Placements placements;

	std::string selected;
	Action action = Action::NONE;
	int finger = -1;
	Point mouse;
	// When moving a button: the offset from the finger to its center, and the last
	// position where it fit.
	Point grabOffset;
	ButtonLayout::Placement lastFit;
	bool isBlocked = false;
};
