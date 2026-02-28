import pygame, serial, sys, math, time
from queue import Queue, Empty as EmptyException
from warnings import warn
from threading import Thread

SCREEN_SIZE = (800, 800) # default screen size doesn't matter to me because I tile
DRAW_X_RADIUS = 400 # bounds of draw commands; maximum is +- this
DRAW_Y_RADIUS = 400
CURSOR_RADIUS = 8 # SCREEN PIXELS
INPUT_STREAM = sys.stdin

class _CalState:
	# level = 0 # 0 = uncalibrated, 1 = partial, 2 = full
	lat   = 0 # distance between screen center and edge
	dist  = 0 # distance from screen edge to the device

class IPC:
	"""
	Holds data for the threads to communicate with each other.
	"""

	draw_queue = Queue() # transformed draw data

	class Signal:
		"""
		Variables representing interthread signals
		"""
		fetch_input = True
		run = True

		# set to true to reset the canvas; will be set back to false
		reset_canvas = False

	class Pen:
		should_draw = False
		color = pygame.Color("#000000")
		radius = 10
		interpolate = False

	class Calibration:
		full = False # set to true once we calculate all variables such as beta
		calibrated = set()
		L = _CalState()
		R = _CalState()
		C = _CalState() # need to know center to calculate beta
		beta = 0

def input_loop() -> None:
	# noinspection SpellCheckingInspection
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

	while IPC.Signal.fetch_input:
		try:
			data = INPUT_STREAM.readline()
			if isinstance(data, bytes):
				data = data.decode("utf-8")

			if not data:
				print("Got EOF, goodbye")
				IPC.Signal.run = False
				break

			data = data.strip()

		except Exception as e:
			print(f"Ignoring input error {e}")
			time.sleep(0.5)
			continue

		else:
			if not data:
				print("Ignoring empty data") # this is probably unreachable
			elif data == "STOP":
				print("Received command STOP")
				IPC.Signal.run = False
				break
			elif data == "RESET":
				print("Received command RESET")
				try: # clear queue
					while True: IPC.draw_queue.get_nowait()
				except EmptyException: ...
				IPC.Signal.reset_canvas = True
			elif data == "PENUP":
				print("Received command PENUP")
				IPC.Pen.should_draw = False
			elif data == "PENDOWN":
				print("Received command PENDOWN")
				IPC.Pen.should_draw = True
			elif data == "INTON":
				print("Received command INTON")
				IPC.Pen.interpolate = True
			elif data == "INTOFF":
				print("Received command INTOFF")
				IPC.Pen.interpolate = False
			elif data.startswith("COLOR"):
				print("Received command COLOR")
				try:
					IPC.Pen.color = pygame.Color(data[5:])
				except ValueError:
					warn(f"Invalid color '{data[5:]}'")
			elif data.startswith("WEIGHT"):
				print("Received command WEIGHT")
				try:
					IPC.Pen.radius = int(data[6:])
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
				else:
					IPC.draw_queue.put(transform_draw_coord(x, y))
			elif data[0] == "~" or data[0] == "<" or data[0] == ">":
				split = data[1:].split(",")
				if len(split) != 3:
					warn(f"Discarding invalid attitude '{data[1:]}'")
					continue

				try: # convert [0, 360] to [-180, 180]
					heading = (float(split[0]) + math.pi) % (2 * math.pi) - math.pi
					pitch   = (float(split[1]) + math.pi) % (2 * math.pi) - math.pi
					distance =  int (split[2])
				except ValueError: # I can't believe that this is the best way to do this
					warn(f"Discarding invalid floats {', '.join(split)}")
				else:
					do_l_cal = data[0] == "<"
					do_r_cal = data[0] == ">"
					calculate_beta = False

					beta = 0 # screen angle offset relative to 0

					# theta, delta, and alpha are the angles of the triangle that traces the line
					# projected out of the sensor, the line from the sensor to the center of the
					# screen, and the section of screen subtended by the two.

					# angle relative to our defined 0-point
					theta = heading
					# the third angle
					delta = math.pi / 2 - beta
					# screen incidence angle of pointer
					alpha = math.pi / 2 + beta - theta

					# law of sines
					los = distance / math.sin(delta)

					d_z = los * math.sin(alpha)

					# positive or negative distance away from the origin along the screen, in units
					lateral_dist = los * math.sin(theta)


					if do_l_cal:
						IPC.Calibration.calibrated.add("L")

						IPC.Calibration.L.lat = lateral_dist
						IPC.Calibration.L.dist = distance

					if do_r_cal:
						IPC.Calibration.calibrated.add("R")

						IPC.Calibration.R.lat = lateral_dist
						IPC.Calibration.R.dist = distance


					print(("LEFT CALIBRATION" if do_l_cal else "RIGHT CALIBRATION" if do_r_cal else "Got attitude") +
						f": ({math.degrees(heading):+9.4f}, {math.degrees(pitch):+9.4f}), {distance:3d}")


					if len(IPC.Calibration.calibrated) == 2:
						screen_radius = (abs(IPC.Calibration.L.lat) + abs(IPC.Calibration.R.lat)) / 2

						ratio_along = lateral_dist / screen_radius
						x_draw_domain = DRAW_X_RADIUS * ratio_along

						IPC.draw_queue.put(transform_draw_coord(x_draw_domain, 0))
						print(f"T = {lateral_dist:3.0f}, d_z = {d_z:3.0f}, alpha = {math.degrees(alpha):+9.4f}; "
							+ f"X = {x_draw_domain}")

			else:
				warn(f"Discarding incomprehensible input '{data}'")

