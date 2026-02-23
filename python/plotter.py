import pygame
from queue import Queue, Empty as EmptyException
from warnings import warn
from threading import Thread

SCREEN_SIZE = (1920, 1080) # default screen size doesn't matter to me because I tile
DRAWDOMAIN = (100, 100) # +- X,Y bounds of draw commands (actual size is 4x this box with origin at center)
X_MAX, Y_MAX = DRAWDOMAIN


###### TERRIBLE IPC ######

# Holds transformed draw data
draw_queue = Queue()
# set to false to stop the input fetch thread
should_fetch_input = True
# set to false to stop the plotter
should_run = True
# set to true to reset the canvas; will be set back to false
should_reset_canvas = False
# is the pen down?
should_draw = True

pen_color = pygame.Color("#000000")

def fetch_input() -> None:
	"""
	Continually reads STDIN to receive input draw data. Each line is a directive.
	If the line exactly matches a command string, that command is executed.
	For the sake of clarity, I will write out the commands and inputs starting with
	a '^' to mark the beginning of a line and ending with a '$' to mark the end.
	Anything in angle brackets is an argument.
	Commands:
		^RESET$			- clears the canvas of all draws
		^STOP$			- quits the plotter
		^COLOR<code>$	- sets pen to any valid pygame color `code`, e.g. #1BEEF1
		^PENUP$			- stop drawing
		^PENDOWN$		- start drawing
		^<x>,<y>$		- go to (`x`, `y`) coordinate
	"""
	global should_fetch_input, should_run, should_reset_canvas, pen_color, should_draw

	while should_fetch_input:
		try:
			data = input() # blocks
		except EOFError:
			print("Got EOF, goodbye")
			should_run = False
			break

		if data == "STOP":
			print("Received command STOP")
			should_run = False
			break

		elif data == "RESET":
			print("Received command RESET")
			try: # clear queue
				while True: draw_queue.get_nowait()
			except EmptyException: ...
			should_reset_canvas = True

		elif data == "PENUP":
			print("Received command PENUP")
			should_draw = False

		elif data == "PENDOWN":
			print("Received command PENDOWN")
			should_draw = True

		elif data.startswith("COLOR"):
			print("Received command COLOR")
			try:
				pen_color = pygame.Color(data[5:])
			except ValueError:
				warn(f"Invalid color '{data[5:]}'")

		else:
			split = data.split(",")
			if len(split) != 2:
				warn(f"Discarding incomprehensible input '{data}'")
				continue

			try:
				x = int(split[0])
				y = int(split[1])
			except ValueError: # I can't believe that this is the best way to do this
				warn(f"Discarding invalid integer pair '{data}'")
			
			draw_queue.put(transform_draw_coord(x, y))

# Continually scans stdin and reads data into `draw_queue`
fetch_input_job = Thread(target=fetch_input, name="Read_STDIN", daemon=True)

def transform_draw_coord(x: int, y: int) -> tuple[int, int]:
	"""
	Transforms a coordinate from the "draw space" defined by DRAWDOMAIN into the
	"screen space" defined by SCREEN_SIZE. Out of bounds values are capped at the
	edge. Screen space is [0, DIM). Draw space is [-DIM, DIM).
	"""

	if x < -X_MAX:
		warn(f"Restraining OOB coordinate ({x}, {y})")
		x = -X_MAX
	elif x >= X_MAX:
		warn(f"Restraining OOB coordinate ({x}, {y})")
		x = X_MAX - 1

	if y < -Y_MAX:
		warn(f"Restraining OOB coordinate ({x}, {y})")
		y = -Y_MAX
	elif y >= Y_MAX:
		warn(f"Restraining OOB coordinate ({x}, {y})")
		y = Y_MAX - 1


	SCREEN_W, SCREEN_H = SCREEN_SIZE

	return (
		(SCREEN_W / 2) * (1 + x / X_MAX),
		(SCREEN_H / 2) * (1 + y / Y_MAX)
	)

def init_app() -> tuple:
	"""
	Put any initialization code here (threads etc)
	"""

	pygame.init()
	screen = pygame.display.set_mode(SCREEN_SIZE, pygame.RESIZABLE)
	clock = pygame.time.Clock()

	fetch_input_job.start()

	return screen, clock

def draw_frame(screen) -> bool:
	"""
	Draws one frame to the screen. This method should never block.
	Return True to stop the plotter.
	"""
	global should_reset_canvas, pen_color

	# Initially I wrote this to block, but we can't block draw thread because then
	# the screen won't refresh. So we have to poll queue
	if draw_queue.qsize():
		draw_location = draw_queue.get()
		if should_draw: # TODO implement cursor when not drawing
			pygame.draw.circle(screen, pen_color, draw_location, 10)

	if should_reset_canvas:
		should_reset_canvas = False
		screen.fill("white")

	pygame.display.flip()


def main():
	global SCREEN_SIZE
	screen, clock = init_app()

	screen.fill("white")

	while should_run:
		for event in pygame.event.get():
			if event.type == pygame.QUIT:
				break
			if event.type == pygame.KEYDOWN:
				if event.key == pygame.K_ESCAPE:
					break
			if event.type == pygame.VIDEORESIZE:
				SCREEN_SIZE = (event.w, event.h)
				print(f"Resizing to {event.w}x{event.h}")
				pygame.display.set_mode(SCREEN_SIZE, pygame.RESIZABLE)
				screen.fill("white")
				pygame.display.flip()

		if (draw_frame(screen)):
			break

		clock.tick(60) # limit FPS to 60

	should_fetch_input = False

if __name__ == "__main__":
	main()