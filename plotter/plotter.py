import pygame, math
from queue import Queue, Empty as EmptyException
from warnings import warn
from threading import Thread

SCREEN_SIZE = (1920, 1080) # default screen size doesn't matter to me because I tile
DRAWDOMAIN = (400, 400) # +- X,Y bounds of draw commands (actual size is 4x this box with origin at center)
X_MAX, Y_MAX = DRAWDOMAIN
CURSOR_RADIUS = 8 # SCREEN PIXELS

class IPC:
	"""
	Holds data for the threads to communicate with each other.
	"""
	draw_queue = Queue() # transformed draw data

	# set to false to stop the input fetch thread
	input_thread_alive = True

	# set to false to stop the plotter
	plotter_running = True

	# set to true to reset the canvas; will be set back to false
	command_reset_canvas = False

	# is the pen down?
	should_draw = True

	pen_color = pygame.Color("#000000")

	pen_thickness = 10

	interpolate_strokes = False

def fetch_input() -> None:
	"""
	Continually reads STDIN to receive input draw data. Each line is a directive.
	If the line exactly matches a command string, that command is executed.
	For the sake of clarity, I will write out the commands and inputs starting with
	a '^' to mark the beginning of a line and ending with a '$' to mark the end.
	Anything in angle brackets is an argument.
	Commands:
		^STOP$			- quits the plotter
		^RESET$			- clears the canvas of all draws
		^COLOR<code>$	- sets pen to any valid pygame color `code`, e.g. #1BEEF1 (default #000000)
		^PENUP$			- stop drawing
		^PENDOWN$		- start drawing (default)
		^WEIGHT<num>$	- change pen radius (default 10)
		^INTON$			- turn on interpolation
		^INTOFF$		- turn off interpolation (default)
		^<x>,<y>$		- go to (`x`, `y`) coordinate
	"""
	global IPC

	while IPC.input_thread_alive:
		try:
			data = input() # blocks
		except EOFError:
			print("Got EOF, goodbye")
			IPC.plotter_running = False
			break

		if data == "STOP":
			print("Received command STOP")
			IPC.plotter_running = False
			break

		elif data == "RESET":
			print("Received command RESET")
			try: # clear queue
				while True: IPC.draw_queue.get_nowait()
			except EmptyException: ...
			IPC.command_reset_canvas = True

		elif data == "PENUP":
			print("Received command PENUP")
			IPC.should_draw = False

		elif data == "PENDOWN":
			print("Received command PENDOWN")
			IPC.should_draw = True

		elif data == "INTON":
			print("Received command INTON")
			IPC.interpolate_strokes = True

		elif data == "INTOFF":
			print("Received command INTOFF")
			IPC.interpolate_strokes = False

		elif data.startswith("COLOR"):
			print("Received command COLOR")
			try:
				IPC.pen_color = pygame.Color(data[5:])
			except ValueError:
				warn(f"Invalid color '{data[5:]}'")

		elif data.startswith("WEIGHT"):
			print("Received command WEIGHT")
			try:
				IPC.pen_thickness = int(data[6:])
			except ValueError:
				warn(f"Invalid number '{data[6:]}'")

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
			
			IPC.draw_queue.put(transform_draw_coord(x, y))

# Continually scans stdin and reads data into `draw_queue`
fetch_input_job = Thread(target=fetch_input, name="Read_STDIN", daemon=True)

