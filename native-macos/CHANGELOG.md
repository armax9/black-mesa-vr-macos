# Native macOS Alpha 4

Native build 382 continues the [Windows Hands-On update](https://github.com/Hochgeschwindigkeitsrennfahrer/black-mesa-vr/releases/tag/stable-26768221.12) on [bms_osx](https://github.com/Yash-Singh1/bms_osx) with Metal and MoltenVR.

## What changed since Alpha 3

- **Weapons and hands.** Dropped magazines keep their remaining rounds. Improved manual reloading, support hand priority and crossbow handling. Adapted the original mod’s sleeve clipping for compatible weapon models.
- **Interaction.** More consistent contact with door handles, push bars, lockers and hatches. Hands-only ladder mode now prevents accidental climbing when using nearby objects.
- **Comfort and controls.** Updated wrist indicators, controller hints, gesture controls and reset options. Low health feedback now follows the upstream vibration settings.
- **Graphics and audio.** Adjusted stereo glow and lightning, lever sounds and directional audio on Mac.
- **Steam.** Faster browsing of large save lists. The launcher checks the selected game library for Blue Shift and the classic weapon pack, including libraries on external drives.

## Test scope

Automated tests exercised at least one behavior from each of the 84 applicable Windows release notes entries, using simulated tracking and inputs. Some checks used substitute data for add-ons and controllers. Full campaign play, real Workshop content, comfort and performance in a headset still need testing.

# Native macOS Alpha 3

Native build 351 brings the [Hands-On Update](https://github.com/Hochgeschwindigkeitsrennfahrer/black-mesa-vr/releases/tag/stable-26768221.11) and [its .12 fixes](https://github.com/Hochgeschwindigkeitsrennfahrer/black-mesa-vr/releases/tag/stable-26768221.12) to Apple Silicon through [bms_osx](https://github.com/Yash-Singh1/bms_osx), Metal and MoltenVR.

## What changed since Alpha 2

- **Picking things up.** Point at an item and pull the trigger. Bring health or batteries to your chest, and ammo to your shoulder or hip. Hold an item in each hand or use your free hand while keeping your gun out. Heavy props can take both hands to move.
- **Interacting with the world.** Open supported doors by their handles, operate train levers, press switches, turn valves and break glass. The visible hand now stops at button faces and charger panels. The tracked hand still determines when a press registers.
- **Weapons.** Take ammo from compatible weapons, manage dropped magazines, use dynamic holsters and choose when a new weapon goes straight into your hand. Updated weapon switching, manual reloads and the crossbow.
- **Hands and HUD.** Updated glove contact, controller hints, left-handed labels, wrist indicators, hazard icons and low-health feedback.
- **Rendering and audio.** Updated stereo sun shadows, water, particles, window focus and map transitions. VR disables motion blur. Glass sounds originate at the broken pane. Includes selected [macOS engine fixes](https://github.com/Yash-Singh1/bms_osx/commit/883dc3945efeac261d5a348e228f05afc4d091d2).

## Test scope

Automated checks included scripted inputs on office, Lambda Core and Xen maps, plus 39 standalone checks. The release checklist covers 84 macOS-relevant entries, sometimes only part of an entry. Physical headset comfort, end-to-end campaign play, third-party maps and other controller families still need player testing. If you find a problem, include your map, controller, Mac model and whether it happens in the headset, the mirror or both.

# Native macOS Alpha 2

Changes since [Alpha 1](https://github.com/armax9/black-mesa-vr-macos/releases/tag/macos-v0.1.0-alpha.1). Based on native build 265 with an updated Metal launch setting. The build kit now targets [Black Mesa VR stable-26768221.9](https://github.com/Hochgeschwindigkeitsrennfahrer/black-mesa-vr/releases/tag/stable-26768221.9).

## Playing in VR

- Carry two eligible physics objects at once. Holster your weapon, reach for each object and hold the corresponding grip. Release either hand independently. A loose valve wheel can be picked up by its centre, spokes or rim. Grab the rim to turn an installed wheel.
- A dark loading screen with a LOADING indicator replaces the frozen scene on supported single-player map transitions. Head rotation stays active during loading.
- Updated the crossbow scope, bolt and string handling, weapon previews, reload state, wheel sounds and haptics. The weapon wheel follows the assigned controller.
- Improved glove lighting, holster placement, interaction with levers and contact after releasing an object. Experimental physical doors are available under **Developer Pages → Physical Doors** for supported door types. They are off by default.
- In **Turn only** mode, looking around while a map loads no longer changes the movement direction when the player and tracking space keep their orientation.
- Updated the opening titles and sky projection during the canyon tram ride.

## Engine and performance

- Integrated [Cordo52’s changes for bms_osx](https://github.com/Yash-Singh1/bms_osx/pull/1), including ARM64 save handling, physics, shadows, shaders and menu fixes.
- Prepare hand and weapon models during loading to reduce first-use stalls. On one office save, the median worst frame interval during the first ten seconds dropped from 100.4 to 20.2 ms across three launches per build.
- The VR launcher now waits for texture dependencies at the fragment stage. It keeps texture fences enabled. Add `+mtl_fence_stage 0` to Steam launch options to restore the previous timing if you see rendering artifacts. Remove the option to try the new setting again.

## Measurements and limits

On an M3 Max, two comparisons at the same spot in Xen (`bm_c4a1b`) went from 76.6 to 80.9 FPS and from 76.6 to 80.8 FPS. The time from OpenXR frame start to both eyes being ready on the GPU fell by about 1.4 ms. In a separate 72 Hz run, the updated setting delivered about 71.6 FPS there.

These comparisons isolate the Metal setting on the same build. They used scripted head turns, 1728 × 1984 pixels per eye, a stationary player and no headset video stream. Results vary by scene. These measurements exclude encoding, transport and display latency. The full campaign, comfort in a headset and every controller layout still need player testing.
