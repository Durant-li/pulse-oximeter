# Hardware Layout Sources

The `diylc` directory contains editable DIY Layout Creator stripboard designs:

| File | Purpose |
|---|---|
| `analog-board-rev1.diy` | First preserved analog/LED board layout |
| `analog-board-rev2.diy` | Second layout revision |
| `analog-board-rev3.diy` | Third layout revision |
| `rs485-board.diy` | RS-485 interface board layout |

The three analog revisions include stripboards, trace cuts, hookup wires,
resistors, capacitors, transistor/MOSFET footprints, diode and IC footprints.
The RS-485 layout includes the transceiver footprint, termination/bias-related
passives, bypass capacitors, copper traces, cuts, and hookup wires.

These files record placement and wiring intent. They are not manufacturing
Gerbers and do not replace a checked schematic or bill of materials. Personal
author fields were replaced with `team-contributor` in the publishable copies;
treat them as team-project artifacts unless ownership is confirmed separately.
