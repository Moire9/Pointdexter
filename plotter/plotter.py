import pygame, math, serial, sys, math
from queue import Queue, Empty as EmptyException
from warnings import warn
from threading import Thread

SCREEN_SIZE = (800, 800) # default screen size doesn't matter to me because I tile
DRAWDOMAIN = (400, 400) # +- X,Y bounds of draw commands (actual size is 4x this box with origin at center)
X_MAX, Y_MAX = DRAWDOMAIN
CURSOR_RADIUS = 8 # SCREEN PIXELS
SERIAL_DEVICE = sys.stdin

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
	should_draw = False

	pen_color = pygame.Color("#000000")

	pen_thickness = 10

	interpolate_strokes = False

	class Calibration:
		# TODO: handle calibration state better
		lcal = False
		rcal = False

		# ping sensor units lol
		# lateral: distance in the screen from the center
		# depth: distance of the calibration point from the sensor (used for calculating beta)
		left_lateral  = 0
		left_depth    = 0
		right_lateral = 0
		right_depth   = 0


def fetch_input() -> None:
	"""
	Continually reads STDIN to receive input draw data. Each line is a directive.
	If the line exactly matches a command string, that command is executed.
	Commands: (anything in backticks is an argument)
		STOP			- quits the plotter
		RESET			- clears the canvas of all draws
		COLOR`code`		- sets pen to any valid pygame color `code`, e.g. #1BEEF1 (default #000000)
		PENUP			- stop drawing
		PENDOWN			- start drawing (default)
		WEIGHT`num`		- change pen radius (default 10)
		INTON			- turn on interpolation
		INTOFF			- turn off interpolation (default)
		:`x`,`y`		- go to (`x`, `y`) coordinate
		~`h`,`p`,`d`	- go to coordinate as calculated by `h`eading, `p`itch, and `d`istance
		<`h`,`p`,`d`	- calibrate LEFT  with these parameters
		>`h`,`p`,`d`	- calibrate RIGHT with these parameters
	"""
	global IPC

	while IPC.input_thread_alive:
		try:
			data = SERIAL_DEVICE.readline()
			if isinstance(data, bytes):
				data = data.decode("utf-8")

			if not data:
				print("Got EOF, goodbye")
				IPC.plotter_running = False
				break

			data = data.strip()

		except Exception as e:
			print(f"Ignoring input error {e}")
			continue

		else:
			if not data:
				print("Ignoring empty data") # this is probably unreachable

			elif data == "STOP":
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

			elif data[0] == ":":
				split = data[1:].split(",")
				if len(split) != 2:
					warn(f"Discarding invalid coordinate pair '{data[1:]}'")
					continue

				try:
					x = int(split[0])
					y = int(split[1])
				except ValueError: # I can't believe that this is the best way to do this
					warn(f"Discarding invalid integers {', '.join(split)}")
				
				IPC.draw_queue.put(transform_draw_coord(x, y))

			elif data[0] == "~" or data[0] == "<" or data[0] == ">":
				split = data[1:].split(",")
				if len(split) != 3:
					warn(f"Discarding invalid attitude '{data[1:]}'")
					continue

				# ang = lambda a: (a + math.pi) % (2 * math.pi) - math.pi

				try: # convert [0, 360] to [-180, 180]
					h = (float(split[0]) + math.pi) % (2 * math.pi) - math.pi
					p = (float(split[1]) + math.pi) % (2 * math.pi) - math.pi
					d =  int (split[2])
				except ValueError: # I can't believe that this is the best way to do this
					warn(f"Discarding invalid floats {', '.join(split)}")

				LEFT_CALIBRATE = data[0] == "<"
				RIGHT_CALIBRATE = data[0] == ">"

				beta = 0 # screen angle offset relative to 0
				
				theta = h
				delta = math.pi / 2 - beta
				alpha = math.pi / 2 + beta - theta

				D = d / math.sin(delta)

				d_z = D * math.sin(alpha)

				# positive or negative distance away from the origin along the screen, in units
				T = D * math.sin(theta)


				if LEFT_CALIBRATE:
					IPC.Calibration.left_lateral = T
					IPC.Calibration.lcal = True

				if RIGHT_CALIBRATE:
					IPC.Calibration.right_lateral = T
					IPC.Calibration.rcal = True


				print(("LEFT CALIBRATION" if LEFT_CALIBRATE else "RIGHT CALIBRATION" if RIGHT_CALIBRATE else "Got attitude") +
					f": ({math.degrees(h):+9.4f}, {math.degrees(p):+9.4f}), {d:3d}")


				if IPC.Calibration.lcal and IPC.Calibration.rcal:					
					screen_radius = (abs(IPC.Calibration.left_lateral) + abs(IPC.Calibration.right_lateral)) / 2

					ratio_along = T / screen_radius
					X = X_MAX * ratio_along


					IPC.draw_queue.put(transform_draw_coord(X, 0))
					print(f"T = {T:3.0f}, d_z = {d_z:3.0f}, alpha = {math.degrees(alpha):+9.4f}; "
						+ f"X = {X}")

			else:
				warn(f"Discarding incomprehensible input '{data}'")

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
	while IPC.draw_queue.qsize():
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

	# text_surface = font.render(IPC.last_attitude_data, True, "black") # True -> antialias
	# screen.blit(text_surface, (0, 0))

	pygame.display.flip()


def main(): # block until completion
	global SCREEN_SIZE, IPC
	
	# INIT
	pygame.init()

	# fonts have been broken in pygame for a year bruh
	# pygame.font.init()
	# font = pygame.font.SysFont("Hack", 30)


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
				IPC.plotter_running = False
			if event.type == pygame.KEYDOWN:
				if event.key == pygame.K_ESCAPE:
					IPC.plotter_running = False

			if event.type == pygame.VIDEORESIZE: # user dragged corner or something
				SCREEN_SIZE = (event.w, event.h)

				print(f"Resizing to {event.w}x{event.h}")

				pygame.display.set_mode(SCREEN_SIZE, pygame.RESIZABLE)

		draw_frame(screen, draw_surface, cursor_surface)

		try:
			clock.tick(30) # limit FPS
		except KeyboardInterrupt:
			IPC.plotter_running = False

	IPC.input_thread_alive = False

if __name__ == "__main__":
	if len(sys.argv) == 2: # else it is stdin
		SERIAL_DEVICE = serial.Serial(sys.argv[1], 115200)
		print(f"Reading input from {SERIAL_DEVICE}")

	main()
	pygame.quit()
