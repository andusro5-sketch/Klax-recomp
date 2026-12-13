# Controls

| | Controller | Keyboard |
|---|---|---|
| Move the paddle | D-pad, left stick | A / D, Left / Right |
| Flip the tile back up the belt (joystick up) | Y / Triangle, B / Circle, and up on the D-pad or stick | W, Up, Shift |
| Hurry the tiles along (joystick down) | down on the D-pad or stick | S, Down |
| Drop a tile (fire) | A / Cross, X / Square | Space, Ctrl |
| Start, choose a wave, go on | A / Cross | Enter, Space |
| The game's own pause | Back / Select | P |
| The port's pause menu | Start | Esc |
| Fullscreen | | F11, Alt+Enter |
| SID 6581 / 8580 | | F10 |
| Problem report (saves the machine state) | | F12 |

The same control works on every screen: on the title, fire starts; on the wave choice, left and right move the hand
and fire picks the wave; when you enter your initials for the top scores, left and right change the letter and fire
takes it.

On a C64, Klax is played with the keyboard (Z, X, P, L and Space) or, after F1, with a joystick, and its pause is Q
(W to go on). The port answers all of these from your controller or keyboard, so you never need F1, and the pause
button sends Q or W as needed.

All bindings are in `klax.ini`: `[keyboard]` takes SDL key names, `[controller]` takes SDL button names
(`a b x y back start leftshoulder rightshoulder dpup dpdown dpleft dpright lt rt`, and also `Cross Circle Square
Triangle LB RB LT RT`). Several per action, separated by commas.
