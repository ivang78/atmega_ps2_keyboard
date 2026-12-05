# ATmega328 PS/2 Keyboard

Open `ps2_keyboard/ps2_keyboard.ino` in the Arduino IDE, select Arduino Nano and the appropriate ATmega328P processor variant, and install the `ps2dev` library from the specified project. The sketch uses scan code set 2 from `ps2-scancodes.html`.

# The default keyboard layout is as follows:
- The first row and column of the table show the Arduino board's digital pin numbers:

```
    | D8     | D9    | D10 | D11 | D12 | D13 | D14 | D15 | D16   | D17  | D18        | D19       | 
 D7 | ESC    | 1     | 2   | 3   | 4   | 5   | 6   | 7   | 8     | 9       | 0       | BKSP      |
 D6 | L SHFT | Q     | W   | E   | R   | T   | Y   | U   | I     | O       | P       | ENTER     |
 D5 | L CTRL | A     | S   | D   | F   | G   | H   | J   | K     | L       | U ARROW | L ALT     |   
 D4 | FN     | Z     | X   | C   | V   | B   | N   | M   | SPACE | L ARROW | D ARROW | R ARROW   |
```
 
# Holding FN changes the layout to the following:

```
    | D8     | D9    | D10 | D11 | D12 | D13 | D14 | D15 | D16   | D17     | D18     | D19       | 
 D7 | TAB    | F1    | F2  | F3  | F4  | F5  | F6  | F7  | F8    | F9      | F10     | DELETE    |
 D6 | R SHFT | F11   | F12 |     |     |     |     |     |       | [       | ]       | ENTER     |
 D5 | R CTRL |       |     |     |     |     |     |     | ;     | :       | \       | R ALT     |
 D4 | FN     | APPS  |     |     |     | ,   | .   | /   | SPACE | PRTSC   | HOME    | END       |
```

## Connections

![Schematic_PS-2-Atmega328-keyboard.png](img/Schematic_PS-2-Atmega328-keyboard.png?raw=true)

- Matrix rows, in order: D7, D6, D5, D4.
- Columns, in order: D8–D13, A0–A5 (D14–D19).
- PS/2 Clock: D3; PS/2 Data: D2; the Nano and PS/2 connection must share a 5 V supply and ground.

The rows are configured as outputs: during scanning, the active row is low and the others are high. The columns use internal pull-ups to 5 V. Each key requires a separate diode oriented from the column to the row (cathode toward the row): without diodes, simultaneous key presses can short row outputs at different levels and cause ghosting.

FN selects the layer when each key is pressed; the original scan code is retained until the key is released, even if the state of FN changes. Debouncing takes 5 ms. Empty cells and FN itself do not produce scan codes. The `:` key sends left Shift and `;`, which produces a colon with the US keyboard layout in the operating system; characters depend on the computer's keyboard layout. When `;` and `:` are held simultaneously, both physical keys correspond to the same PS/2 key, so this combination is not supported.
