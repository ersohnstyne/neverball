# Neverball

Tilt the floor to roll a ball through an obstacle course within the given time.

Collect coins to unlock the exit and earn extra balls.

| Coin type | Valuation |
| --------- | --------- |
| Red       | 5         |
| Blue      | 10        |
| Violet    | 25        |
| Lime      | 50        |

A ball is awarded for 100 coins, while **orange coins** worth 100 coins each.

ℹ️ ***NOTE:** If you are getting an error when trying to update then please uninstall previous version first. I'm really sorry for that, but that is the only solution for critical problem that I was able to find.*

## Setup

If this is the first time starting up the game or if the folder `Account` is missing within the user folder, this will hop you straight to your setup screen. Finish the game setup in order to start.

* Language selection
* Input presets
* Terms of Services
* Model Selection

To continue setup to the *Ball Model* in *Home Edition*, you must sign in with your WGCL account.

### Linked another Games

Under Windows, there's an linked game associated after selecting *Input Preset*. Install any one of these from In-Game, that meets the requirement.

* Switchball HD
* Super Waifu Ball

## How to Play

Click **Play** to begin.

### On a Computer

Mouse motion tilts the floor. Mouse buttons rotate the viewpoint. Mouse scroll wheel zooms camera in and out.

Keyboard is recommended for best experiences.

### On a Touchscreen

Swipe the left side of the screen to tilt the floor. Swipe the right side of the screen to rotate the camera. You can switch the touch control scheme in the in-game *Options*.

<<<<<<< HEAD
## User Folder

Neverball creates a folder on your system. This folder contains the `neverballrc` config file, your replays, addons, screenshots, and high scores.

Under Unix and Linux, and macOS, this folder is created in your home directory at `~/.neverball`.

Under Windows it is created in `Documents\My Games\Neverball`.

## Mouse Controls

These are the default mouse controls. Some of these are reassignable via the `neverballrc` config file.

Button | Option | Action
-------|--------|-------
Left  | `mouse_camera_l` | Max Speed
Right | `mouse_camera_r` | Rotate Camera
Middle | `mouse_camera_toggle` | Unassigned

Accepted values for the button mappings are: `none` (for no  mapping),
`left`, `right`, `middle` or a numeric mouse button index.
=======
Swipe the left side of the screen to tilt the floor. Swipe  the  right
side of the screen to rotate the camera.  You  can  switch  the  touch
control scheme in the in-game *Options*.

## User Folder

Neverball creates a folder on your system. This  folder  contains  the
`neverballrc` config file, your replays, addons, screenshots, and high
scores.

Under Unix, Linux, and macOS this  folder  is  created  in  your  home
directory at `~/.neverball`.

Under Windows it is created at `Documents\My Games\Neverball`.

## Mouse Controls

These are the default mouse controls. Some of these  are  reassignable
via the `neverballrc` config file.

Button | Option | Action
-------|--------|-------
Left  | `mouse_camera_l` | Rotate the view left
Right | `mouse_camera_r` | Rotate the view right
Middle | `mouse_camera_toggle` | Toggle between camera 1 and camera 3
none | `mouse_camera_1` | Chase Camera
none | `mouse_camera_2` | Lazy Camera
none | `mouse_camera_3` | Manual Camera

Accepted values for the button mappings are: `none` (for no  mapping),
`left`, `right`, `middle` or a numeric mouse button index.

Holding down  both  view  rotation  buttons  freezes  camera  rotation
similar to the **Manual Camera**.

Other options that apply to mouse controls:

* `mouse_sense 300`

    This key corresponds  to  *Mouse  Sensitivity*  in  the  *Options*
    screen.

    This key controls mouse (and touch) sensitivity. The  value  gives
    the number of screen pixels the pointer must move  to  rotate  the
    floor through its  entire  range.  A  smaller  number  means  more
    sensitive.

* `mouse_invert 0`

    This key inverts the vertical mouse axis if set to `1`.
>>>>>>> 76584042e702b43b32d04403dbab61a7f8577fe9

Other options that apply to mouse controls:

<<<<<<< HEAD
```
mouse_sense 300
```

This key corresponds to *Mouse Sensitivity* in the *Options* -> *Controls* screen.

This key controls mouse (and touch) sensitivity. The  value  gives
the number of screen pixels the pointer must move  to  rotate  the
floor through its  entire  range.  A  smaller  number  means  more
sensitive.

```
mouse_invert 1
```

This key inverts the vertical mouse axis if set to `1`.

This key corresponds to *Invert Y Axis* in the *Options* -> *Controls* screen.

## Keyboard Shortcuts

The following keyboard controls are defined by default; most of them can be reassigned via the `neverballrc` file.