# Continually scans stdin and reads data into `draw_queue`
input_loop_job = Thread(target=input_loop, name="Read_STDIN", daemon=True)

def transform_draw_coord(x: int | float, y: int | float) -> pygame.Vector2:
	"""
	Transforms a coordinate from the "draw space" defined by the radii vars into the
	"canvas space". Draw space is [-DIM, DIM). Canvas space is [0, 2DIM).
	"""

	if x < -DRAW_X_RADIUS:
		warn(f"Restraining OOB coordinate ({x}, {y})")
		x = -DRAW_X_RADIUS
	elif x >= DRAW_X_RADIUS:
		warn(f"Restraining OOB coordinate ({x}, {y})")
		x = DRAW_X_RADIUS - 1

	if y < -DRAW_Y_RADIUS:
		warn(f"Restraining OOB coordinate ({x}, {y})")
		y = -DRAW_Y_RADIUS
	elif y >= DRAW_Y_RADIUS:
		warn(f"Restraining OOB coordinate ({x}, {y})")
		y = DRAW_Y_RADIUS - 1

	return pygame.Vector2(
		x + DRAW_X_RADIUS,
		y + DRAW_Y_RADIUS
	)

# Used ONLY in draw_frame to remember cursor location
LAST_DRAW_LOCATION = None

