# Xbox Controller

**Options → Controls → Xbox Controller** shows the current bindings and lets
you adjust steering sensitivity, steering dead zone and ten race buttons.
The settings belong to this browser and preview origin. **Restore controller
defaults** resets the controller configuration.
Use Up / Down to focus a setting and Left / Right to change it with a controller.
Steering dead zone ranges from 0–35% and steering sensitivity from 50–150%.
The triggers have a fixed 3% rest threshold and can both report pressure.
The first connected controller with the standard mapping drives player one.

| Control | Default action |
| --- | --- |
| Left stick, horizontal | Analog steering |
| RT / LT | Analog throttle / brake |
| A | Handbrake |
| B | Horn / police siren |
| X | Reset car in eligible races |
| Y | Change camera |
| LB / RB | Shift down / up with Manual transmission |
| L3 | Spike strip in police races |
| R3 | Look behind |
| D-pad Left | Toggle map |
| D-pad Down | Headlights |
| Menu | Pause |
| View + D-pad Up | Toggle LiveKit microphone in IPX |
| View + D-pad Down | Toggle LiveKit voice playback in IPX |
| View + D-pad Right | Cycle game volume during a race |

In menus, use the D-pad or left stick to move, **A** to select and **B**
to go back. In an IPX lobby with a scrollable roster, **View + LB** focuses
it. Scroll with Up / Down and press **B** to return focus to the game. In
player and room name dialogs, **A** accepts the current name. Press **X**
to edit, use the D-pad to choose a character, press **A** to add it, **X**
to delete, **Menu** to finish and **B** to cancel.

## Input path

Previously the SDL joystick compatibility layer translated stick values
beyond approximately 92% into arrow keys. It treated buttons 6 and 7 as
Escape and Enter and most other buttons as Space. The web controller reads the
[standard Gamepad mapping](https://www.w3.org/TR/gamepad/#remapping).
It supplies three analog values to EA's local input sample before
`48fa10` hands it to the game or IPX. EA steering is signed from −128
to 127, and the independent pedals run from 0 to 255. The digital actions
use the existing EA keyboard input path and the port's shared touch input
dispatcher. The configurable EA keyboard actions follow the current native
keyboard bindings. Keyboard steering takes priority when nonzero and each pedal
uses the greater of the keyboard and controller values. The local pad
sample clears on blur, page hide, phase exit or device disconnect.

## Automated validation

- The 19 component tests cover controller pressure curves, remapping,
  controller focus and disconnect, native keyboard bindings, Web Controls,
  touch input and the LiveKit room rules.
- Chromium with a simulated Gamepad API started One Player and navigated
  Garage, Options and controller preferences. The native car consumed
  intermediate steering and pedal values, accepted the keyboard while the pad
  was active and returned to zero on release and disconnect. The preferences
  restored after a page reload. Native command flags verified the
  handbrake, both shift buttons and headlights. The camera and look-behind
  views were checked on the rendered frames.
- The native Quit to Race Results route reached Race Summary. The controller
  moved the focus, opened the results selector and returned to Game Setup.
- Two Chromium clients created, joined, readied and started a dedicated
  IPX room with simulated controllers. Native samples from both worlds
  matched each participant's controls, including neutral after one pad
  disconnected. The voice chords changed the host's actual LiveKit track
  state with a simulated microphone.
- Safari with a simulated Gamepad API confirmed controller-only launch and
  the Garage round trip. These tests did not pair physical hardware.

One Chromium run aborted in native code while loading Single Race. The
subsequent isolated run and the repeat with concurrent menu validation
completed the same Race Results route. The initial abort remains unattributed.

Run the component checks from the repository root.

```sh
node --test tests/test_web_xbox_controller.cjs tests/test_web_controls_shortcuts.cjs \
  tests/test_web_touch_controls.cjs tests/test_netipx_livekit_voice.cjs
```

## Physical controller check

1. Open the isolated preview in Safari or Chromium. Connect an Xbox controller
   over Bluetooth or USB. Press and release any button so the browser exposes
   the device. Press **A** at **Start game**.
2. Navigate with the D-pad from Game Setup to Garage and then Options. Open
   **Controls → Xbox Controller** and verify the connected status. Change one
   button and adjust dead zone or sensitivity. Reopen the page and check that
   the new values persisted.
3. In One Player, select a car with Manual transmission. Try partial steering
   and both triggers at 25%, 50% and full travel, then use the handbrake,
   gears, camera and pause. Hold a pedal, disconnect the controller, then
   reconnect and release it before driving again. Also try the keyboard
   while the controller is connected.
4. Use two isolated IPX clients. Create and join a room, ready both players
   and start. Check partial inputs and neutral from each car on the other
   client. Use the three **View** chords and confirm the expected indicators.
   If the browser requests microphone access or audio permission, accept
   using the browser's permission interface. Verify voice in both directions.
   Browser permission prompts and browser autoplay settings are managed by
   the browser.
5. Use **Quit → Race Results** in a One Player race and return to the menu.
   Verify the lobby, Garage and results
   accept the D-pad, **A** and **B** without keyboard or mouse.
