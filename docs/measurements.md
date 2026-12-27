# Measurements

All numbers are from version 1.0.0 on 27 December 2026, with the options switched off and on in turns in the same battle.

## Hardware and conditions

- Nvidia RTX 2070 SUPER, AMD Ryzen 9 5950X, Linux with Proton Experimental.
- 2560x1440, a virtual screen with 60 refreshes per second and vsync on. The graphics settings stayed the same in all runs.
- Each number is the middle one of three or four windows of 6 seconds. The first 4 seconds after a switch do not count.
- The PC did other work at the same time. The load average was 78 to 120 on 32 threads, and other programs used 9 to 27 % of
  the graphics card. So the numbers compare the options. They do not show how fast the game can be.

## Pictures per second

| Scene                                  | Off  | On   | Windows, off   | Windows, on         |
|----------------------------------------|------|------|----------------|---------------------|
| Tunisia 1943, the map view             | 30.0 | 47.9 | 30.0 30.0 30.0 | 44.1 47.9 55.6      |
| Tunisia 1943, a tank that fires, smoke | 29.0 | 36.3 | 29.0 29.8 20.0 | 36.8 34.6 38.4 35.8 |
| Tunisia 1943, a battle with 209 men    | 28.1 | 30.5 | 28.1 26.8 29.9 | 34.7 31.6 28.2 29.4 |
| Mius-Front, tanks in a field           | 22.5 | 24.2 | 19.8 22.5 22.8 | 24.2 21.1 25.1      |

In the map view the clock of the battle stood. With 209 men and in Mius-Front, the loaded processor was the limit in both
cases.

The slowest 1 % of the pictures:

| Scene                                  | Off      | On       |
|----------------------------------------|----------|----------|
| Tunisia 1943, the map view             | 25.6 FPS | 26.9 FPS |
| Tunisia 1943, a tank that fires, smoke | 18.1 FPS | 21.3 FPS |
| Tunisia 1943, a battle with 209 men    | 18.0 FPS | 18.4 FPS |
| Mius-Front, tanks in a field           | 16.7 FPS | 17.6 FPS |

## Steady work for the sky

This part alone, with the free frame rate on in both cases, in the battle with 209 men:

| Time of the graphics card for one picture | Off     | On      | Windows, off   | Windows, on    |
|-------------------------------------------|---------|---------|----------------|----------------|
| Median                                    | 20.9 ms | 18.6 ms | 20.9 20.6 21.3 | 18.6 18.0 19.7 |
| 10 % of the pictures are faster than      | 17.6 ms | 16.1 ms | 17.6 17.2 18.3 | 16.1 15.4 16.1 |

With both options, the graphics card in Mius-Front needs 21.9 ms for a picture instead of 24.9 ms (median of three windows).

The map view draws no sky, so this part changes nothing there.

The game draws the tables of its sky again for each picture. The mod draws a table when one of its inputs changes, and
otherwise in some pictures only:

| Table                        | Drawn in one of | A change that draws it at once                              |
|------------------------------|-----------------|-------------------------------------------------------------|
| Light in the air, two tables | 64 pictures     | Any change                                                  |
| Light on the clouds          | 8 pictures      | Light or weather by 1 %, the camera by 10 m                 |
| Light of the sky             | 4 pictures      | The same                                                    |
| High clouds                  | 4 pictures      | The same                                                    |
| Parts of the low clouds      | 2 pictures      | The same, then all parts are drawn until the clouds are new |

The picture stays almost the same. In a paused battle, two pictures with this part off and on differ by 0.009 % of the full
brightness (mean of four pairs). Two pictures with the same setting differ by 0.005 %. The low clouds move in steps that take
twice as many pictures.

## Free frame rate

The game holds each picture for a whole number of refreshes of the screen, and changes that number slowly. On a screen with
60 refreshes, a picture that takes 17 ms stays for 33 ms: 30 pictures per second. The game's own option `frame_pacing`
can switch this off, and the mod sets the same mode. Vsync stays on, so the picture does not tear.

The time between two pictures is then less even. In the map view the spread (standard deviation) grows from 2.1 ms to 5.9 ms.

## Not measured

- Version 1.0.0 at another resolution or at more than 60 refreshes per second.
- Windows, AMD and Intel graphics cards, a real screen, a screen with a variable refresh rate.
- A PC that does nothing else.

## Steel Armor: Blaze of War

The mod does not support it. Its older engine has another renderer (Direct3D 9) without the code that holds pictures: it only
waits when the graphics card is two pictures behind.
