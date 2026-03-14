import pygame, serial, sys, time
from math import *
from queue import Queue, Empty as EmptyException
from threading import Thread
from enum import Enum

SCREEN_SIZE = (800, 800) # default screen size doesn't matter to me because I tile
DRAW_X_RADIUS = 400 # bounds of draw commands; maximum is +- this
DRAW_Y_RADIUS = 400
CURSOR_RADIUS = 24 # SCREEN PIXELS
INPUT_STREAM = sys.stdin
ProjectionMethod = Enum("ProjectionMethod", ("EdgeCosLaw", "EdgeSinLaw", "CenterOffset", "TwoDimensional"))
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

	class Settings:
		projection_method = ProjectionMethod.TwoDimensional

	class Pen:
		should_draw = False
		color = pygame.Color("#000000")
		radius = 10
		interpolate = False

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
			print(f"Ignoring input error_sas {exc}")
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
				IPC.Pen.color = pygame.Color(data[5:])
			except ValueError:
				print(f"WARNING: Invalid color '{data[5:]}'")
		elif data.startswith("WEIGHT"):
			print("Received command WEIGHT")
			try:
				IPC.Pen.radius = int(data[6:])
			except ValueError:
				print(f"WARNING: Invalid number '{data[6:]}'")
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
				# Also, thing are hard because straight lines on the surface of the screen are slanted by an angle.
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

				IPC.Cal.screen_right_archeight = IPC.Cal.RT.psi - IPC.Cal.RB.psi
				IPC.Cal.screen_right_arcwidth = IPC.Cal.RT.chi - IPC.Cal.RB.chi
				IPC.Cal.screen_right_chi_avg = avg(IPC.Cal.RT.chi, IPC.Cal.RB.chi)
				IPC.Cal.screen_right_arcslope = IPC.Cal.screen_right_archeight / IPC.Cal.screen_right_arcwidth
				# the averages are needed for the initial x-approximation


				# TODO: 2D algorithm doesn't require this currently. So do we keep it? breaks sometimes in 2D now.
				gamma_lt = IPC.Cal.LT.chi # typically negative
				gamma_rt = IPC.Cal.RT.chi # typically positive
				screen_top_arcwidth = abs(gamma_rt - gamma_lt)
				d_lt = IPC.Cal.LT.dist
				d_rt = IPC.Cal.RT.dist
				screen_top_width = sqrt(d_lt * d_lt + d_rt * d_rt - 2 * d_lt * d_rt * cos(screen_top_arcwidth))

				los = screen_top_width / sin(screen_top_arcwidth)
				try:
					alpha_r = asin(d_lt / los)
					# We measure alpha from the "negative side" (side with a lower heading) of the projected ray
					# So for the left side of the triangle we calculate its supplement (the angle "inside" the tri)
					alpha_l_sup = asin(d_rt / los)
				except ValueError:
					print(f"WARNING: Unable to calculate alpha_l and alpha_r (got asin({d_lt / los}), asin({d_rt / los}))\n"
						  f"    g_lt = {degrees(gamma_lt)}, g_rt = {degrees(gamma_rt)}, {los = }, {d_lt = }, {d_rt = }"
						  f"    screen_top_arcwidth = {degrees(screen_top_arcwidth)}, {screen_top_width = }\n"
						  f"Please recalibrate.")
					IPC.Cal.calibrated.clear()
					continue

				# The angle that would be made with the screen from a 0 degree projected ray
				# alpha_z = abs(gamma_rt) + alpha_r
				beta = pi/2 - gamma_rt - alpha_r

				# calculate distance from device to center of screen, using left side params
				center_distance_by_l = sqrt(screen_top_width * screen_top_width / 4 + d_lt * d_lt - screen_top_width * d_lt * cos(alpha_l_sup))
				# with right side
				center_distance_by_r = sqrt(screen_top_width * screen_top_width / 4 + d_rt * d_rt - screen_top_width * d_rt * cos(alpha_r))

				center_distance_error = center_distance_by_l - center_distance_by_r
				center_distance = (center_distance_by_r + center_distance_by_l) / 2

				# calculate screen center incidence angle using left measurements
				try:
					alpha_center = acos((screen_top_width * screen_top_width / 4 + center_distance * center_distance - d_lt * d_lt) / (screen_top_width * d_lt))
					alpha_center_sup = acos((screen_top_width * screen_top_width / 4 + center_distance * center_distance - d_rt * d_rt) / (screen_top_width * d_rt))
				except ValueError:
					print(f"WARNING: Unable to calculate alpha_c (got acos({(screen_top_width * screen_top_width / 4 + center_distance * center_distance - d_lt * d_lt) / (screen_top_width * d_lt)}),"
						  f"acos({(screen_top_width * screen_top_width / 4 + center_distance * center_distance - d_rt * d_rt) / (screen_top_width * d_rt)}))\n"
						  f"    beta = {degrees(beta)}, {screen_top_width = }, {center_distance = }, {d_lt = }, {d_rt = }"
						  f"Please recalibrate.")
					IPC.Cal.calibrated.clear()
					continue

				alpha_center_error = alpha_center + alpha_center_sup - pi
				alpha_center_avg = (alpha_center + pi - alpha_center_sup) / 2

				# calculate screen center heading
				center_angle_from_l = pi - alpha_l_sup - alpha_center_avg
				center_angle_from_r = pi - alpha_r - (pi - alpha_center_avg)
				center_heading_by_l = gamma_lt + center_angle_from_l
				center_heading_by_r = gamma_rt - center_angle_from_r

				center_avg = (center_heading_by_r + center_heading_by_l) / 2
				center_error = center_heading_by_l - center_heading_by_r

				IPC.Cal.beta_l = beta
				IPC.Cal.screen_width = screen_top_width
				IPC.Cal.alpha_center = alpha_center_avg
				IPC.Cal.center_distance = center_distance
				IPC.Cal.center_heading_angle = center_avg

				print(f"""Calibrated.
	width  = {screen_top_width}
	gamma  = {degrees(screen_top_arcwidth)}
	a_l    = {degrees(pi - alpha_l_sup)}
	a_r    = {degrees(alpha_r)}
	d_c    = {center_distance}, err = {center_distance_error}
	alpha_c= {degrees(alpha_center_avg)}, err = {degrees(alpha_center_error)}
	center = {degrees(center_avg)}, err = {degrees(center_error)}
	beta   = {degrees(beta)}""")

				# Calculate individual corner geometry:
				IPC.Cal.LT.alpha_lat = pi - alpha_l_sup

				# law of sines to calculate length of the sides of the screen relative to the 0-degree
				# intersection point. could be negative if 0-deg heading does not intersect the screen
				# los = IPC.Cal.LT.dist / math.sin(alpha_z)

				# signed distance from the origin along the screen, in units
				# IPC.Cal.LT.lat = los * math.sin(IPC.Cal.LT.hangle) # typically negative

				IPC.Cal.RT.alpha_lat = alpha_r
				# los = IPC.Cal.RT.dist / math.sin(pi - alpha_z)
				# IPC.Cal.RT.lat = los * math.sin(IPC.Cal.RT.hangle) # typically positive

				print(f"LT: a = {degrees(IPC.Cal.LT.alpha_lat)}\n"
					  f"RT: a = {degrees(IPC.Cal.RT.alpha_lat)}")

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
				theta_l = heading - IPC.Cal.LT.chi
				theta_r = IPC.Cal.RT.chi - heading

				# distance from device to edge of screen
				lt_dist = IPC.Cal.LT.dist
				rt_dist = IPC.Cal.RT.dist

				print(f"Attitude: {degrees(heading)}, {degrees(pitch)}, {distance = };")

				if IPC.Settings.projection_method == ProjectionMethod.TwoDimensional:
					chi = heading
					psi = pitch
					# make initial x-guess. we then draw a line through this guess at the appropriate slope (which is
					# interpolated from the slope of the left and right screens)
					x_along = heading - IPC.Cal.screen_left_chi_avg

					# calculate the perspective-shifted slope of a vertical line at the x-coordinate. we assume the
					# x-coordinate to be in the center of the screen because that's the best we can do. see eq. #1
					base_slope = IPC.Cal.screen_left_arcslope
					end_slope = IPC.Cal.screen_right_arcslope

					# relative to left
					x_along_ratio = x_along / (IPC.Cal.screen_right_chi_avg - IPC.Cal.screen_left_chi_avg) # [0, 1]

					if x_along_ratio < 0:
						x_along_ratio = 0
						print("Adjusting negative X 2D distance")
					elif x_along_ratio > 1:
						x_along_ratio = 1
						print("Adjusting overhigh X 2D distance")


					# vertical slope at x
					s_v = base_slope + x_along_ratio * (end_slope - base_slope)
					# slope of the top of the screen
					s_t = IPC.Cal.screen_top_arcslope
					s_b = IPC.Cal.screen_bottom_arcslope
					# we need to find the intersection point of these two lines (eq. #1)
					# these are the heading-position of where the vertical line on the screen passing through our
					# x-coordinate intersects the edge of the screen
					top_int_chi = (s_v * chi - s_t * IPC.Cal.LT.chi + IPC.Cal.LT.psi - psi) / (s_v - s_t)
					bottom_int_chi = (s_v * chi - s_b * IPC.Cal.LB.chi + IPC.Cal.LB.psi - psi) / (s_v - s_b)

					top_int_psi = IPC.Cal.LT.psi + s_t * (top_int_chi - IPC.Cal.LT.chi) # eq. 1a
					bottom_int_psi = IPC.Cal.LB.psi + s_b * (bottom_int_chi - IPC.Cal.LB.chi)

					# calculate the arc-distance of the vertical line we drew
					top_to_bottom_dist = sqrt((top_int_chi - bottom_int_chi) ** 2 + (top_int_psi - bottom_int_psi) ** 2)
					# calculate the arc-distance from the point we are looking at to the top and bottom
					point_to_top_dist = sqrt((top_int_chi - chi) ** 2 + (top_int_psi - psi) ** 2)
					point_to_bottom_dist = sqrt((bottom_int_chi - chi) ** 2 + (bottom_int_psi - psi) ** 2)

					vertical_line_error = point_to_top_dist + point_to_bottom_dist - top_to_bottom_dist

					# vertical position as [0, 1]
					vertical_position_from_top = point_to_top_dist / top_to_bottom_dist
					vertical_position_from_bottom = point_to_bottom_dist / top_to_bottom_dist

					vertical_position_error = vertical_position_from_top + vertical_position_from_bottom - 1

					# relative to top
					vertical_position = avg(vertical_position_from_top, 1 - vertical_position_from_bottom) # [0, 1]

					if vertical_position < 0:
						vertical_position = 0
						print("Adjusting negative Y 2D distance")
					elif vertical_position > 1:
						vertical_position = 1
						print("Adjusting overhigh Y 2D distance")

					# TODO: higher-accuracy x-coordinate calculation using high-accuracy y-coordinate calculation

					print(f"    X: {x_along_ratio}, (L avg: {IPC.Cal.screen_left_chi_avg}, R avg: {IPC.Cal.screen_right_chi_avg})\n"
						  f"    Y: {vertical_position}, err = {vertical_position_error}, vline err = {vertical_line_error}\n"
						  f"    Vertical line slope: {s_v}, top pitch: {top_int_psi}, bottom pitch: {bottom_int_psi}")

					IPC.draw_queue.put(pygame.Vector2(x_along_ratio * 2 * DRAW_X_RADIUS, vertical_position * 2 * DRAW_Y_RADIUS))
				# calculate planar distance from respective edge to point on screen, scaled by overall width; [0, 1]
				elif IPC.Settings.projection_method == ProjectionMethod.EdgeCosLaw:
					dist_l_sas = sqrt(lt_dist * lt_dist + distance * distance - 2 * lt_dist * distance * cos(theta_l)) / IPC.Cal.screen_width
					dist_r_sas = sqrt(rt_dist * rt_dist + distance * distance - 2 * rt_dist * distance * cos(theta_r)) / IPC.Cal.screen_width
					error_sas = dist_l_sas + dist_r_sas - 1

					adjusted_dist_sas = dist_l_sas / (error_sas + 1)

					if adjusted_dist_sas < 0:
						print("Adjusting negative X EdgeCosLaw distance")
						adjusted_dist_sas = 0
					elif adjusted_dist_sas > 1:
						print("Adjusting overhigh X EdgeCosLaw distance")
						adjusted_dist_sas = 1

					distance = adjusted_dist_sas # left edge distance
					print(f"    {dist_l_sas = }, {dist_r_sas = }, {error_sas = }, {adjusted_dist_sas = }")

					IPC.draw_queue.put(pygame.Vector2(distance * 2 * DRAW_X_RADIUS, DRAW_Y_RADIUS))
				elif IPC.Settings.projection_method == ProjectionMethod.EdgeSinLaw:
					# scaled distance instead calculated by law of sines
					dist_l_aas = sin(theta_l) / sin(pi - IPC.Cal.LT.alpha_lat) * distance / IPC.Cal.screen_width
					dist_r_aas = sin(theta_r) / sin(IPC.Cal.RT.alpha_lat) * distance / IPC.Cal.screen_width
					error_aas = dist_l_aas + dist_r_aas - 1

					adjusted_dist_aas = dist_l_aas / (error_aas + 1)

					if adjusted_dist_aas < 0:
						print("Adjusting negative X EdgeSinLaw distance")
						adjusted_dist_aas = 0
					elif adjusted_dist_aas > 1:
						print("Adjusting overhigh X EdgeSinLaw distance")
						adjusted_dist_aas = 1

					distance = adjusted_dist_aas # left edge distance
					print(f"    {dist_l_aas = }, {dist_r_aas = }, {error_aas = }, {adjusted_dist_aas = }")
					IPC.draw_queue.put(pygame.Vector2(distance * 2 * DRAW_X_RADIUS, DRAW_Y_RADIUS))
				elif IPC.Settings.projection_method == ProjectionMethod.CenterOffset: # this method sucks actually
					relative_angle = heading - IPC.Cal.center_heading_angle
					center_d = IPC.Cal.center_distance
					relative_planar_dist_from_center = copysign(
						sqrt(distance * distance + center_d * center_d - 2 * distance * center_d * cos(relative_angle))
							/ (IPC.Cal.screen_width / 2), # todo maybe replace with left, right planar distance if calculated
						relative_angle
					)
					
					IPC.draw_queue.put(transform_draw_coord(relative_planar_dist_from_center * DRAW_X_RADIUS, 0))
					
					"""
					# gamma, delta, and alpha are the angles of the triangle that traces the line
					# projected out of the sensor, the line from the sensor to the center of the
					# screen, and the section of screen subtended by the two.

					# angle relative to our defined 0-point
					gamma = heading
					# the third angle
					delta = pi / 2 - IPC.Cal.beta_l
					# screen incidence angle of pointer
					alpha = pi / 2 + IPC.Cal.beta_l - gamma

					# law of sines
					los = distance / math.sin(delta)

					d_z = los * math.sin(alpha)

					# positive or negative distance away from the origin along the screen, in units
					lateral_dist = los * math.sin(gamma)

					screen_radius = (abs(IPC.Cal.LT.lat) + abs(IPC.Cal.RT.lat)) / 2

					ratio_along = lateral_dist / screen_radius
					x_draw_domain = DRAW_X_RADIUS * ratio_along

					IPC.draw_queue.put(transform_draw_coord(x_draw_domain, 0))
					print(f"T = {lateral_dist:3.0f}, d_z = {d_z:3.0f}, alpha = {math.degrees(alpha):+9.4f}; "
						+ f"X = {x_draw_domain}")
					"""
				else: print(f"WARNING: unknown projection method {IPC.Settings.projection_method}")

		else:
			print(f"WARNING: Discarding incomprehensible input '{data}'")

# Continually scans stdin and reads data into `draw_queue`
input_loop_job = Thread(target=input_loop, name="Read_STDIN", daemon=True)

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

			if LAST_DRAW_LOCATION:
				pygame.draw.line(draw_surface, IPC.Pen.color,
                     LAST_DRAW_LOCATION, draw_pos, max(1, int(IPC.Pen.radius * 2)))

			if IPC.Pen.interpolate and LAST_DRAW_LOCATION:
				# Interpolate by drawing circles along the line connecting the two points
				posx, posy = LAST_DRAW_LOCATION

				deltax = draw_pos[0] - posx
				deltay = draw_pos[1] - posy

				interpolate_length = sqrt(deltax * deltax + deltay * deltay)
				# 1.5 chosen arbitrarily for smoothness; I don't know why the int call is needed
				interpolation_count = int(interpolate_length * 5 // IPC.Pen.radius)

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
	input_loop_job.start()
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

	screen = pygame.display.set_mode(SCREEN_SIZE, pygame.RESIZABLE)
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
