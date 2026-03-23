# Pointdexter

> The objective of this project was to create a drawing device that utilizes a distance sensor and an inertial measurement unit attached to the user's fingertip, allowing the user to intuitively draw on a screen simply by moving their finger. 
> 
> Though implemented as part of a simple drawing program, we describe it as a "Remote Pointing System" because the drawing component could easily be swapped with any number of other front-ends including, most interestingly, a USB HID driver. From this perspective, it's clear that the potential applications of the system are far more than just remotely operated calligraphy.
> 
> When operating a computer on a large projected screen, it may be easier to simply point a finger at the desired location instead of having to go to the computer that is connected to the screen and move the mouse while looking at the screen, sometimes at awkward angles.
> 
> Presentations are another obvious use of such a system. Already we have presentation clickers with inbuilt laser pointers, but a mouse that you can just point at the screen would work just as well, with added benefits of the user-configurable cursor with more contrast than a laser, and the ability to select and control the computer like any mouse.
> 
> There are boundless other applications for such a pointer - anyone who has ever used a Wii understands the creativity that such a device can enable in software developers.

## Usage
This project has two components: the Python plotting script located in
`plotter`, and the C code in `pointer` that the STM32 is programmed with.

### Plotter
For more details, see `plotter/README.md`. The plotter is a single python
script with some dependencies. venv is recommended.

### Pointer
For more details, see `pointer/README.md`. The pointer is a standard STM32
platform.io project.

*Please* read the subreadmes; they have more details, including how to
build, run, and use each component.
