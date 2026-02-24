# To run
```
$ python3 -m venv venv # Only needed when first cloning
$ source venv/bin/activate # pick the script for your shell
$ python3 -m pip install -r requirements.txt # Only needed when first cloning or I tell you
$ python3 plotter.py
```

# Using
Plotter takes in commands from STDIN. A summary is given in the docstring of `fetch_input()`, currently line 36.  
A pygame window will open, you can move it around or whatever. If it changes size it will reset the contents.

# Features
- Takes in commands from stdin
- Shows coordinate always on top of what's being drawn
- Customize pen width, color; toggle drawing
- Straight-line interpolation between strokes
- Window can be resized dynamically
- Customizable draw space bounds (see line 7)
