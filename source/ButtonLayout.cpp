/* ButtonLayout.cpp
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

#include "ButtonLayout.h"

#include "DataFile.h"
#include "DataNode.h"
#include "DataWriter.h"
#include "Files.h"
#include "Screen.h"

#include <algorithm>

using namespace std;

namespace {
	// Below this height, there is no room for a column of buttons under the
	// display of the flagship's status.
	constexpr int SHORT_SCREEN = 860;

	const string FILE_NAME = "button layout.txt";

	map<string, ButtonLayout::Placements> layouts;
	bool isLoaded = false;

	void Load()
	{
		if(isLoaded)
			return;
		isLoaded = true;

		const DataFile file(Files::Config() / FILE_NAME);
		for(const DataNode &node : file)
		{
			if(node.Token(0) != "layout" || node.Size() < 2)
				continue;
			ButtonLayout::Placements &placements = layouts[node.Token(1)];
			for(const DataNode &child : node)
			{
				if(child.Token(0) != "button" || child.Size() < 6)
					continue;
				// Don't let a damaged file put a button where it can't be reached.
				ButtonLayout::Placement &placement = placements[child.Token(1)];
				placement.position = Point(clamp(child.Value(2), -.5, .5), clamp(child.Value(3), -.5, .5));
				placement.scale = clamp(child.Value(4), .3, 4.);
				placement.opacity = clamp(child.Value(5), .2, 1.);
			}
		}
	}
}



const string &ButtonLayout::InterfaceName()
{
	static const string TALL = "main buttons";
	static const string SHORT = "main buttons short";
	return Screen::Height() < SHORT_SCREEN ? SHORT : TALL;
}



const ButtonLayout::Placement *ButtonLayout::Find(const string &interface, const string &button)
{
	Load();
	auto it = layouts.find(interface);
	if(it == layouts.end())
		return nullptr;
	auto bit = it->second.find(button);
	return bit == it->second.end() ? nullptr : &bit->second;
}



const ButtonLayout::Placements &ButtonLayout::Get(const string &interface)
{
	Load();
	return layouts[interface];
}



void ButtonLayout::Set(const string &interface, const Placements &placements)
{
	Load();
	layouts[interface] = placements;
}



void ButtonLayout::Save()
{
	Load();
	DataWriter out(Files::Config() / FILE_NAME);
	for(const auto &[interface, placements] : layouts)
	{
		if(placements.empty())
			continue;
		out.Write("layout", interface);
		out.BeginChild();
		for(const auto &[name, placement] : placements)
			out.Write("button", name, placement.position.X(), placement.position.Y(),
				placement.scale, placement.opacity);
		out.EndChild();
	}
}
