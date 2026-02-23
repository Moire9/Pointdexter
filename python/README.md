# To run
```
$ python3 -m venv venv # Only needed when first cloning
$ source venv/bin/activate # pick the script for your shell
$ python3 -m pip install -r requirements.txt # Only needed when first cloning or I tell you
$ python3 plotter.py
```

# Using
Plotter takes in commands from STDIN. A summary is given in the docstring of `fetch_input()`, currently line 27.  
A pygame window will open, you can move it around or whatever. If it changes size it will reset the contents.  

# Features
- Basic drawing of points
- TODO: if the IMU is not able to output points fast enough, add interpolation
- TODO: command to adjust stroke weight
- TODO: render a cursor instead of drawing when pen is up