def transform_draw_coord(x: int, y: int) -> pygame.Vector2:
	"""
	Transforms a coordinate from the "draw space" defined by DRAWDOMAIN into the
	"canvas space". Draw space is [-DIM, DIM). Canvas space is [0, 2DIM).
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

	return pygame.Vector2(
		x + X_MAX,
		y + Y_MAX
	)

# Used ONLY in draw_frame to remember cursor location
LAST_DRAW_LOCATION = None

inversionMaskImage = pygame.Surface((CURSOR_RADIUS, CURSOR_RADIUS), pygame.SRCALPHA)
pygame.draw.circle(inversionMaskImage, (255, 255, 255), inversionMaskImage.get_rect().center, inversionMaskImage.get_width()//2)
inversionMask = pygame.mask.from_surface(inversionMaskImage).to_surface(setcolor=(255, 255, 255, 255), unsetcolor=(0, 0, 0, 0))

def draw_frame(screen, draw_surface, cursor):
	"""
	Draws one frame to the screen. This method should never block.
	"""
	global IPC, SCREEN_SIZE, LAST_DRAW_LOCATION

	# handle canvas reset
	if IPC.command_reset_canvas:
		IPC.command_reset_canvas = False
		draw_surface.fill("white")

	# Initially I wrote this to block, but we can't block draw thread because then
	# the screen won't refresh. So we have to poll queue
	if IPC.draw_queue.qsize():
		draw_pos = IPC.draw_queue.get()
		if IPC.should_draw:

			if IPC.interpolate_strokes and LAST_DRAW_LOCATION:
				# Interpolate by drawing circles along the line connecting the two points
				posx, posy = LAST_DRAW_LOCATION

				deltax = draw_pos[0] - posx
				deltay = draw_pos[1] - posy

				interpolate_length = math.sqrt(deltax * deltax + deltay * deltay)
				# 1.5 chosen arbitrarily for smoothness; I don't know why the int call is needed
				interpolation_count = int(interpolate_length * 1.8 // IPC.pen_thickness)

				dx = deltax / interpolation_count
				dy = deltay / interpolation_count

				for i in range(interpolation_count):
					pygame.draw.circle(draw_surface, IPC.pen_color, (posx, posy), IPC.pen_thickness)
					posx += dx
					posy += dy

			pygame.draw.circle(draw_surface, IPC.pen_color, draw_pos, IPC.pen_thickness)

		LAST_DRAW_LOCATION = draw_pos
	

	# Render the draw surface
	transformed_draw_surf = pygame.transform.scale(draw_surface, SCREEN_SIZE)
	screen.blit(transformed_draw_surf, (0, 0))

	# Render the cursor as a circle that inverts an area on the screen
	if LAST_DRAW_LOCATION:
		cursor_loc = (
			LAST_DRAW_LOCATION[0] * SCREEN_SIZE[0] / (2 * X_MAX),
			LAST_DRAW_LOCATION[1] * SCREEN_SIZE[1] / (2 * Y_MAX)
		)

		# https://stackoverflow.com/questions/78532738#78534477
		cursor_rect_area = pygame.Rect(cursor_loc, (0, 0)).inflate(inversionMaskImage.get_size())
		areaRect = pygame.Rect((cursor_rect_area.x, cursor_rect_area.y), inversionMask.get_size())
		clipRect = areaRect.clip(transformed_draw_surf.get_rect())
		area_inverted = inversionMask.copy()
		area_inverted.blit(transformed_draw_surf.subsurface(clipRect), (clipRect.x - areaRect.x, clipRect.y - areaRect.y), special_flags = pygame.BLEND_SUB)

		screen.blit(area_inverted, cursor_rect_area)

	pygame.display.flip()


def main(): # block until completion
	global SCREEN_SIZE, IPC
	
	# INIT
	pygame.init()
	fetch_input_job.start()

	screen = pygame.display.set_mode(SCREEN_SIZE, pygame.RESIZABLE)
	screen.fill("white")

	# We have the screen, and two surfaces. The draw surface is transformed into
	# screen space and copied onto the screen. The cursor is rendered atop that.

	clock = pygame.time.Clock()

	draw_surface = pygame.surface.Surface((DRAWDOMAIN[0] * 2, DRAWDOMAIN[1] * 2))
	draw_surface.fill("white")

	cursor_surface = pygame.surface.Surface((2 * (CURSOR_RADIUS + 1), 2 * (CURSOR_RADIUS + 1)), pygame.SRCALPHA)
	cursor_surface.fill("#00000000") # transparency
	pygame.draw.circle(cursor_surface, "#FFFFFFFF", (CURSOR_RADIUS, CURSOR_RADIUS), CURSOR_RADIUS)

	while IPC.plotter_running:
		for event in pygame.event.get():
			if event.type == pygame.QUIT:
				break
			if event.type == pygame.KEYDOWN:
				if event.key == pygame.K_ESCAPE:
					break

			if event.type == pygame.VIDEORESIZE: # user dragged corner or something
				SCREEN_SIZE = (event.w, event.h)

				print(f"Resizing to {event.w}x{event.h}")

				pygame.display.set_mode(SCREEN_SIZE, pygame.RESIZABLE)

		draw_frame(screen, draw_surface, cursor_surface)

		clock.tick(30) # limit FPS

	IPC.input_thread_alive = False

if __name__ == "__main__":
	main()