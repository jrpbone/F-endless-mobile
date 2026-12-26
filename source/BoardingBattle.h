/* BoardingBattle.h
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

#include <string>

class Ship;



// The battle that is fought inside a ship when the player boards it. It is a
// separate screen of the Android app that covers the game, and the game waits
// until it is over. On other platforms there is no battle.
class BoardingBattle {
public:
	// How a battle ended.
	class Result {
	public:
		// Read the result that the battle handed over.
		explicit Result(const std::string &text);

		// The ways a battle can end: "capture", "steal", "left", "blown", "dead", "cancel", or "error".
		std::string outcome = "error";
		// If something went wrong, what it was.
		std::string why;
		bool won = false;
		// The number of men that the player lost, and of enemies who were beaten.
		int lost = 0;
		int fallen = 0;
		// How long it took, in seconds.
		int seconds = 0;
	};


public:
	// Check if there can be a battle inside the given ship. Drones, creatures,
	// and ships from plugins do not have any rooms.
	static bool IsAvailable(const Ship &victim);
	// Open the battle.
	static void Start(const Ship &you, const Ship &victim);
	// Get what the battle handed over, or an empty string if it is not over yet.
	static std::string Poll();
	// Stop waiting for the battle.
	static void Cancel();
};
