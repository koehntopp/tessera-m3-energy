# M3 energy

The house's energy at a glance on a Tessera screen, in the Material 3 look of the other M3 tiles. One row of three:

- **Solar panels**: what they make now, in kW.
- **Battery**: what it holds now, in kWh, and its state of charge in %.
- **House**: what it uses now, in kW.

Each sits in a round well in its own colour: amber for the sun, green for the battery, blue for the house. On a wide
tile the numbers stand beside the icons, on a narrow one under them.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **Energy** tile from the library's Plugins group. It takes 1x1 up to 4x2; 2x1 or wider reads best.
3. In the inspector, choose **Solar power**, **Battery energy**, **Battery level** and **House usage**. Leave out any
   you do not have: its well shows a dash.

## Good to know

- Power sensors may report W or kW, the battery's energy Wh or kWh: the tile reads the unit and shows kW and kWh.
- A sensor that is unavailable shows a dash.
