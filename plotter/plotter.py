#!/usr/bin/env python3

import pygame, serial, sys, time
from math import *
from queue import Queue, Empty as EmptyException
from threading import Thread

# CONSTANTS
DRAW_X_RADIUS = 400 # bounds of draw commands; maximum is +- this
DRAW_Y_RADIUS = 400
CURSOR_RADIUS = 24 # SCREEN PIXELS
INPUT_STREAM = sys.stdin # technically not a constant but only changes by prog arg
DISABLE_GRAPHICS = False

# def avg(*args): return sum(args)/len(args)
avg = lambda a, b: (a + b) / 2

class _CalState:
	# Measured properties:
	dist   = 0 # distance from screen edge to the device
	chi = 0 # heading angle relative to 0-point at the time of calibration
	psi = 0 # pitch ~~~~
	# heading -> "Χεντιγγ", pitch -> "Ψιτς", hence the letters
	# Calculated:
	# intersection angle of calibration "pointer line" with screen; (0, 180), left side is typically >90deg
	alpha_lat  = 0
	alpha_vert = 0
	dist_lat  = 0 # planar distance from the center
	dist_vert = 0 # planar distance from the center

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
		interpolate = True

	class Settings:
		SCREEN_SIZE = (800, 800) # default screen size doesn't matter to me because I tile
		# Used ONLY in draw_frame to remember cursor location
		LAST_DRAW_LOCATION = None

	class Cal:
		done = False # set to true once we calculate all variables such as beta
		screen_top_arcwidth = 0
		screen_top_archeight = 0
		screen_top_arcslope = 0

		screen_bottom_arcwidth = 0
		screen_bottom_archeight = 0
		screen_bottom_arcslope = 0

		screen_left_arcwidth = 0
		screen_left_archeight = 0
		screen_left_chi_avg = 0
		screen_left_arcslope = 0

		screen_right_arcwidth = 0
		screen_right_archeight = 0
		screen_right_chi_avg = 0
		screen_right_arcslope = 0

		screen_width = 0
		screen_height = 0
		beta_l = 0
		beta_v = 0
		alpha_center = 0
		center_distance = 0
		center_heading_angle = 0

		calibrated = set()
		LT = _CalState()
		RT = _CalState()
		RB = _CalState()
		LB = _CalState()

		map = {"LT": LT, "RT": RT, "RB": RB, "LB": LB}

def transform_draw_coord(x: int | float, y: int | float) -> pygame.Vector2:
	"""
	Transforms a coordinate from the "draw space" defined by the radii vars into the
	"canvas space". Draw space is [-DIM, DIM). Canvas space is [0, 2DIM).
	"""

	if x < -DRAW_X_RADIUS:
		print(f"WARNING: Restraining OOB coordinate ({x}, {y})")
		x = -DRAW_X_RADIUS
	elif x >= DRAW_X_RADIUS:
		print(f"WARNING: Restraining OOB coordinate ({x}, {y})")
		x = DRAW_X_RADIUS - 1

	if y < -DRAW_Y_RADIUS:
		print(f"WARNING: Restraining OOB coordinate ({x}, {y})")
		y = -DRAW_Y_RADIUS
	elif y >= DRAW_Y_RADIUS:
		print(f"WARNING: Restraining OOB coordinate ({x}, {y})")
		y = DRAW_Y_RADIUS - 1

	return pygame.Vector2(
		x + DRAW_X_RADIUS,
		y + DRAW_Y_RADIUS
	)

