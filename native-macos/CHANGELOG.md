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
