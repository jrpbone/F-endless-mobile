# F-endless-mobile

Endless Sky for Android tablets and phones, with standard game controls: a joystick on the left, action buttons on the right, and an action wheel you open by holding your ship.

This is a personal fork by [John Ralph P. Bone (@jrpbone)](https://github.com/jrpbone). It is unofficial, and is not affiliated with or endorsed by the projects it builds on.

**The Android port is the work of [thewierdnut](https://github.com/thewierdnut), in [endless-mobile](https://github.com/thewierdnut/endless-mobile).** This fork only changes the touch controls on top of it. The game itself is [Endless Sky](https://github.com/endless-sky/endless-sky), created by Michael Zahniser and its contributors.

![Steering with the joystick while firing](docs/screenshots/touch-controls.jpg)

## About the game

Endless Sky is a 2D space trading and combat game. Start with a small ship, then trade, carry passengers, take missions, hunt pirates or follow the main story. The [official website](https://endless-sky.github.io/) has the player's manual.

## What this fork changes

- **Joystick on by default.** It follows the thumb that started on it, even outside the ring, and ignores tiny movements. Tapping empty space no longer steers the ship.
- **Steer and act at the same time.** Other fingers can press buttons without interrupting the joystick.
- **New buttons.** Afterburner, land, and target nearest enemy.
- **Action wheel.** Hold your ship and drag to an action. The game pauses while the wheel is open.

## Controls

| Action | How |
| --- | --- |
| Steer and accelerate | Drag the joystick on the left |
| Afterburner | Hold its button, or double tap and hold the joystick |
| Fire, missiles, jump, map, land, target enemy | Buttons on the right |
| Target a ship or planet | Tap it |
| Open the action wheel | Hold your own ship, or drag away from it |
| Choose an action | Drag to it, then lift your finger |
| Cancel the wheel | Lift your finger in the middle |
| Zoom | Pinch |

![Action wheel with a ship targeted](docs/screenshots/action-wheel.jpg)

The wheel always offers land, target nearest enemy, stop, star map and player info. Depending on your ship and target, it can also offer talk, board, scan, jump, cloak and target asteroid.

If the joystick is missing, turn on **Onscreen Joystick** in Preferences.

## Install

You need Android 5.0 or newer on an ARM device.

1. Sign in to GitHub and open the [Actions tab](https://github.com/jrpbone/F-endless-mobile/actions).
2. Open the latest **CI** run that has an **Artifacts** section at the bottom.
3. Download `endless-mobile-debug-latest.apk` and unzip it to get `app-debug.apk`.
4. Open `app-debug.apk` on your device and allow the install.

> **Back up your saves first.** This fork uses the same app ID as the original port but a different signing key. You must uninstall the F-Droid version before installing this one, and uninstalling can delete your saves. Later builds may need the same steps.

For the original port, use [F-Droid](https://f-droid.org/packages/com.github.thewierdnut.endless_mobile/).

## Status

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
