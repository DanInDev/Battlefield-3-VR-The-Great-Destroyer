# Seat rooms: the head never through a vehicle's glass or metal

`src/seatroom.h` (the rule), `src/seatroomtables.h` (the measured rooms), `src/seatroomrun.cpp` (the game's side), `src/seatroomwords.h` (weapon.txt "seatroom", "seatroomlog"),
`tools/seatroommake.cpp` (makes and checks a room), `tools/seatroomtest.cpp` (the rule offline).

## What was wrong (2026-12-22)

In the back seat of Going Hunting's jet the head moved the eye 20 cm one to one and up to 30 in every direction, whatever was there. The canopy's glass is 14.8 cm over the seat's own
eye. So looking up from a seat a little too high the near plane cut the canopy open, and standing up put the eye outside the jet.

## How a room is measured

1. The vehicle's own mesh out of the game's files: `tools/meshtris.py` writes its triangles (`mesh.tri`: nine floats, the section, the part). The jet: `vehicles/f18_sp03/f16_sp_ride_mesh`, its
   canopy (part 2, hinged at y 1.209, z 1.454) added at every 4 degrees of its opening, 0 to 44, so one room is right with the canopy open, moving and closed. Left out: section 24 (the
   helmet's sight, drawn on the visor) and 25 (the shadow's own copy).
2. The seat's own eye: the seat's camera in the vehicle's blueprint (the jet's back seat: 0, 1.47, 3.17 in the mesh's frame, y up, z the nose).
3. `seatroommake make`: flat walls are laid about the seat till every triangle within reach is WHOLLY behind one of them by 10 cm or more. A place inside all of the walls is then at least
   10 cm from every triangle there is: that is a proof, not a sampling. Among many random layings the one with the most room round the seat is kept.

The jet's back seat: 37 walls. From the seat's eye the eye may go 15 cm right, 16 left, 5 up, 40 down, 28 ahead, 22 back.

## The rule

`Hold`: the head's place, or if that isn't inside the nearest place that is, with a way down counted 0.4 of one aside (the canopy is round: by the plain nearest place a head pressed up
under its top stood still sideways too). The walls are asked at 8 depths over 2.4 cm and the answers' middle taken: slower and slower, no knock. Both eyes count, each at its own place,
and the four corners of the near plane (6 cm ahead, 12.7 cm from the eye in a wide picture): with those on the glass 10 cm from the eye isn't enough.

It is a plain function of where the head is: nothing kept from the frame before, so no drift, and the head back is the picture back. The horizon doesn't swim: only the eye's place is
held, never its turn; past the room the jet goes along with him.

Measured (seatroomtest, the jet): a millimetre of the head is 1.3 mm of the picture at the most; half a degree of the head's turn, held against the glass, moves the eye 0.04 mm in the
middle of the cases, under 0.8 in 99 of 100, and 3.9 at the very worst (pressed into the narrow top corner of the canopy, where turning brings the other eye to the glass).

`seatroomtest` (the rule), `seatroommake check` (random heads up to 60 cm out, every look, against the mesh itself; pictures of 90 to 116 degrees): the numbers are in their output.

An earlier try, a table of distances over directions, leapt up to 32 cm between two directions beside a corner of the frame: thrown away for the walls.

## The other seats (measured 2026-12-23)

| seat | nearest thing to its eye | what holds the head |
|---|---|---|
| the tank's sight (Thunder Run, Fear No Evil: 0.895, 2.085, 1.927 on the turret) | 28 cm, a corner of the roof's armour behind, right and below | its own room (`kTankSight`), up to 40 cm each way; its slanted wall 4 cm nearer than measured, for a tipped tank (the picture's frame is level) |
| the tank's roof gun, the Humvee's gun, the pick-up truck's gun | the gun: 41, 37 and 28 cm; the hull under him 57 and 73 cm (the truck's bed 161) | `src/gunroom.h`: walls made each picture, one before each of the gun's two boxes, one over the hull |
| inside the turret (Fear No Evil) | 31 cm, straight up | headmove.h's own limits: 18 cm up at the most, so 13 left. The screen's own distance isn't known |
| the cars and the Humvee ridden in scripted scenes | not known: the mod reads no transform of those vehicles, so there is nothing to measure from | headmove.h's limits for scripted cameras (15 cm) |
| the jet's pod | the picture is a camera's, no seat | nothing needed |

The gun turns before the gunner, so its walls can't be fixed. The game's own camera is fixed on the gun, so the gun's boxes (from the vehicles' meshes) lie at one place from that camera;
each wall is flat, through the box's nearest place to the head, square to the way there: all of the box is behind it wherever it's laid from, and laid from where the head is it
leaves the way past the gun open (32 cm aside and 25 ahead at the truck's gun, 17 cm clear of it: he gets there). A head on its way into the gun is met 16 cm before it, coming from behind
along the gun. The gun swung into his face pushes the picture's eyes back, at 1.4 m a second at the most for a gun turning 60 degrees a second.

Whose boxes: by the vehicle's own mesh name (`gunroom::OfVehicle`, `roofrun::Vehicle`), so each gun told in `roofgun.h` has its own; one not measured has no room rather than another's.
A gun that `roofgun.h` doesn't tell and `mountgun 0` leaves the game's has no room: there the picture is the game's camera on the gun.

`seatroomtest` "gun ...": 40000 heads at each gun, turned up to 75 degrees and tilted 30: the eyes 11.2 cm from gun and hull at the least, nothing taken of a head 20 cm clear of them.
"swing ...": the gun swung past a still head.

Against the vehicles' whole meshes (the gun straight ahead, 3000 heads with every look at each): at the Humvee's and the truck's gun nothing of either comes nearer than 10 cm
(10.4 a part of the roof under him, 13.5 the truck's gun). At the tank's the hatch's open lid behind the gunner (its part 7) was gone into by a head
crouched and leant back: a slanted wall before it now (`Gun::lid`).

Through the tank's magnified sight the head's move is let through as much smaller as it was handed in.
