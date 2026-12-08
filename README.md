# Recycling Sorter

A Raspberry Pi ball sorter built for BCIT ELEX 4618. A camera looks at each ball on the track, OpenCV classifies it by colour (orange, green, yellow or blue) using HSV thresholds, and a servo gate drops it into the matching bin. Counts per colour are shown on a cvui control panel.

The finished system sorts at a throughput of about **1 marble per second**.

## Demo

<p align="center">
  <a href="docs/media/marble-sorter-demo.mp4">
    <img src="docs/images/demo-video-thumbnail.jpg" alt="Marble sorter demo video: click to play" width="320">
  </a>
  <br>
  <em>Click to watch the sorter in action (30 s)</em>
</p>

## Features

- **Automatic mode**: detects and sorts each ball by colour.
- **Manual mode**: a physical button per colour (with an LED) sorts the current ball into a chosen bin.
- **Remote control**: a TCP server on port 4618 accepts commands such as `S 0 1` (start), `S 0 2` (manual mode) and `S 1 <0-3>` (sort to orange/green/yellow/blue), and streams the camera image.
- **Live tuning**: HSV threshold sliders in the GUI.

## Hardware

- Raspberry Pi with a libcamera camera module
- Servos and conveyor motor on GPIO (driven with pigpio)
- Push buttons and LEDs on GPIO
- MCP3008 ADC over SPI for analog input

## Mechanical design

<p align="center">
  <img src="docs/images/popcorn-sorter-render.png" alt="Render of the popcorn sorter body" width="380">
</p>

The 3D-printed parts are in [`Mechanical Design/`](Mechanical%20Design/) as `.3mf` files, which open in slicers such as PrusaSlicer, Bambu Studio and Cura:

| File | Part |
|------|------|
| `Hopper v2.3mf` | Hopper that holds the marbles before sorting |
| `spinning wheel v4.3mf` | Spinning wheel |
| `Motor base plate v4.3mf` | Base plate for the drive motor |
| `servo mount v2.3mf` | Servo mount |
| `tube v2.3mf` | Tube |
| `Pipe joiner v1.3mf` | Pipe joiner |
| `popcorn sorter - newer addition v8.3mf` | Later addition to the sorter |

## Building (on the Raspberry Pi)

Install the dependencies:

```sh
sudo apt install build-essential cmake libopencv-dev libx11-dev pigpio
```

OpenCV needs GStreamer support for the `libcamerasrc` camera pipeline.

Build:

```sh
cmake -B build
cmake --build build -j
```

Run it with root privileges, since pigpio needs direct hardware access:

```sh
sudo ./build/recycling_sorter
```

Press `q` in the GUI window to quit.

## Project layout

```
header/             class headers (CBase4618, CControlPi, CRecyclingSort, CServer, cvui)
source/             implementations and main.cpp
Mechanical Design/  3D-printable parts (.3mf)
```

## Credits

- `server.cpp` / `server.h`: course-provided TCP server by Craig Hennessey (BCIT ELEX 4618).
- [cvui](https://github.com/Dovyski/cvui) by Fernando Bevilacqua, MIT licence.

Author: Derek Wilson