Key   | Option | Action (In-Game) | Action (Main Menu)
------|--------|------------------|-------------------
Esc   | | Pause and resume | Exit
Space | | Web: pause and resume |N/A
Enter | | N/A | Perform selected action
1     | `key_camera_1` | Chase Camera (Default in Neverball) | N/A
2     | `key_camera_2` | Static / Lazy Camera (Default in Switchball) | N/A
3     | `key_camera_3` | Manual Camera | N/A
E     | `key_camera_toggle` | Toggle between camera 1 and camera 3 | N/A
F1    | | Hide HUD
F5    | | Dev: toggle lookaround mode (Not available in release builds) | Reload the folder (Level sets and Replays)
F6    | | Dev: toggle wireframe mode (Not available in release builds) | =
F7    | | Dev: reload lights and materials (Not available in release builds) | =
F8    | | Dev: snap level shots for an entire set (Not available in release builds) | =
F9    | `fps` | Toggle FPS counter | N/A
F10   | | Hide HUD | N/A
F11   | | Toggle fullscreen | Toggle fullscreen
F12   | | Snap a screenshot | Snap a screenshot
Up    | `key_camera_forward` | Tilt the floor forward | N/A
Down  | `key_camera_backward` | Tilt the floor backward | N/A
Left  | `key_camera_left` | Tilt the floor left | N/A
Right | `key_camera_right` | Tilt the floor right | N/A
D     | `key_camera_r` | Rotate the view right | N/A
S     | `key_camera_l` | Rotate the view left | N/A
Shift | `key_rotate_fast` | Fast camera rotation | N/A
R     | `key_restart` | Restart the current level (only for classic, campaign and standalone) | N/A
Tab   | `key_score_next` | N/A | Cycle through highscores in the score table
[     | | N/A | Previous page on paginated screens
]     | | N/A | Next page on paginated screens

```
key_camera_1      1
key_camera_2      2
key_camera_3      3
key_camera_l      s
key_camera_r      d
key_camera_toggle e
```

ℹ️ ***`key_camera_toggle` toggles camera behaviour between 1 and 3.***

These keys define keyboard mappings for camera selection and rotation.

The default values for these keys changed with version 1.7.1. Some players may be interested in using the new values. They were as follows:

```
key_camera_1      3
key_camera_2      1
key_camera_3      2
key_camera_l      a
key_camera_r      d
key_camera_toggle c
```

This key corresponds to *Preset* in the *Options* -> *Controls* screen.

```
key_forward  up
key_backward down
key_left     left
key_right    right
```

These keys define keyboard mappings for tilt control.

This key corresponds to *Preset* in the *Options* -> *Controls* screen.

=======
The following keyboard controls are defined by default; some  of  them
can be reassigned via the `neverballrc` config file.

Key   | Option | Action
------|--------|-------
Esc   | | Pause and resume / Exit
Space | | Web: pause and resume
Enter | | Perform selected action
1     | `key_camera_1` | Chase Camera
2     | `key_camera_2` | Lazy Camera
3     | `key_camera_3` | Manual Camera
E     | `key_camera_toggle` | Toggle between camera 1 and camera 3
F5    | | Dev: toggle lookaround mode
F6    | | Dev: toggle wireframe mode
F7    | | Dev: reload lights and materials
F8    | | Dev: snap level shots for an entire set
F9    | `fps` | Toggle FPS counter
F10   | | Hide HUD
F11   | | Toggle fullscreen
F12   | | Snap a screenshot
Up    | `key_camera_forward` | Tilt the floor forward
Down  | `key_camera_backward` | Tilt the floor backward
Left  | `key_camera_left` | Tilt the floor left
Right | `key_camera_right` | Tilt the floor right
D     | `key_camera_r` | Rotate the view right
S     | `key_camera_l` | Rotate the view left
Shift | `key_rotate_fast` | Fast camera rotation
R     | `key_restart` | Restart the current level
Tab   | `key_score_next` | Cycle through highscores in the score table
[     | | Previous page on paginated screens
]     | | Next page on paginated screens

>>>>>>> 76584042e702b43b32d04403dbab61a7f8577fe9
## Gamepad controls

Full game controller support with hotplug detection is  available  out
of the box on all platforms, including on build/platform  combos  such
as on the web version running on a mobile device. Axis/button mappings
are reassignable via the in-game *Options* -> *Controls* ->  *Gamepad*
screen.

<<<<<<< HEAD
```
joystick_axis_x0 0
joystick_axis_y0 1
```

Maps device axes to Neverball stick 0 (left stick)

```
joystick_axis_x1 3
joystick_axis_y1 4
```

Maps device axes to Neverball stick 1 (right stick)

```
joystick_axis_x0_invert 0
joystick_axis_y0_invert 0
joystick_axis_x1_invert 0
joystick_axis_y1_invert 0
```

Inverts a stick axis when set to `1`

```
joystick_button_a 0
joystick_button_b 1
joystick_button_x 2
joystick_button_y 3
joystick_button_l1 4
joystick_button_r1 5
joystick_button_l2 6
joystick_button_r2 7
joystick_button_select 8
joystick_button_start 9
```

Maps device buttons to Neverball buttons.
=======
Here are the joystick-related `neverballrc` options recognized by  the
game:

* `joystick_axis_x0 0`\
`joystick_axis_y0 1`

    Maps device axes to Neverball stick 0 (left stick).

* `joystick_axis_x1 3`\
`joystick_axis_y1 4`

    Maps device axes to Neverball stick 1 (right stick).

* `joystick_axis_x0_invert 0`\
`joystick_axis_y0_invert 0`\
`joystick_axis_x1_invert 0`\
`joystick_axis_y1_invert 0`

    Inverts a stick axis when set to `1`.

