/* BoardingBattle.cpp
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

#include "BoardingBattle.h"

#include "DataFile.h"
#include "DataNode.h"
#include "Ship.h"

#ifdef __ANDROID__
#include "AndroidBattle.h"
#endif

#include <sstream>

using namespace std;

namespace {
	// Write a string so that the battle can read it as JSON.
	string Quote(const string &text)
	{
		string result = "\"";
		for(char c : text)
		{
			if(c == '"' || c == '\\')
				result += '\\';
			if(static_cast<unsigned char>(c) >= ' ')
				result += c;
		}
		return result + '"';
	}
}



BoardingBattle::Result::Result(const string &text)
{
	istringstream in(text);
	const DataFile file(in);
	for(const DataNode &node : file)
	{
		const string &key = node.Token(0);
		const bool hasValue = node.Size() >= 2;
		if(key == "won")
			won = true;
		else if(!hasValue)
			continue;
		else if(key == "result")
			outcome = node.Token(1);
		else if(key == "why")
			why = node.Token(1);
		else if(key == "lost")
			lost = node.Value(1);
		else if(key == "fallen")
			fallen = node.Value(1);
		else if(key == "time")
			seconds = node.Value(1);
	}
}



bool BoardingBattle::IsAvailable(const Ship &victim)
{
	// There must be somebody to fight.
	if(!victim.Crew() || victim.IsYours())
		return false;
#ifdef __ANDROID__
	return AndroidBattle().HasShip(victim.TrueModelName());
#else
	return false;
#endif
}



void BoardingBattle::Start(const Ship &you, const Ship &victim)
{
	const string request = "{\"me\":" + Quote(you.TrueModelName())
		+ ",\"need\":" + to_string(you.RequiredCrew())
		+ ",\"target\":" + Quote(victim.TrueModelName())
		+ ",\"name\":" + Quote(victim.GivenName()) + "}";
#ifdef __ANDROID__
	AndroidBattle().Start(request);
#endif
}



string BoardingBattle::Poll()
{
#ifdef __ANDROID__
	return AndroidBattle().Poll();
#else
	return {};
#endif
}



void BoardingBattle::Cancel()
{
#ifdef __ANDROID__
	AndroidBattle().Cancel();
#endif
}
