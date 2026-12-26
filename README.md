# F-endless-mobile

Endless Sky for Android tablets and phones, with standard game controls: a joystick on the left, action buttons on the right, and an action wheel you open by holding your ship.

This is a personal fork by [John Ralph P. Bone (@jrpbone)](https://github.com/jrpbone). It is unofficial, and is not affiliated with or endorsed by the projects it builds on.

**The Android port is the work of [thewierdnut](https://github.com/thewierdnut), in [endless-mobile](https://github.com/thewierdnut/endless-mobile).** This fork only changes the touch controls on top of it. The game itself is [Endless Sky](https://github.com/endless-sky/endless-sky), created by Michael Zahniser and its contributors.

![Steering with the joystick while firing](docs/screenshots/touch-controls.jpg)

## About the game

Endless Sky is a 2D space trading and combat game. Start with a small ship, then trade, carry passengers, take missions, hunt pirates or follow the main story. The [official website](https://endless-sky.github.io/) has the player's manual.

## What this fork changes

- **Joystick that follows your hand.** It stays hidden until you touch the lower left part of the screen, then appears under your thumb.
- **Steer and act at the same time.** Other fingers can press buttons without interrupting the joystick.
- **Organized buttons.** Star map, jump and land sit below the ship status, with large attack and missile buttons under your right thumb.
- **Next enemy and next friendly.** Each starts with the nearest ship, then cycles through the rest.
- **Ship wheel.** Hold your ship to talk, board, stop and more. Every action keeps its own place.
- **Easier wheels.** A short drag is enough to choose, and the fleet and menu wheels can also be tapped open.
- **Planet display.** The target circle shows the planet you are landing on, until you target a ship.
- **Your own formation.** Give each escort a place around your ship. Assigned escorts hold it, even in combat, and the whole formation moves at a speed the slowest ship can keep.
- **Protected wrecks.** A few seconds after a ship is disabled, most stray shots miss it, so you have time to board it.
- **Jettison while boarding.** Drop cargo from the boarding screen to make space for loot.
- **Monthly crew pay.** Salaries add up daily and are paid on the first day of the month.
- **Boarding battles.** Board a disabled ship and fight your way to its captain in first person, loud or in stealth. Then take its parts or capture it. The old boarding screen is a game rule away.

## Controls

| Action | How |
| --- | --- |
| Steer and accelerate | Touch the lower left area and drag |
| Afterburner | Hold its button, below the target circle |
| Attack, missiles, star map, jump, land | Buttons on the right |
| Target the next enemy or friendly ship | Their buttons on the right |
| Target a ship or planet | Tap it |
| Clear the target | Double tap the target circle |
| Ship wheel | Hold your own ship, or drag away from it |
| Fleet orders | Hold or tap the fleet button (shown when you have escorts) |
| Menu wheel | Tap the double arrow in the corner |
| Cancel a wheel | Lift your finger where you started, or tap an empty spot |
| Zoom | Pinch |

### Custom buttons

On the main menu, tap **Edit Buttons**.

- Drag a button to move it. Buttons can't overlap each other.
- Tap a button, then use the sliders to change its size and opacity.
- **Save** keeps your layout, **Cancel** undoes your changes, and **Reset all** brings back the default layout (tap **Save** to keep it).

If you move a wheel button near an edge, its options turn to stay on the screen.

### Choosing ships in shops

- Tap a ship icon in the outfitter or shipyard to select only that ship.
- Hold an icon to start selecting several ships, then tap others to add or remove them. This ends when only one ship is left.
- Drag an icon to reorder your fleet.

### Formation

| Action | How |
| --- | --- |
| Select an escort | Tap it, or tap its icon in the lower left corner |
| Give it a place | Double tap where it should be |
| Deselect it | Tap empty space once |
| Remove it from the formation | Double tap it, or its icon |
| End the formation | Tap your own ship three times |

Your ship is the center, and the formation turns with it. Escorts without a place behave as usual. The formation breaks up for jumps and landings, then forms again. The afterburner lets you leave the formation's speed limit, so you can escape.

![Action wheel with a ship targeted](docs/screenshots/action-wheel.jpg)

The ship wheel has talk to ship, board, target asteroid, fast-forward, stop, message log, player info and talk to planet. Actions you can't use right now are dimmed.

If the joystick is missing, turn on **Onscreen Joystick** in Preferences.

### Disabled ships

A ship that has been disabled for 2.5 seconds becomes protected. After that:

- Each shot that reaches it has a 33.33% chance to do damage, no matter who fired it. The rest fly past.
- A ship you are targeting always takes your full damage. If it is friendly, you lose reputation as usual.
- Hitting a disabled ship by accident never costs you reputation.
- You and your escorts cannot damage your own ships. Your disabled ships have their own hit chance.
- Ships that a mission wants you to destroy are not protected.

### Jettisoning cargo while boarding

Tap **Jettison** on the boarding screen, choose an item, then enter how much to drop. Tapping **Take** without enough space offers the same list. Mission cargo is not listed.

### Crew pay

Each crew member earns 1,000 credits per month, collected on the first day of the month. The bank shows what they have earned so far, and you get a reminder three days before. Crew who die before payday are not paid.

You can change all of these numbers, or turn the features off, on the third page of **Gamerules**. That button is on the main menu, but it is hidden for pilots whose gamerules are locked, which is the default.

## Install

You need Android 5.0 or newer on an ARM device.

1. Sign in to GitHub and open the [Actions tab](https://github.com/jrpbone/F-endless-mobile/actions).
2. Open the latest **CI** run that has an **Artifacts** section at the bottom.
3. Download `endless-mobile-debug-latest.apk` and unzip it to get `app-debug.apk`.
4. Open `app-debug.apk` on your device and allow the install.

> **Back up your saves first.** This fork uses the same app ID as the original port but a different signing key. You must uninstall the F-Droid version before installing this one, and uninstalling can delete your saves. Later builds may need the same steps.

For the original port, use [F-Droid](https://f-droid.org/packages/com.github.thewierdnut.endless_mobile/).

## Status

This fork includes the original game's changes up to December 22, 2026 (version 0.11.5-alpha). That is a development version, so back up your saves before updating.

The new controls were tested with simulated touches in a desktop build. Testing on real Android devices is still in progress, so expect some rough edges. Report control problems in [this fork](https://github.com/jrpbone/F-endless-mobile), not to the original projects.

## Build

- **On GitHub:** go to Actions, choose **CI**, then **Run workflow** on the `android` branch.
- **Android, on your computer:** see the [Android build instructions](android/build_instructions.md).
- **Desktop:** see the [developer readme](docs/readme-developer.md).

Development happens on the `android` branch.

## Credits

- **Android port:** [thewierdnut](https://github.com/thewierdnut), author of [endless-mobile](https://github.com/thewierdnut/endless-mobile)
- **Original game:** Michael Zahniser and the [Endless Sky](https://github.com/endless-sky/endless-sky) contributors, listed in [credits.txt](credits.txt)
- **Touch controls in this fork:** [John Ralph P. Bone](https://github.com/jrpbone)

## License

The code is licensed under the [GNU GPL, version 3](license.txt) or later. Artwork, sounds and other assets have their own licenses, listed in the [copyright](copyright) file.