* `joystick_button_a 0`\
`joystick_button_b 1`\
`joystick_button_x 2`\
`joystick_button_y 3`\
`joystick_button_l1 4`\
`joystick_button_r1 5`\
`joystick_button_l2 -1`\
`joystick_button_r2 -1`\
`joystick_button_select 6`\
`joystick_button_start 7`

    Maps device buttons to Neverball buttons.
>>>>>>> 76584042e702b43b32d04403dbab61a7f8577fe9

## Camera Presets

There are multiple configurable camera  presets.  The  three  default  camera
behaviors are as follows:

<<<<<<< HEAD
**Chase camera** stays behind the ball by cueing off of the velocity of the ball. It is very responsive, but sometimes confusing.
=======
**Chase camera** stays behind the ball by cueing off of  the  velocity
of the ball. It is very responsive, but sometimes confusing.

**Lazy camera** chases a point a set distance from  the  ball.  It  is
seldom surprising, but at times it is not sufficiently responsive.
>>>>>>> 76584042e702b43b32d04403dbab61a7f8577fe9

**Manual camera** does not rotate except by player command.

**Lazy camera** / **Static Camera**:
* If you set `camera_N_speed` to `0`, this places as fixed camera position to keep tracking from the ball.
* If you set `camera_N_speed` to `1`, this chases a point a set distance from the ball. It is seldom surprising, but at times it is not sufficiently responsive.

## Level Progression

<<<<<<< HEAD
Levels are organized into in Campaign with Worlds in Home Edition and above.
=======
Levels are organized into level sets. There are two game modes or ways
of progressing  through  the  levels:  the  **Normal  mode**  and  the
**Challenge mode**.
>>>>>>> 76584042e702b43b32d04403dbab61a7f8577fe9

Levels are also organized into in level sets. There are two game modes or ways of progressing through the levels: the **Classic mode** and the **Challenge mode**.

<<<<<<< HEAD
## Campaign Mode
=======
In **Normal Mode**, select any unlocked level from a level set to play
it. Complete the level to unlock the next level in the sequence.
>>>>>>> 76584042e702b43b32d04403dbab61a7f8577fe9

