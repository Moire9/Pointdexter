# To run
```
$ python3 -m venv venv # Only needed when first cloning
$ source venv/bin/activate # pick the script for your shell
$ python3 -m pip install -r requirements.txt # Only needed when first cloning or I tell you
$ python3 plotter.py /dev/<stm32_device>
```

# Using
Plotter takes in commands from the STM32. If no device file is specified, it
will instead read STDIN. A summary is given in the docstring of
`fetch_input()`.  
When run, a pygame window will open, you can move it around or whatever.

# Features
- Takes in commands
- Shows cursor always on top of what's being drawn
- Customize pen width, color; toggle drawing
- Straight-line interpolation between strokes
- Window can be resized dynamically
- Customizable draw space bounds