inversionMaskImage = pygame.Surface((CURSOR_RADIUS, CURSOR_RADIUS), pygame.SRCALPHA)
pygame.draw.circle(inversionMaskImage, (255, 255, 255), inversionMaskImage.get_rect().center, inversionMaskImage.get_width()//2)
inversionMask = pygame.mask.from_surface(inversionMaskImage).to_surface(setcolor=(255, 255, 255, 255), unsetcolor=(0, 0, 0, 0))

def draw_frame(screen, draw_surface):
	"""
	Draws one frame to the screen. This method should never block.
	"""
	global SCREEN_SIZE, LAST_DRAW_LOCATION

	# handle canvas reset
	if IPC.Signal.reset_canvas:
		IPC.Signal.reset_canvas = False
		draw_surface.fill("white")

	# Initially I wrote this to block, but we can't block draw thread because then
	# the screen won't refresh. So we have to poll queue
	while IPC.draw_queue.qsize():
		draw_pos = IPC.draw_queue.get()
		if IPC.Pen.should_draw:

			if IPC.Pen.interpolate and LAST_DRAW_LOCATION:
				# Interpolate by drawing circles along the line connecting the two points
				posx, posy = LAST_DRAW_LOCATION

				deltax = draw_pos[0] - posx
				deltay = draw_pos[1] - posy

				interpolate_length = math.sqrt(deltax * deltax + deltay * deltay)
				# 1.5 chosen arbitrarily for smoothness; I don't know why the int call is needed
				interpolation_count = int(interpolate_length * 1.8 // IPC.Pen.radius)

				dx = deltax / interpolation_count
				dy = deltay / interpolation_count

				for i in range(interpolation_count):
					pygame.draw.circle(draw_surface, IPC.Pen.color, (posx, posy), IPC.Pen.radius)
					posx += dx
					posy += dy

			pygame.draw.circle(draw_surface, IPC.Pen.color, draw_pos, IPC.Pen.radius)

		LAST_DRAW_LOCATION = draw_pos


	# Render the draw surface
	transformed_draw_surf = pygame.transform.scale(draw_surface, SCREEN_SIZE)
	screen.blit(transformed_draw_surf, (0, 0))

	# Render the cursor as a circle that inverts an area on the screen
	if LAST_DRAW_LOCATION:
		cursor_loc = (
			LAST_DRAW_LOCATION[0] * SCREEN_SIZE[0] / (2 * DRAW_X_RADIUS),
			LAST_DRAW_LOCATION[1] * SCREEN_SIZE[1] / (2 * DRAW_Y_RADIUS)
		)

		# https://stackoverflow.com/questions/78532738#78534477
		cursor_rect_area = pygame.Rect(cursor_loc, (0, 0)).inflate(inversionMaskImage.get_size())
		area_rect = pygame.Rect((cursor_rect_area.x, cursor_rect_area.y), inversionMask.get_size())
		clip_rect = area_rect.clip(transformed_draw_surf.get_rect())
		area_inverted = inversionMask.copy()
		area_inverted.blit(transformed_draw_surf.subsurface(clip_rect), (clip_rect.x - area_rect.x, clip_rect.y - area_rect.y), special_flags = pygame.BLEND_SUB)

		screen.blit(area_inverted, cursor_rect_area)

	# text_surface = font.render(IPC.last_attitude_data, True, "black") # True -> antialias
	# screen.blit(text_surface, (0, 0))

	pygame.display.flip()


def main(): # block until completion
	global SCREEN_SIZE

	# INIT
	pygame.init()

	# fonts have been broken in pygame for a year bruh
	# pygame.font.init()
	# font = pygame.font.SysFont("Hack", 30)


	input_loop_job.start()

	screen = pygame.display.set_mode(SCREEN_SIZE, pygame.RESIZABLE)
	screen.fill("white")

	# We have the screen, and two surfaces. The draw surface is transformed into
	# screen space and copied onto the screen. The cursor is rendered atop that.

	clock = pygame.time.Clock()

	draw_surface = pygame.surface.Surface((DRAW_X_RADIUS * 2, DRAW_Y_RADIUS * 2))
	draw_surface.fill("white")

	while IPC.Signal.run:
		for event in pygame.event.get():
			if event.type == pygame.QUIT:
				IPC.Signal.run = False
			if event.type == pygame.KEYDOWN:
				if event.key == pygame.K_ESCAPE:
					IPC.Signal.run = False

			if event.type == pygame.VIDEORESIZE: # user dragged corner or something
				SCREEN_SIZE = (event.w, event.h)

				print(f"Resizing to {event.w}x{event.h}")

				pygame.display.set_mode(SCREEN_SIZE, pygame.RESIZABLE)

		draw_frame(screen, draw_surface)

		try:
			clock.tick(30) # limit FPS
		except KeyboardInterrupt:
			IPC.Signal.run = False

	IPC.Signal.fetch_input = False

if __name__ == "__main__":
	if len(sys.argv) == 2: # else it is stdin
		INPUT_STREAM = serial.Serial(sys.argv[1], 115200)
		print(f"Reading input from {INPUT_STREAM}")

	main()
	pygame.quit()
