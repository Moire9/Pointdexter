# Pointer sensor
Currently uses BNO0555 in default address A mode (0x28). Assumes that RESET pin is connected to pin C6.

TODO:
- Reconfigure sensor to use automatic attitude determination mode
- External references for automatic recalibration?
- Incorporate ultrasonic distance sensor
- Trigonometry to determine bounding box
- Debug output mode for humans and normal output modes for plotter script
