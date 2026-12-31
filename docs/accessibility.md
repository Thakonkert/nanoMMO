# Accessibility

What the game does for players with a disability, on a computer, on a phone and in the browser, with what is
still missing. The settings are on the Accessibility page of the menu (O) and are kept under `access` in
`settings.txtpb`.

The target is level AA of the [Web Content Accessibility Guidelines](https://www.w3.org/TR/WCAG22/), WCAG 2.2.
They are written for pages, and the parts on contrast, flashes, motion and keys fit a game as well.

## Motion and flashes

A heavy blow moves and lights up the whole picture, which can bring on dizziness, a migraine or a seizure.

| Effect | What it does | Strength, `ScreenMotion` |
|---|---|---|
| Shake | Moves the camera by up to 0.2 m per `size` of the skill's `SHAKE` | `blows`, the slider Screen shake on the Graphics page |
| Flash | Draws the frame in two tones for 50 to 70 ms, in three skills | `blows` |
| Split colors | Pulls red and blue apart at the edges | `blows` |
| Zoom | Brings the camera closer during a skill | `zoom` |
| Lightning | Lights up the sky and the land twice in 0.45 s | `lightning` |

![Less motion on the Accessibility page of the settings, with a note on what it takes away](screens/less-motion.webp)

- Less motion on the Accessibility page takes all five away (`MotionOf`, `client/render/graphics.h`). The bolt, the
  thunder and the marks on the ground stay, as a player reads the fight by them.
- Until the player sets it, the switch follows the system. `ReadSystemPreferences`
  (`client/platform/system_preferences.h`) asks at the start and again as the window gets the focus, since the
  settings of the system are another window.

  | System | The setting |
  |---|---|
  | macOS | Reduce motion, under Accessibility and Display |
  | Windows | Animation effects, turned off |
  | A browser | `prefers-reduced-motion`, which it takes from the system |
  | Linux and Android | None yet, and the switch in the game does it |

- WCAG 2.3.1 allows three flashes within a second. Stormcaller, Scorched Earth and Heart of Stone have one
  each and take 20, 35 and 40 s to be ready again, and a client draws the flashes of its own player alone.
  A bolt lights the land up twice in 0.45 s, and the next one comes 3.3 s later or more (`Weather::Update`).

## Keys, mouse and touch

The Controls page has how the camera turns, over the list of keys. `ControlSettings`
(`client/platform/controls.h`) keeps it, under `controls` in `settings.txtpb`.

![Camera speed and Up lowers the camera on the Controls page](screens/controls-page.webp)

| Setting | Values | What it does |
|---|---|---|
| Camera speed | 25% to 300%, 100% at the start | Multiplies the turn and the tilt of the camera, by the keys, the mouse and a finger alike |
| Up lowers the camera | Off at the start | Turns the tilt around for all three |
| Run from one press to the next | Off at the start | Shift starts the run and ends it, which leaves one key to hold in place of two |
| Walk on after a press | Off at the start | A press of W walks ahead until the next press of W, A, S or D |

R picks the nearest monster and goes on to the next ([Fighting](gameplay.md#fighting)). With Strike on 1, which runs up
to the target first, a whole fight works from the keyboard. Until 0.118.79 a target took a click of the mouse.

### Choosing the keys

The list on the Controls page changes the keys as well. A click on an action, followed by a key, gives it that key,
and the action that had the key gets the old one in return. That way each action keeps one key, and a key has one
action.

![The list of keys on the Controls page, where Walk to the right waits for its new key](screens/choose-a-key.webp)

```
  settings.txtpb           ControlSettings::keys          KeysInUse()
  controls {        --->   KeyTable, 37 actions    --->   KeyPressed(Action::kBag)   Input, GameMenu, App
    keys {                 Give() swaps two keys          KeyName(Action::kBag)      help, tips, hotbar, hints
      key: "bag"
      value: 66
    }
  }
```

- The file keeps the changed ones alone, under the names of `CodeOf` (`client/platform/key_table.h`). A new action in
  a later version whose usual key is taken gets the free one.
- A key is a place on the keyboard, as in GLFW, and W A S D are where a French keyboard has Z Q S D. A computer shows
  the letter that is printed there. A browser shows the American one, since a page can't ask for the layout in Safari
  and Firefox.
- The texts of the game take the keys from the same table. A tip is written as `Hold $0 to jump higher` with
  `Action::kJump` beside it, and `Keyed` (`client/ui/key_names.h`) puts the name of the key in.
- Escape, Enter, Tab, Ctrl, Cmd, Alt, F5 and F11 stay as they are. The game or the browser needs them
  (`KeyTable::MayHave`).
- Arrows left and right turn the camera beside Q and E, until the player gives them to another action. Someone who
  walks with the arrows gives the four of them to the four walks.

### Walking on

A walk that goes on this way (`StayingKeys`) follows the camera, which Q and E turn, and lasts while you write in the
chat. It ends as the menu opens, as you die, and with a click on another place to walk to.