def input_loop() -> None:
	# noinspection SpellCheckingInspection
	"""
	Continually reads STDIN to receive input draw data. Each line is a directive.
	If the line exactly matches a command string, that command is executed.
	Commands: (anything in backticks is an argument)
		STOP				- quits the plotter
		CLEAR				- clears the canvas of all draws
		COLOR`code`			- sets pen to any valid pygame color `code`, e.g. #1BEEF1 (default #000000)
		PENUP				- stop drawing
		PENDOWN				- start drawing (default)
		WEIGHT`num`			- change pen radius (default 10)
		INTON				- turn on interpolation
		INTOFF				- turn off interpolation (default)
		:`x`,`y`			- go to (`x`, `y`) coordinate
		~`h`,`p`,`d`		- go to coordinate as calculated by `h`eading, `p`itch, and `d`istance
		=`c`,`h`,`p`,`d`	- calibrate direction `c` (in {LT, RT, LB, RB}) with these parameters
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
		except Exception as exc:
			print(f"Ignoring input error {exc}")
			time.sleep(0.5)
			continue

		if not data:
			print("Ignoring empty data") # this is probably unreachable
		elif data == "STOP":
			print("Received command STOP")
			IPC.Signal.run = False
			break
		elif data == "CLEAR":
			print("Received command CLEAR")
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
				# Split by commas, strip spaces, convert to ints
				rgb = tuple(int(x) for x in data[5:].strip().split(','))
				IPC.Pen.color = pygame.Color(*rgb)
			except ValueError:
				print(f"WARNING: Invalid color '{data[5:]}'")
		elif data.startswith("WEIGHT"):
			print("Received command WEIGHT")
			try:
				weight = int(data[6:])
			except ValueError:
				print(f"WARNING: Invalid number '{data[6:]}'")
			if weight > 0:
				IPC.Pen.radius = weight
			else: print(f"WARNING: Cannot set weight to {weight}")
		elif data[0] == ":":
			split = data[1:].split(",")
			if len(split) != 2:
				print(f"WARNING: Discarding invalid coordinate pair '{data[1:]}'")
				continue

			try:
				x = int(split[0])
				y = int(split[1])
			except ValueError: # I can't believe that this is the best way to do this
				print(f"WARNING: Discarding invalid integers {', '.join(split)}")
			else:
				IPC.draw_queue.put(transform_draw_coord(x, y))
		elif data[0] == "=":
			split = data[1:].split(",")
			if len(split) != 4:
				print(f"WARNING: Discarding invalid calibration data '{data[1:]}'")
				continue

			corner = IPC.Cal.map.get(split[0], None)

			if corner is None:
				print(f"WARNING: Discarding invalid calibration corner '{split[0]}'")
				continue

			try:
				heading = float(split[1]) # CW (from above) is positive
				pitch   = float(split[2])
				distance = int (split[3])
			except ValueError:
				print(f"WARNING: Discarding invalid floats {', '.join(split[1:])}")
				continue

			print(f"Calibrate {split[0]}: ({degrees(heading):+9.4f}, {degrees(pitch):+9.4f}), {distance:3d}")

			corner.dist = distance
			corner.chi = heading
			corner.psi = pitch
			IPC.Cal.calibrated.add(split[0])

			# TODO: ensure that this works for combinations of positive & negative values of gamma_L, gamma_R
			if len(IPC.Cal.calibrated) == len(IPC.Cal.map):
				# We can now calculate screen geometry

				# We need to account for screens viewed at an angle. This is hard.
				#
				# The problem is that screens viewed skews turn into irregular shapes. The heading of a particular point
				# on, say, the x-axis, depends on location of the edges at the top and bottom. If we are looking the
				# screen dead-on, then the top and bottom will have edges that line up laterally. If we are not, then
				# this is not the case. At the top edge, the x-position will be bounded by the headings of the top
				# corners. At the bottom edge, it's bounded by the bottom corners. In the middle, it depends - we need
				# to interpolate between the "top width" and "bottom width" of the screen, depending on our y-position.
				# But this problem also exists for the y-axis, naturally. So to accurately know our x-position, we need
				# to know our y-position first, and vice versa.
				#
				# So, for the time being, I will implement a hybrid method. We make a guess as to the approximate x-
				# position. There are different ways to do this. And different projection methods might better lend
				# themselves for this. For the time being I will just use Sines (angle-based) because that seems to
				# be more accurate generally. We will take an average of the corner headings to make this guess. X is
				# chosen for the guess because it is more likely that you will be viewing the screen from a side-slanted
				# angle (which does not cause difference in x-pos for same-sided corners) than that you are viewing a
				# screen from an extreme vertical angle.
				#
				# Then, we use the guess to calculate a more accurate y-axis position using the interpolation mentioned
				# above. Then, we use the more accurate y-axis position to calculate a new, more accurate x-position.
				#
				# Also, things are hard because straight lines on the surface of the screen are slanted by an angle.
				# We can calculate the slant angle using the edges, it *changes* across the screen. A screen viewed
				# symmetrically from below will have opposite slant angles on the left and right sides. We need to
				# interpolate between the edge slant angles.


				# Initial location calculations are done as arc-lengths. All angles.

				IPC.Cal.screen_top_arcwidth = IPC.Cal.RT.chi - IPC.Cal.LT.chi
				IPC.Cal.screen_top_archeight = IPC.Cal.RT.psi - IPC.Cal.LT.psi
				IPC.Cal.screen_top_arcslope = IPC.Cal.screen_top_archeight / IPC.Cal.screen_top_arcwidth

				IPC.Cal.screen_bottom_arcwidth = IPC.Cal.RB.chi - IPC.Cal.LB.chi
				IPC.Cal.screen_bottom_archeight = IPC.Cal.RB.psi - IPC.Cal.LB.psi
				IPC.Cal.screen_bottom_arcslope = IPC.Cal.screen_bottom_archeight / IPC.Cal.screen_bottom_arcwidth

				IPC.Cal.screen_left_archeight = IPC.Cal.LT.psi - IPC.Cal.LB.psi
				IPC.Cal.screen_left_arcwidth = IPC.Cal.LT.chi - IPC.Cal.LB.chi
				IPC.Cal.screen_left_chi_avg = avg(IPC.Cal.LT.chi, IPC.Cal.LB.chi)
				IPC.Cal.screen_left_arcslope = IPC.Cal.screen_left_archeight / IPC.Cal.screen_left_arcwidth
				# Use inverse slope (run/rise) for the edges to avoid precision losses for very steep sides
				IPC.Cal.screen_left_arcslope_inv = 1 / IPC.Cal.screen_left_arcslope

				IPC.Cal.screen_right_archeight = IPC.Cal.RT.psi - IPC.Cal.RB.psi
				IPC.Cal.screen_right_arcwidth = IPC.Cal.RT.chi - IPC.Cal.RB.chi
				IPC.Cal.screen_right_chi_avg = avg(IPC.Cal.RT.chi, IPC.Cal.RB.chi)
				IPC.Cal.screen_right_arcslope = IPC.Cal.screen_right_archeight / IPC.Cal.screen_right_arcwidth
				IPC.Cal.screen_right_arcslope_inv = 1 / IPC.Cal.screen_right_arcslope

				IPC.Cal.done = True

		elif data[0] == "~":
			split = data[1:].split(",")
			if len(split) != 3:
				print(f"WARNING: Discarding invalid attitude '{data[1:]}'")
				continue

			try: # angle constraining is now done on IMU
				heading = float(split[0])
				pitch   = float(split[1])
				distance = int (split[2])
			except ValueError: # I can't believe that this is the best way to do this
				print(f"WARNING: Discarding invalid floats {', '.join(split)}")
				continue

			if IPC.Cal.done:
				print(f"Attitude: {degrees(heading)}, {degrees(pitch)}, {distance = };")

				chi = heading
				psi = pitch
				# make initial x-guess. we then draw a line through this guess at the appropriate slope (which is
				# interpolated from the slope of the left and right screens)
				x_along = heading - IPC.Cal.screen_left_chi_avg

				# relative to left
				x_along_ratio = x_along / (IPC.Cal.screen_right_chi_avg - IPC.Cal.screen_left_chi_avg) # [0, 1]

				if x_along_ratio < 0:
					x_along_ratio = 0
					print("Adjusting negative X 2D guess")
				elif x_along_ratio > 1:
					x_along_ratio = 1
					print("Adjusting overhigh X 2D guess")

				print(f"    X: {x_along_ratio}, (L avg: {IPC.Cal.screen_left_chi_avg}, R avg: {IPC.Cal.screen_right_chi_avg})")


				# Next up, we find the y-coordinate. We need to create an imaginary vertical line on the screen at
				# our x-coordinate. The vertical line is slanted by the perspective. To properly calculate its
				# slant, we use the x-guess to interpolate between the slant at the left and right edges of the
				# screen. The horizontal slant is variable 'c'.

				c_l = IPC.Cal.screen_left_arcslope_inv
				c_r = IPC.Cal.screen_right_arcslope_inv
				c = c_l + x_along_ratio * (c_r - c_l) # slant at x_along_ratio

				# We calculate the intersection of this slanted line with the top and bottom of the screen
				m_t = IPC.Cal.screen_top_arcslope
				m_b = IPC.Cal.screen_bottom_arcslope

				x_mt = IPC.Cal.LT.chi
				y_mt = IPC.Cal.LT.psi

				x_mb = IPC.Cal.LB.chi
				y_mb = IPC.Cal.LB.psi
				# we need to find the intersection point of these two lines (eq. #2)
				# these are the heading-position of where the vertical line on the screen passing through our
				# x-coordinate intersects the edge of the screen

				top_int_chi = (c * y_mt - c * m_t * x_mt - c * psi + chi) / (1 - c * m_t)
				bot_int_chi = (c * y_mb - c * m_b * x_mb - c * psi + chi) / (1 - c * m_b)

				top_int_psi = y_mt + m_t * (top_int_chi - x_mt)
				bottom_int_psi = y_mb + m_b * (bot_int_chi - x_mb)

				# calculate the arc-distance of the vertical line we drew
				top_to_bottom_dist = sqrt((top_int_chi - bot_int_chi) ** 2 + (top_int_psi - bottom_int_psi) ** 2)
				# calculate the arc-distance from the point we are looking at to the top and bottom
				point_to_top_dist = sqrt((top_int_chi - chi) ** 2 + (top_int_psi - psi) ** 2)
				point_to_bottom_dist = sqrt((bot_int_chi - chi) ** 2 + (bottom_int_psi - psi) ** 2)

				# vertical_line_error = point_to_top_dist + point_to_bottom_dist - top_to_bottom_dist

				# vertical position as [0, 1]
				vertical_position_from_top = point_to_top_dist / top_to_bottom_dist
				vertical_position_from_bottom = point_to_bottom_dist / top_to_bottom_dist

				# vertical_position_error = vertical_position_from_top + vertical_position_from_bottom - 1

				# position with 0 at bottom and 1 at top
				vertical_position = vertical_position_from_bottom #avg(1 - vertical_position_from_top, vertical_position_from_bottom) # [0, 1]

				# Out of bounds on bottom
				if vertical_position_from_top > 1:
					vertical_position = 0
					print("Adjusting negative Y 2D distance")
				elif vertical_position > 1: # Out of bounds on top
					vertical_position = 1
					print("Adjusting overhigh Y 2D distance")

				print(f"    Y: {vertical_position}\n"
					  f"    Vertical line inv slope: {c}, top pitch: {top_int_psi}, bottom pitch: {bottom_int_psi}")

				# Now that we know the y-coordinate to good precision, we recalculate the x-coordinate using a
				# similar method: use the y to interpolate between the top and bottom slopes, then use that to
				# draw a horizontal line across the screen, and then calculate the intersection of that line with
				# the left and right edges of the screen.

				# horizontal screen slope at y-coordinate
				m = m_b + vertical_position * (m_t - m_b)

				del c # to prevent accidentally using it

				x_cl = IPC.Cal.LB.chi
				y_cl = IPC.Cal.LB.psi

				x_cr = IPC.Cal.RB.chi
				y_cr = IPC.Cal.RB.psi

				left_int_psi  = (m * x_cl - m * c_l * y_cl - m * chi + psi) / (1 - m * c_l)
				right_int_psi = (m * x_cr - m * c_r * y_cr - m * chi + psi) / (1 - m * c_r)

				left_int_chi  = x_cl + c_l * (left_int_psi - y_cl)
				right_int_chi = x_cr + c_r * (right_int_psi - y_cr)

				# calculate the arc-distance of the horizontal line
				left_to_right_dist = sqrt((right_int_chi - left_int_chi) ** 2 + (right_int_psi - left_int_psi) ** 2)
				# and the sections
				point_to_left_dist = sqrt((left_int_chi - chi) ** 2 + (left_int_psi - psi) ** 2)
				point_to_right_dist = sqrt((right_int_chi - chi) ** 2 + (right_int_psi - psi) ** 2)

				# horizontal_line_error = point_to_left_dist + point_to_right_dist - left_to_right_dist

				horizontal_position_from_left = point_to_left_dist / left_to_right_dist
				horizontal_position_from_right = point_to_right_dist / left_to_right_dist

				# horizontal_position_error = horizontal_position_from_left + horizontal_position_from_right - 1

				horizontal_position = horizontal_position_from_left #avg(horizontal_position_from_left, 1 - horizontal_position_from_right)

				if horizontal_position_from_right > 1:
					horizontal_position = 0
					print("Adjusting negative X 2D distance")
				elif horizontal_position > 1: # OOB Right
					horizontal_position = 1
					print("Adjusting overhigh X 2D distance")

				print(f"    X: {horizontal_position}\n"
					  f"    Horizontal line slope: {m}, left pitch: {left_int_psi}, right pitch: {right_int_psi}")

				IPC.draw_queue.put(pygame.Vector2(horizontal_position * 2 * DRAW_X_RADIUS, (1 - vertical_position) * 2 * DRAW_Y_RADIUS))
		else:
			print(f"WARNING: Discarding incomprehensible input '{data}'")


INVERSION_MASK_IMAGE = pygame.Surface((CURSOR_RADIUS, CURSOR_RADIUS), pygame.SRCALPHA)
pygame.draw.circle(INVERSION_MASK_IMAGE, (255, 255, 255), INVERSION_MASK_IMAGE.get_rect().center, INVERSION_MASK_IMAGE.get_width() // 2)
INVERSION_MASK = pygame.mask.from_surface(INVERSION_MASK_IMAGE).to_surface(setcolor=(255, 255, 255, 255), unsetcolor=(0, 0, 0, 0))

def draw_frame(screen, draw_surface):
	"""
	Draws one frame to the screen. This method should never block.
	"""

	# handle canvas reset
	if IPC.Signal.reset_canvas:
		IPC.Signal.reset_canvas = False
		draw_surface.fill("white")

	# Initially I wrote this to block, but we can't block draw thread because then
	# the screen won't refresh. So we have to poll queue
	while IPC.draw_queue.qsize():
		draw_pos = IPC.draw_queue.get()
		if IPC.Pen.should_draw:
			if IPC.Pen.interpolate and IPC.Settings.LAST_DRAW_LOCATION:
				# Interpolate by drawing circles along the line connecting the two points
				posx, posy = IPC.Settings.LAST_DRAW_LOCATION

				deltax = draw_pos[0] - posx
				deltay = draw_pos[1] - posy

				interpolate_length = sqrt(deltax * deltax + deltay * deltay)
				# interpolation factor chosen arbitrarily for smoothness
				interpolation_count = int(interpolate_length * 5 / IPC.Pen.radius)

				if interpolation_count > 0:
					dx = deltax / interpolation_count
					dy = deltay / interpolation_count

					for i in range(interpolation_count):
						pygame.draw.circle(draw_surface, IPC.Pen.color, (posx, posy), IPC.Pen.radius)
						posx += dx
						posy += dy

			pygame.draw.circle(draw_surface, IPC.Pen.color, draw_pos, IPC.Pen.radius)

		IPC.Settings.LAST_DRAW_LOCATION = draw_pos


	# Render the draw surface
	transformed_draw_surf = pygame.transform.scale(draw_surface, IPC.Settings.SCREEN_SIZE)
	screen.blit(transformed_draw_surf, (0, 0))

	# Render the cursor as a circle that inverts an area on the screen
	if IPC.Settings.LAST_DRAW_LOCATION:
		cursor_loc = (
			IPC.Settings.LAST_DRAW_LOCATION[0] * IPC.Settings.SCREEN_SIZE[0] / (2 * DRAW_X_RADIUS),
			IPC.Settings.LAST_DRAW_LOCATION[1] * IPC.Settings.SCREEN_SIZE[1] / (2 * DRAW_Y_RADIUS)
		)

		# https://stackoverflow.com/questions/78532738#78534477
		cursor_rect_area = pygame.Rect(cursor_loc, (0, 0)).inflate(INVERSION_MASK_IMAGE.get_size())
		area_rect = pygame.Rect((cursor_rect_area.x, cursor_rect_area.y), INVERSION_MASK.get_size())
		clip_rect = area_rect.clip(transformed_draw_surf.get_rect())
		area_inverted = INVERSION_MASK.copy()
		area_inverted.blit(transformed_draw_surf.subsurface(clip_rect), (clip_rect.x - area_rect.x, clip_rect.y - area_rect.y), special_flags = pygame.BLEND_SUB)

		screen.blit(area_inverted, cursor_rect_area)

	# text_surface = font.render(IPC.last_attitude_data, True, "black") # True -> antialias
	# screen.blit(text_surface, (0, 0))

	pygame.display.flip()

# Continually scans stdin and reads data into `draw_queue`
INPUT_LOOP_JOB = Thread(target=input_loop, name="Read_STDIN", daemon=True)

def main(): # block until completion
	# INIT
	pygame.init()
	INPUT_LOOP_JOB.start()
	clock = pygame.time.Clock()

	if DISABLE_GRAPHICS:
		print("RUNNING HEADLESS, YOU PROBABLY DON'T WANT TO DO THIS")
		# noinspection PyBroadException
		try:
			while IPC.Signal.run: clock.tick(30)
			IPC.Signal.fetch_input = False
		except: return

	# fonts have been broken in pygame for a year bruh
	# pygame.font.init()
	# font = pygame.font.SysFont("Hack", 30)

	screen = pygame.display.set_mode(IPC.Settings.SCREEN_SIZE, pygame.RESIZABLE)
	screen.fill("white")

	# We have the screen, and two surfaces. The draw surface is transformed into
	# screen space and copied onto the screen. The cursor is rendered atop that.


	draw_surface = pygame.surface.Surface((DRAW_X_RADIUS * 2, DRAW_Y_RADIUS * 2))
	draw_surface.fill("white")

	while IPC.Signal.run:
		for event in pygame.event.get():
			if event.type == pygame.QUIT:
				IPC.Signal.run = False
			if event.type == pygame.KEYDOWN:
				if event.key == pygame.K_ESCAPE or event.key == pygame.K_q:
					IPC.Signal.run = False
				elif event.key == pygame.K_d:
					IPC.Pen.should_draw = not IPC.Pen.should_draw
				elif event.key == pygame.K_r or event.key == pygame.K_c:
					IPC.Signal.reset_canvas = True
				elif event.key == pygame.K_i:
					IPC.Pen.interpolate = not IPC.Pen.interpolate
				elif event.key == pygame.K_UP:
					IPC.Pen.radius += 1
				elif event.key == pygame.K_DOWN and IPC.Pen.radius > 1:
					IPC.Pen.radius -= 1

			if event.type == pygame.VIDEORESIZE: # user dragged corner or something
				print(f"Resizing to {event.w}x{event.h}")
				IPC.Settings.SCREEN_SIZE = (event.w, event.h)
				pygame.display.set_mode(IPC.Settings.SCREEN_SIZE, pygame.RESIZABLE)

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
