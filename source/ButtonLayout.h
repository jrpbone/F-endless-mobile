/* ButtonLayout.h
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

#include "Point.h"

#include <map>
#include <string>



// The player's own arrangement of the onscreen buttons. Only buttons that were
// changed are stored. All others are drawn where the interface file puts them.
class ButtonLayout {
public:
	class Placement {
	public:
		// The center of the button, as a fraction of the screen's dimensions. The
		// middle of the screen is (0, 0).
		Point position;
		// The size of the button, relative to its default size.
		double scale = 1.;
		double opacity = 1.;
	};

	// The placement of each customized button, by name.
	using Placements = std::map<std::string, Placement>;


public:
	// Small screens have a different arrangement of buttons. Get the name of the
	// interface that fits the current screen.
	static const std::string &InterfaceName();

	// Get the placement of the given button, or null if it was not customized.
	static const Placement *Find(const std::string &interface, const std::string &button);
	// Get or replace every placement for the given interface.
	static const Placements &Get(const std::string &interface);
	static void Set(const std::string &interface, const Placements &placements);

	static void Save();
};