⚠️ ***If you're developer, consider create campaign levels from the GitHub repository: [ersohnstyne/neverball-switchball-bundle-pack](https://github.com/ersohnstyne/neverball-switchball-bundle-pack) or [Neverball/neverball-switchball-bundle-pack](https://gitea.stynegame.de/Neverball/neverball-switchball-bundle-pack)***
* *An Gitea and GitHub actions is available on this repository. In the pull request page on the root repository, start the runner by creating the pull request. Refer [Entity design specifications](https://pennyball.stynegame.de/docs/internal/makeandplay/entitiesdesignspecifications), how to submit created campaign levels.*

<<<<<<< HEAD
Your goal is to get your ball to the end of the level and board the gyrocopter.
Once you have completed a level the next will be unlocked and so on.
Eventually, new worlds will be unlocked as well.

Select any unlocked level from the Campaign to play it.

## Classic Mode

Select any unlocked level from the level set to play it.
Complete the level to unlock the next level in sequence.

The next set in Pro edition and below is now unlocked, once the set is completed.

## Challenge Mode

⚠️ ***Levels cannot be restarted freely.***

ℹ️ ***NOTE:***
* *The collected coins and gems will be affected on Pro Edition and higher.*
* *There are WGCL's world set highscore, so make sure you have connected to the internet and signed in with your account afterwards.*

Your goal is to complete all of the levels in the level set in one sitting. You always start from the first level and have limited number of balls. The game ends once the balls run out and the wallet is insufficent. In addition, Google Wallet API is sent from In-Game Purchases to it's developers by the payer (available on selected Pro edition and above).

A set score is recorded upon completion.
=======
In **Challenge Mode**, your goal is to complete all of the  levels  in
the level set in one sitting. You always start from  the  first  level
and have a limited number of balls. The game ends once the  balls  run
out or all the levels have been completed.
>>>>>>> 76584042e702b43b32d04403dbab61a7f8577fe9

Collect coins to earn extra balls. A ball is awarded for 100 coins.

## Hardcore Mode

⚠️ ***Levels cannot be restarted freely.***

<<<<<<< HEAD
ℹ️ ***The world set highscore in this mode are also same way in Challenge Mode.***
=======
A set may contain a number of bonus levels. Bonus levels are  unlocked
by playing **Challenge Mode** and completing the levels that  lead  up
to the bonus level. The bonus level itself is skipped  (not  playable)
in **Challenge Mode**. After  unlocking  a  bonus  level,  it  becomes
playable in **Normal Mode**.
>>>>>>> 76584042e702b43b32d04403dbab61a7f8577fe9

Your goal is to complete all of the levels with only one ball. All checkpoints were removed and the game cannot be saved.

<<<<<<< HEAD
## Bonus Levels

A set may contain a number of bonus levels:

* **OPTION 1:** Bonus levels are unlocked by playing **Challenge mode** and completing all of the levels leading up to each bonus level. After unlocking a bonus level, it becomes only playable in **Classic Mode**.
* **OPTION 2:** If you're using Home edition and above, buy the Bonus pack in the shop, but only all bonus levels will unlock instantly.

A set may also contain a number of master levels. After it's unlocked, the player must playing the level with Challenge mode.

## Checkpoints

Checkpoint is similar like an teleporters. You will save the spawnpoint, when you reach it. If anything bad happens, you will start over from here.

## Special Powers

⚠️ ***IMPORTANT:***
* **This special powers is available on selected Pro edition and above.**
* **Powerups must be bought from In-Game Shop or WGCL's game shop prior starting Challenge Mode.**

Special powers needs help to improve the level but it gives a limited number of amounts. There are three special powers:

| Name       |                                 |
| ---------- | ------------------------------- |
| Earninator | Earn x2 coins for each level    |
| Floatifier | Reduces gravity by 50%          |
| Speedifier | Increases tilt and reduces drag |

If you want to buy more special powers, go to *Main Menu* -> *Shop*

### Addons

⚠️ ***IMPORTANT:***
* **Do not place the addon in the `Downloads` folder.**
* **If you're using Pennyball, this must be redirected from `Downloads` to `DLC`.**
=======
## Addons
>>>>>>> 76584042e702b43b32d04403dbab61a7f8577fe9

Use the in-game addon screen to browse,  download  and  manage  addons
created by the Neverball community. These addons are  downloaded  into
the `Downloads` folder within the user folder.

Sometimes Neverball addons are distributed as `.zip` files.  A  zipped
addon can be installed by placing it in  the  user  folder.  Neverball
will see the addon after a restart.

### Screenshots

Screenshots taken in-game with the `F12` key are stored in PNG format in the user folder under `Screenshots`.

<<<<<<< HEAD
In Steam, it is stored only in game data directory.
=======
Screenshots taken in-game with the `F12` key are stored in PNG  format
in the user folder under `Screenshots`.
>>>>>>> 76584042e702b43b32d04403dbab61a7f8577fe9

### Ranks

⚠️ ***This feature is under development.***

ℹ️ ***In-game-ranks is available on selected Home edition and above.***

In the Tradition of **Space Agency** and **SA2138**, the rank system tracks the player's progress through Campaign mode.

| Rank name        | Requires                                  | Description                                                                                                                                                                                           |
| ---------------- | ----------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Airline Cadet    | Complete Sky Level 3 to earn your wings   | This is the rank held by all trainee campaigns. Once you have completed the first three levels, you will be given your wings and awarded one of the following ranks...                                |
| Bronze Commander | Achieve all silver medals or better       | This is the lowest post-training rank. You have achieved mostly Bronze awards in your missions. You must try harder!                                                                                  |
| Silver Commander | Achieve more gold medals                  | You will be given this rank when you have achieved mostly Silver awards                                                                                                                               |
| Gold Commander   | Achieve all gold medals                   | You will be given this rank when you have achieved mostly Gold awards                                                                                                                                 |
| Elite Commander  | Be best of best!                          | Elite Commander is awarded to those extraordinary campaigns who achieve Gold in every levels they attempt. You must have flown at least 12 levels before you will be considered for the Elite status. |

### High scores

⚠️ ***Only first attempt per levels to submit the world best time in Challenge Mode.***

The top three fastest time through each level, the top three coin scores and the top three fastest unlock scores for each level are stored in the `Scores` folder within user folder.

The top three fastest time and most coins scores for campaign and each level set are also stored. To achieve a campaign score, the player must play through all levels of campaign in **Hardcore mode**.

The top three fastest time and most coins scores for each level set are also stored. To achieve a set score, the player must play through all levels of a set in **Challenge mode**.

The world's fastest time and most coins for each level set are also stored on the WGCL (Pennyball + Neverball Game Core Launcher). To achieve a world set score, the player must have an internet connection and play through all levels of a set in **Challenge mode**.

The total campaign or set time will from checkpoint level time after respawn substracted.

The total set time will include time spent during both successful and unsuccessful level plays, thus time-outs and fall-outs count against the total time.

### Replays

⚠️ ***Some replay status limits is locked down between 16:00 - 6:00 Morning (4:00 PM - 6:00 AM Morning).***

Click *Save Replay* on the level end screen to save a replay  of  your
run. Your most recent run is automatically  saved  to  a  replay  file
named `Last`. Saving a replay renames the `Last` replay to your chosen
name.

Replay files are stored in the `Replays` folder within the user folder. They may be copied freely. To view a downloaded replay, simply open it with the Neverball. You may also place it in the `Replays` folder and it will appear in the in-game *Replay* screen.

Exceeded level status above the limits, which unsuccessful level plays, will also permanently deleted! In addition, [Pennyball Discord Hamburg Estates](https://discord.gg/qnJR263Hm2) scans a lots of replays and deleted it from the server, which has an Discord community server rule.

See **[Sending Incidents](https://pennyball.stynegame.de/docs/internal/gameplay/sendingincidents)** in WGCL's website, how to share and use the replays.

<<<<<<< HEAD
### In-Game Shop
=======
Game settings are stored in the file `neverballrc` in the user folder.
This file is created when the game exits.  It  consists  of  key-value
pairs. Some  of  these  values  are  configurable  using  the  in-game
*Options* screen. Other  meaningful  keys  and  their  default  values
follow.
>>>>>>> 76584042e702b43b32d04403dbab61a7f8577fe9

ℹ️ ***In-game-shop is available on selected Home edition and above.***

<<<<<<< HEAD
Coins are the currency with which you buy everything that is sold in the Shop. They can NOT be acquired with real money in any way, they are the games functioning in game currency like gold, coins etc. found in other games.
=======
    These keys determine the effective display resolution. If for  any
    reason the resolution you're looking for isn't  available  in  the
    in-game *Options*, you can modify these values instead.

    The game will listen for window resize  events  and  update  these
    values to match.

    These keys correspond to *Resolution* in the *Options* screen.
>>>>>>> 76584042e702b43b32d04403dbab61a7f8577fe9

New balls can be purchased for 15 gems in Challenge mode, not Hardcore. To earn the gems for free, you must complete the Challenge mode in the Level Set.

If you want to buy more balls before playing Challenge mode, go to Shop.

<<<<<<< HEAD
# Configuration

ℹ️ ***The game will parse the configuration text file. If it's not listed in the settings file, then the game system config will be reset by default.***

Game settings are stored in the file `neverballrc` in the user data directory. This file is created when it changes from in-game settings or the game exits. It consists of key-value pairs. Some of these values are configurable using the in-game *Options* screen. Other meaningful keys and their default values follow.

## Gameplay Settings

```
advanced_gameplay_autoretry 1
=======
    This key corresponds to *Fullscreen* in the *Options* screen.

* `display 0`

    Selects on which display/monitor the game window is placed.

    The game will listen for display change  events  and  update  this
    value to match.

    This key corresponds to *Display* in the *Options* screen.

* `camera_N_speed`\
`camera_N_torque`\
`camera_N_free_rotate`\
`camera_N_velocity_xz`\
`camera_N_rotate_max`

    These options configure physics and behavior parameters per camera
    slot N (for camera 1, 2, or 3):

    * `camera_N_speed`

        Controls how quickly the camera automatically rotates to align
        behind the direction the ball is moving (-1 disables auto-chase
        for manual rotation, 0 sets lazy tracking, 250 is standard).

    * `camera_N_torque`

        Determines how aggressively the camera follows velocity changes.
        Set to 1 for classic torque where higher ball speeds pull the
        camera faster for hyper-responsive tracking, or 0 for uniform
        tracking speed regardless of ball velocity.

    * `camera_N_free_rotate`

        Controls automatic tracking during manual rotation. Set to 1 to
        allow free manual rotation (pausing auto-chasing while turning
        using keys or mouse buttons), or 0 to keep auto-chase pulling
        continuously while rotating.

    * `camera_N_velocity_xz`

        Controls whether camera tracking flattens the velocity vector.
        Set to 1 to track velocity strictly on the horizontal XZ ground plane
        (setting vy = 0), or 0 to track full 3D velocity vectors (allowing
        vertical jumps and falls to tilt the camera along 1.4.0 classic flight paths).

    * `camera_N_rotate_max`

        Controls how fast manual camera rotation speeds up when rolling
        at high speeds. Set to 150 (the default) so rotation speeds up
        smoothly when the ball moves fast, or 100 to keep manual rotation
        at a steady, fixed speed regardless of how fast the ball rolls.

    **Historical camera presets**

    To configure any camera slot (e.g., camera 1) for 1.4 Classic:
    ```
    camera_1_speed       250
    camera_1_torque      1
    camera_1_free_rotate 0
    camera_1_velocity_xz 0
    camera_1_rotate_max  100
    ```

    To configure any camera slot (e.g., camera 1) for 1.6 Classic:

    ```
    camera_1_speed       250
    camera_1_torque      0
    camera_1_free_rotate 1
    camera_1_velocity_xz 1
    camera_1_rotate_max  100
    ```

* `view_fov 50`\
`view_dp  75`\
`view_dc  25`\
`view_dz  200`

    These keys  define the view of the ball.  They give  the field
    of view in degrees,  the height of the view point,  the height
    of the view center,  and the horizontal distance from the ball
    in centimeters, respectively.  (The ball is  50 centimeters in
    diameter in most levels.)

    The default values  for these keys changed with version 1.2.6.
    Some players may be interested in using the  old values.  They
    were as follows:

    ```
    view_fov 40
    view_dp  400
    view_dc  0
    view_dz  600
    ```

* `rotate_fast 300`\
`rotate_slow 150`

    These keys control the rate of camera rotation.  Roughly, they
    give  the rate  of lateral  camera motion  in  centimeters per
    seconds,  so the  actual rotation  rate depends  upon view_dz,
    above.  The fast rate is used when the Shift key is held down.

* `touch_rotate 16`

    (Touchscreen only)  Defines the fraction of the screen that you
    need to swipe across to reach rotate_slow rotation speed. E.g.,
    a value of 16 means 1/16  of  screen.  You can swipe farther to
    reach the rotate_fast rotation speed.

* `ball_file ball/basic-ball/basic-ball`

    This key determines the model used for the ball.

* `replay_name %s-%l`

    This  key specifies  the  format of  the  default replay  name
    generated when saving replays.

    The value  of `replay_name`  can include regular  characters and
    special  character sequences  which act  as place-holders  for
    certain "dynamic" text.  These sequences are recognised:

    Var | Value
    ----|------
    `%s`  | current set identifier (such as "easy" or "mym")
    `%l`  | current level identifier (such as "03" or "IV")
    `%%`  | single percentage sign

    Any other sequence starting with `%` is ignored.

    The resulting  replay name is  also suffixed by  an underscore
    and  a unique  2-digit number  to avoid  name collisions  with
    existing replays.

* `stats 0`

    This  key enables  print-out (to  standard output)  of running
    statistics of  the current  frame time  and frames-per-second,
    averaged over one second.  Most people won't need this.

* `screenshot 0`

    This key  holds the current  screenshot index.  The  number is
    incremented every time a  new screenshot is taken (by pressing
    F12) and it is appended to the image file name.

* `stereo 0`

    This key  enables quad-buffered stereo viewing  for those with
    the hardware to support it.  `1` is on, `0` is off.

* `vsync 1`

    This key controls vertical blanking synchronization.  `1`  is  on,
    `0` is off.

* `multisample 0`

    This key enables multisample full-screen antialiasing.  Values
    can be 2,  4, 8, etc., and can be  overspecified; in such case
    the game  will search for  the highest level  of multisampling
    supported by  your hardware.  (The best  value eventually gets
    written to the config file.)

    This key corresponds to *Antialiasing* in the *Options* screen.

* `mipmap 1`\
`aniso  8`

    These  keys  control  mipmapping  and  anisotropic  filtering,
    respectively.

    With mipmapping, smaller versions of  each texture are kept in
    video  memory, and  are referenced  when a  texture is  viewed
    from  a distance.   This  improves video  cache coherence  and
    eliminates texture  "swimming" on detailed textures  when seen
    from afar.  To disable mipmapping, set mipmap to `0`.

    Related to mipmapping is anisotropic filtering.  "Anisotropic"
    basically means "not the same from all directions".  It refers
    to  cases where  a texture  might need  to be  compressed more
    vertically than  horizontally.  For  example, if a  texture is
    applied  to a  flat surface  and seen  from far  away then  it
    appears  much wider  than high.   Anisotropic filtering  takes
    care of this.  Its level is expressed as a small power of two.
    To disable  it, set  aniso to 0.  If  you have  weak hardware,
    this feature won't do anything.

## Wiimote Support

Neverball has not one, but two ways to enable  Wiimote  support.  Pick
your poison!

### `make ENABLE_TILT=wii`

> [!WARNING]
> This section  documents  the  original  Neverball  Wii  tilt  driver
> written by @rlk (in 2008). It is unlikely  that  it  works  and  you
> should try `ENABLE_TILT=wiiuse` instead.

To build this, you likely need these:

Lib        | URL
-----------|----
BlueZ      | https://www.bluez.org
libwiimote | https://libwiimote.sourceforge.net


To use it, first make sure you've set up all the Bluetooth mumbo-jumbo
in your kernel  and what-not.  Once this is done,  you'll need to find
out your Wiimote's address like this:

    $ hcitool scan
    Scanning ...
            00:1B:7A:3E:45:7F       Nintendo RVL-CNT-01

This  hexadecimal   string  must  go   in  the  neverballrc   file  as
`wiimote_addr 00:1B:7A:3E:45:7F` so that the game knows that there's a
Wiimote to be used.

Now, when  you start the game  everything will proceed normally  but a
background thread  will place your Bluetooth  device into discoverable
mode.  You've got about  15 seconds to press 1 and  2 on your wiimote.
The Wiimote's LEDs will flash, and once the game makes friends with it
the Player 1 LED will be lit.  If you don't activate your Wiimote then
the  game  will  behave  normally and  the  Bluetooth  discovery  will
eventually time out.

From  there,  the  Wiimote  digital  pad works  like  a  joystick  for
navigating menus.  A and  B buttons are the A and  B buttons.  Home is
Pause.  Plus and  Minus are camera rotation controls.   Also, the tilt
sensor controls the floor.

The  Wiimote tilt  sensor is  a  surprisingly noisy  device, so  heavy
filtering is applied to the input.   For this reason, the controls may
feel sluggish.  This might improve with  an IR sensor bar, but has not
been tested.

Here are the `neverballrc` options recognized by this tilt driver:

* `wiimote_addr`

    This key  specifies the address  of your Nintendo  Wii Remote.

### `make ENABLE_TILT=wiiuse`

> [!NOTE]
> This tilt driver was contributed by @nicolaschaufette in  2020  (see
> https://github.com/Neverball/neverball/pull/201), so it likely works
> better than `ENABLE_TILT=wii`.

You'll likely need this to compile the driver:

Lib | URL
----|----
wiiuse | https://github.com/wiiuse/wiiuse

Here are the `neverballrc` options recognized by this tilt driver:

* `wiimote_pitch_sensitivity 100`\
`wiimote_roll_sensitivity 100`

    Set to higher than `100` to increase sensitivity, and lower than `100` to
    decrease it.

* `wiimote_invert_pitch 0`\
`wiimote_invert_roll 0`

    Invert an axis.

* `wiimote_smooth_alpha 50`

    A smoothing factor passed to the Wiiuse library to reduce jitter.

* `wiimote_hold_sideways 0`

    Set this to `1` to remap controls for a sideways orientation.

## Hillcrest Labs Loop Support

> [!WARNING]
> This driver was contributed around 2010 by rotajota. It appears that the Loop
> Pointer device was discontinued around 2019. Nobody knows if anything said
> here still applies.

To build:

```shell
make ENABLE_TILT=loop
>>>>>>> 76584042e702b43b32d04403dbab61a7f8577fe9
```

Restarts level upon death automatically. May cause thrown errors, if no more balls left in challenge mode.

This key corresponds to *Auto-Retry* in the *Options* -> *Gameplay* screen.

```
advanced_gameplay_fasterreset 1
```

Restarts in 0.5s instead of 2.0s upon death. Available only, if Auto-Retry is enabled.

This key corresponds to *Faster Reset* in the *Options* -> *Gameplay* screen.

```
advanced_gameplay_drop_speeding 1
```

This key shows alert when trying to drop too far while inside or above except below the map with owned game "Switchball" installed (Windows 11 Exclusive).

This key corresponds to *Drop Speeding Alert* in the *Options* -> *Gameplay* screen.

## Online Services Settings

```
dedicated_ipaddress play.neverball.org
dedicated_ipport    5000
```

This key specifies the IPv4/IPv6 address or host and port of your dedicated server. For more information, see the section on using dedicated server with Neverball.

## Account Settings

```
ball_file ball/basic-ball/basic-ball
```

This key determines the model used for the ball. Changing the player name will your model automatically replaced.

```
replay_name %s-%l-%r
```

⚠️ ***The resulting replay name is also suffixed by an underscore and a unique date format to avoid name collisions with existing replays.***

This key specifies the format of the default replay name generated when saving replays.

The value of replay_name can include regular characters and special character sequences which act as place-holders for certain "dynamic" text. These sequences are recognised:

| Format |                                                  |
| ------ | ------------------------------------------------ |
| %s     | current set identifier (such as "easy" or "mym") |
| %l     | current level identifier (such as "03" or "IV")  |
| %r     | current level status (such as "xf" or "xt")      |
| %%     | single percentage sign                           |

Any other sequence starting with % is ignored.

```
screenshot 0
```

This key holds the current screenshot index. The number is incremented every time a new screenshot is taken (by pressing F12) and it is appended to the image file name. In Steam you cannot set this value.

## Display Settings

```
width  1200
height 900
```

⚠️ ***This option from in-game *Options* is not available with resizable window.***

ℹ️ ***The game will listen for window resize events and update these values to match.***

These keys determine the effective display resolution. If for any reason the resolution you're looking for isn't available in the in-game *Options*, you can modify these values instead.

```
fullscreen 0
```

Set to `1` to start the game as fullscreen.

This key corresponds to *Fullscreen* in the *Options* -> *Graphics* screen.

```
display 0
```

ℹ️ ***The game will listen for display change events and update these values to match.***

Selects on which display the game window is placed.

This key corresponds to *Fullscreen* in the *Options* -> *Graphics* screen.

## Control Settings

### Tilting Floor

```
tilting_floor 1
```

This key controls neither tilt the floor nor move the ball. If you're using Campaign, you cannot enable this option.

This key corresponds to *Tilting floor* in the *Options* -> *Controls* screen.

### Camera settings

```
camera_N_speed
camera_N_torque
camera_N_free_rotate
camera_N_velocity_xz
camera_N_rotate_max
```

⚠️ ***This camera physics and behaviour was used with hardcoded version for Auto-Camera. If this does not match while using automatic mode, it will be reseted by default.***

These options configure physics and behavior parameters per camera slot N (for camera 1, 2, or 3):

* ```camera_N_speed```

    Controls how quickly the camera automatically rotates to align behind the direction the ball is moving (-1 disables auto-chase for manual rotation, 0 sets lazy tracking, 250 is standard).

* ```camera_N_torque```

    Determines how aggressively the camera follows velocity changes. Set to 1 for classic torque where higher ball speeds pull the camera faster for hyper-responsive tracking, or 0 for uniform tracking speed regardless of ball velocity.

* ```camera_N_free_rotate```

    Controls automatic tracking during manual rotation. Set to 1 to allow free manual rotation (pausing auto-chasing while turning using keys or mouse buttons), or 0 to keep auto-chase pulling continuously while rotating.

* ```camera_N_velocity_xz```

    Controls whether camera tracking flattens the velocity vector. Set to 1 to track velocity strictly on the horizontal XZ ground plane (setting vy = 0), or 0 to track full 3D velocity vectors (allowing vertical jumps and falls to tilt the camera along 1.4.0 classic flight paths).

* ```camera_N_rotate_max```

    Controls how fast manual camera rotation speeds up when rolling at high speeds. Set to 150 (the default) so rotation speeds up smoothly when the ball moves fast, or 100 to keep manual rotation at a steady, fixed speed regardless of how fast the ball rolls.

***Historical Camera Presets:***

To configure any camera slot (e.g., camera 1) for 1.4 Classic:

```
camera_1_speed       = 250
camera_1_torque      = 1
camera_1_free_rotate = 0
camera_1_velocity_xz = 0
camera_1_rotate_max  = 100
```

To configure any camera slot (e.g., camera 1) for 1.5 Classic:

```
camera_1_speed       = 250
camera_1_torque      = 0
camera_1_free_rotate = 1
camera_1_velocity_xz = 1
camera_1_rotate_max  = 150
```

To configure any camera slot (e.g., camera 1) for 1.6 Classic:

```
camera_1_speed       = 250
camera_1_torque      = 0
camera_1_free_rotate = 1
camera_1_velocity_xz = 1
camera_1_rotate_max  = 100
```

This key corresponds to *Camera Preset* in the *Options* -> *Gameplay* screen.

```
rotate_fast 300
rotate_slow 150
```

These keys control the rate of camera rotation. Roughly, they give the rate of lateral camera motion in centimeters per seconds, so the actual rotation rate depends upon view_dz, above. The fast rate is used when the Shift key is held down.

```
touch_rotate 16
```

⚠️ ***This control settings is only for touchscreen***

Defines the fraction of the screen that you need to swipe across to reach rotate_slow rotation speed. E.g., a value of 16 means 1/16 of screen. You can swipe farther to reach the rotate_fast rotation speed.

### Invert camera rotation rate

```
camera_rotate_mode 1
```

This key changes camera rotation mode. There are as follows:

| Value |                                                                                                                                                       |
| ----- | ----------------------------------------------------------------------------------------------------------------------------------------------------- |
| `0`   | When "Inverted" is set, select this option will switch the camera rotation rate exactly. Useful when playing this level using Switchball HD controls. |
| `1`   | Flip camera rotation (default).                                                                                                                       |

This key corresponds to *Camera Rotation* in the *Options* -> *Controls* screen.

### Restart Level

```
key_restart r
```

This key defines a keyboard mapping for a mid-game restart of the current level. Handy when trying to record a new high-score, this function isn't available in challenge mode.

### Cycle highscore tabs

```
key_score_next tab
```

This key defines a keyboard mapping for cycling through Most Coins / Best Times / Fast Unlock score tabs in the high-score board.

## Camera settings

### Camera position settings

```
view_fov 50
view_dp  75
view_dc  25
view_dz  200
```

⚠️ ***Height, center and horizontal distance was removed after 2.2 and is superceded with Zoom cameras using Switchball Classic, XBLA and HD.***

The default values for these keys changed with version 1.2.6. Some players may be interested in using the old values. They were as follows:

```
view_fov 40
view_dp  400
view_dc  0
view_dz  600
```

These keys define the view of the ball. They give the field of view in degrees, the height of the view point, the height of the view center, and the horizontal distance from the ball in centimeters, respectively. (The ball is 50 centimeters in diameter in most levels.)

## UI Settings

```
screen_animation 1
```

This key enables the menu screen animations.

This key corresponds to *Screen Animations / UI Transitions* in the *Options* -> *Graphics* screen.

## Performance Settings

```
motionblur 1
```

⚠️ ***This option is not available with more than +90 FPS.***

This key enables an on-screen motion blur, when camera or model object is moving.

This key corresponds to *Motion blur* in the *Options* -> *Graphics* -> *Advanced* screen.

```
stats 0
```

This key enables print-out (to standard output) of running statistics of the current frame time and frames-per-second, averaged over one second. In Steam version or version 1.7+, you cannot enable this option.

```
stereo 0
```

This key enables quad-buffered stereo viewing for those with the hardware to support it. `1` is on, `0` is off.

```
smooth_fix 1
```

This key optimizes the game, that can reduce lag. Disable it if game speed becomes inconsistent.

This key corresponds to *Smooth fix* in the *Options* -> *Graphics* -> *Advanced* screen.

```
force_smooth_fix 0
```

Smooth fix is normally disabled, if a level is lagging, this forces smooth fix to remain enabled. Toggle to test if the performance is better with smooth fix always enabled.

This key corresponds to *Force Smooth fix* in the *Options* -> *Graphics* -> *Advanced* screen.

```
vsync 1
```

This key controls vertical blanking synchronization. `1` is on (and is the default), `0` is off.

This key corresponds to *V-Sync* in the *Options* -> *Graphics* -> *Advanced* screen.

```
multisample 0
```

This key enables multisample full-screen antialiasing. Values can be `2`, `4`, `8`, etc., and can be overspecified; in such case the game will search for the highest level of multisampling supported by your hardware. (The best value eventually gets written to the config file.)

This key corresponds to *Antialiasing* in the *Options* -> *Graphics* -> *Advanced* screen.

```
mipmap 1
aniso  0
```

These keys control mipmapping and anisotropic filtering, respectively.

With mipmapping, smaller versions of each texture are kept in video memory, and are referenced when a texture is viewed from a distance. This improves video cache coherence and eliminates texture "swimming" on detailed textures when seen from afar.

- *To disable mipmapping, set mipmap to `0`.*

Related to mipmapping is anisotropic filtering. "Anisotropic" basically means "not the same from all directions". It refers to cases where a texture might need to be compressed more vertically than horizontally. For example, if a texture is applied to a flat surface and seen from far away then it appears much wider than high. Anisotropic filtering takes care of this. Its level is expressed as a small power of two.

- *To disable anisotropic, set aniso to `0`. If you have weak hardware, this feature won't do anything.*

This key corresponds to *Mipmap* and *Anisotropic* in the *Options* -> *Graphics* -> *Advanced* screen.

## Performance Settings (Linked installed game)

```
advanced_performance_env_tilt 1
```

This key tilts the scene environment when trying to tilt the floor in any direction with owned game "Super Waifu Ball" installed (Windows 10 and later only).

```
advanced_performance_env_tilt_warning 1
```

This key shows the alert when trying to tilt scene environment from tilting the floor in any direction with owned game "Super Waifu Ball" installed (Windows 10 and later only).

🌐 *Web: https://neverball.org/*
