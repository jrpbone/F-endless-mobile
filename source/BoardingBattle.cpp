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
#include "GameData.h"
#include "Gamerules.h"
#include "Government.h"
#include "Outfit.h"
#include "Ship.h"

#ifdef __ANDROID__
#include "AndroidBattle.h"
#endif

#include <algorithm>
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

	string Number(double value)
	{
		ostringstream out;
		out.precision(12);
		out << value;
		return out.str();
	}

	// Count the hand to hand weapons of a ship, and get the most common one.
	int CountWeapons(const Ship &ship, string &name)
	{
		int total = 0;
		int most = 0;
		for(const auto &[outfit, count] : ship.Outfits())
			if(count > 0 && (outfit->Get("capture attack") > 0. || outfit->Get("capture defense") > 0.))
			{
				total += count;
				if(outfit->Get("capture attack") > 0. && count > most)
				{
					most = count;
					name = outfit->DisplayName();
				}
			}
		return total;
	}

	// The captains of these governments rather blow up their ship than lose it.
	bool IsFanatic(const Government *government)
	{
		if(!government)
			return false;
		const string &name = government->TrueName();
		return name.starts_with("Pirate") || name.starts_with("Korath") || name.starts_with("Marauder")
			|| name == "Hai (Unfettered)" || name.starts_with("Bounty");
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
		else if(key == "beaten")
			beaten = true;
		else if(key == "sabotage")
			sabotage = true;
		else if(key == "damage")
			damaged = true;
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
		else if(key == "join")
			joined = max<int>(0, node.Value(1));
		else if(key == "shot")
			shot = max<int>(0, node.Value(1));
		else if(key == "vets")
		{
			hasVeterans = true;
			veterans = node.Token(1);
		}
		else if(key == "take" && node.Size() >= 3)
			taken.emplace_back(node.Value(1), node.Value(2));
	}
}



bool BoardingBattle::IsAvailable(const Ship &victim)
{
	// There must be somebody to fight.
	if(!victim.Crew() || victim.IsYours() || GameData::GetGamerules().QuickBoarding())
		return false;
#ifdef __ANDROID__
	return AndroidBattle().HasShip(victim.TrueModelName());
#else
	return false;
#endif
}



void BoardingBattle::Start(const Ship &you, const Ship &victim, const Setup &setup)
{
	const Gamerules &rules = GameData::GetGamerules();
	string yourWeapon;
	string theirWeapon;
	const int yourWeapons = CountWeapons(you, yourWeapon);
	const int theirWeapons = CountWeapons(victim, theirWeapon);
	// The crew that is needed to fly stays behind.
	const int men = max(0, min(you.Crew() - max(1, you.RequiredCrew()), yourWeapons));
	// Heavier reactors take longer until they blow up.
	double reactor = 0.;
	for(const auto &[outfit, count] : victim.Outfits())
		if(count > 0 && outfit->Get("energy generation") > 0.)
			reactor += outfit->Mass() * count;

	static const string LEVEL[] = {"easy", "normal", "hard"};
	ostringstream out;
	out << "{\"me\":" << Quote(you.TrueModelName())
		<< ",\"need\":" << max(1, you.RequiredCrew())
		<< ",\"crew\":" << you.Crew()
		<< ",\"bunks\":" << static_cast<int>(you.Attributes().Get("bunks"))
		<< ",\"men\":" << men
		<< ",\"cargo\":" << you.Cargo().Free()
		<< ",\"target\":" << Quote(victim.TrueModelName())
		<< ",\"name\":" << Quote(victim.GivenName())
		<< ",\"tcrew\":" << victim.Crew()
		<< ",\"tneed\":" << victim.RequiredCrew()
		<< ",\"tbunks\":" << static_cast<int>(victim.Attributes().Get("bunks"))
		<< ",\"tguns\":" << theirWeapons
		<< ",\"tgun\":" << Quote(theirWeapon)
		<< ",\"worth\":" << victim.Cost()
		<< ",\"reactor\":" << Number(reactor)
		<< ",\"sd\":" << (IsFanatic(victim.GetGovernment()) ? 1 : 0)
		<< ",\"cap\":" << (setup.noCapture.empty() ? 1 : 0)
		<< ",\"capwhy\":" << Quote(setup.noCapture)
		<< ",\"alert\":" << (setup.isAlert ? 1 : 0)
		<< ",\"level\":" << Quote(LEVEL[clamp(static_cast<int>(rules.GetBoardingDifficulty()), 0, 2)])
		<< ",\"lock\":" << Number(rules.BoardingLockedDoor())
		<< ",\"vets\":" << Quote(setup.veterans)
		<< ",\"parts\":[";
	bool isFirst = true;
	for(const Item &item : setup.items)
	{
		if(!isFirst)
			out << ',';
		isFirst = false;
		out << '[' << Quote(item.name) << ',' << item.count << ',' << Number(item.mass) << ',' << item.value
			<< ',' << Quote(item.category) << ',' << (item.isEssential ? 1 : 0) << ',' << (item.inCargo ? 1 : 0) << ']';
	}
	out << "]}";
#ifdef __ANDROID__
	AndroidBattle().Start(out.str());
#endif
}



BoardingBattle::Split BoardingBattle::ShareCrew(const Ship &you, const Ship &victim, int yourCrew, int joined)
{
	const int yourNeed = max(1, you.RequiredCrew());
	const int theirNeed = victim.RequiredCrew();
	const int yourBunks = you.Attributes().Get("bunks");
	const int theirBunks = victim.Attributes().Get("bunks");

	Split split;
	// The same steps as in the battle, where the player sees the result in advance.
	split.yours = min(yourCrew, yourNeed);
	int extra = yourCrew - split.yours;
	int moved = min(joined, yourNeed - split.yours);
	split.yours += moved;
	joined -= moved;

	split.captured = min(joined, theirNeed);
	joined -= split.captured;
	moved = min(extra, theirNeed - split.captured);
	split.captured += moved;
	extra -= moved;
	split.isEnough = split.yours >= yourNeed && split.captured >= theirNeed;

	moved = min(joined, max(0, theirBunks - split.captured));
	split.captured += moved;
	joined -= moved;
	split.yours += extra;
	moved = min(joined, max(0, yourBunks - split.yours));
	split.yours += moved;
	split.left = joined - moved;
	return split;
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
