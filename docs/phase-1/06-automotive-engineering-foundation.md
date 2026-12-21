# 06 — Automotive Engineering Foundation

## How to read this document
Each principle is tagged:
- **[PE]** publicly documented engineering knowledge (textbook or established literature),
- **[CO]** community observation about a specific game,
- **[EA]** engineering assumption made for this project, to be tested,
- **[UH]** unverified hypothesis.

Equations are the standard forms from the cited textbooks [R24]–[R25]. They describe real vehicles. They are **not** verified descriptions of Forza's simulation.

## Core principles and their relevance to Forza controls

### 1. Tire load sensitivity [PE]
Tire lateral force does not scale linearly with load. Heavier loads give less force per unit of load [R24]. This is the basis for load transfer effects: a car that moves load to the outside tires can lose total grip in a corner.
- **Forza link:** not directly exposed. It acts inside the game's tire model. Effects show up through ARB, spring, and damper changes.
- **Model use:** a model needs a load-sensitive tire term to predict understeer changes from load transfer. Without measured tire data, we use a documented default and mark it as an assumption [EA].

### 2. Lateral load transfer and roll stiffness [PE]
Lateral load transfer at an axle is proportional to the lateral acceleration and the roll-stiffness share of that axle. Gillespie gives roll stiffness of an axle from spring rate `Ks` and track width `s`: `K_phi = 0.5 * Ks * s^2` for the usual two-spring axle [R25].
- **Forza link:** ARBs, spring rates, and track width. Forza's ARB and spring controls change roll-stiffness distribution. Their numeric scale is not verified [U].
- **Model use:** roll-stiffness distribution (front share) is a primary input to the balance estimate. The scale in Forza is abstract, so the model must calibrate it empirically [EA].

### 3. Understeer gradient [PE]
The understeer gradient `K` is the steady-state measure of balance. For a two-axle vehicle, K is a difference of axle load-to-cornering-stiffness ratios: `K = W_f/C_af - W_r/C_ar`, with corrections for roll steer, camber, and load transfer [R25].
- **Forza link:** balance sliders are described as "entry" and "exit" balance [R2]. Steady-state K is only one part of that. Entry and exit behavior involve transients.
- **Model use:** the estimate of steady balance. Entry and exit need a separate transient term [EA].

### 4. Weight distribution and center of gravity [PE]
Static front weight fraction sets baseline understeer tendency. Lowering the CG reduces load transfer per unit lateral acceleration.
- **Forza link:** weight distribution is a vehicle input in ForzaTune Pro [R3] and in our data model (requires verified source). The developer's guide says to lower front springs and raise rear springs when front weight drops [R1] — **[CO]** (vendor guidance, not verified).
- **Model use:** distribution is an input; CG height is not verified for any Forza car and is excluded from the baseline until measured [U].

### 5. Camber, toe, and caster [PE]
Negative camber on the loaded tire increases cornering force up to a point. Toe trades straight-line stability against turn-in response. Caster affects steering self-alignment and camber gain.
- **Forza link:** camber, toe, caster are exposed [R10], [R16]. Ranges and units unverified.
- **Model use:** camber is a grip lever; toe is a stability lever. Community advice (cars without full race weight reduction need lower camber, higher caster, and stiffer ARBs) is **[CO]** [R26].

### 6. Spring rates and ride height [PE]
Springs set body and wheel motion. Stiffer springs increase load-transfer rate and reduce body motion; softer springs increase compliance on bumps. Ride height changes the roll center and CG relative to the ground.
- **Forza link:** front and rear spring rates and ride height [R10], [R11].
- **Model use:** spring ratio front/rear is a balance lever. Community advice is to keep front and rear heights level [R27] or rear higher [R30] — **[CO]**.

### 7. Dampers (bump and rebound) [PE]
Rebound controls how fast the spring returns after compression; bump controls compression speed. Too soft rebound can cause oversteer on entry and poor directional response; too stiff rebound can cause understeer on entry [R27] — **[CO]**, consistent with [PE] damper theory [R24].
- **Forza link:** rebound and bump per axle [R10], [R11].
- **Model use:** dampers match spring rates; damping ratio is a function of spring and damper stiffness [EA].

### 8. Anti-roll bars [PE]
ARBs add roll stiffness to an axle without adding ride stiffness in heave. Stiffer front ARB shifts balance toward understeer; stiffer rear ARB shifts it toward oversteer [R28], [R29] — **[CO]**, consistent with the roll-stiffness distribution principle [R25].
- **Forza link:** front and rear ARB [R10], [R11].
- **Model use:** the ARB distribution is the most direct lever in the baseline. Its numeric effect must be calibrated [EA].

### 9. Aerodynamics: drag and downforce [PE]
Drag grows with the square of speed and reduces top speed. Downforce adds vertical load (more tire force at speed) and adds drag.
- **Forza link:** front and rear downforce [R10]; FH6 per-car aero [R13].
- **Model use:** aero trades top speed for cornering grip. Forza's coefficient values are unknown [U]. The model uses relative, calibrated effects only.

### 10. Brake balance and pressure [PE]
Brake balance sets the front/rear force split. Too much rear brake causes rear lock under braking; too much front causes understeer on entry.
- **Forza link:** brake balance and pressure [R10].
- **Model use:** balance should follow weight transfer under braking: as deceleration increases, front load rises. Brake pressure sets peak deceleration, limited by tire grip [PE].

### 11. Differential behavior [PE]
A limited-slip differential locks the two driven wheels partially. Acceleration lock adds rear drive stability under power and can cause understeer on exit if too high (on a front-drive car) or oversteer on exit (on a rear-drive car, when the throttle is applied hard). Deceleration lock affects behavior when lifting off or braking.
- **Forza link:** accel and decel lock per drivetrain [R16]; AWD front/rear split [R21].
- **Model use:** differential settings are an exit-behavior lever. Effects depend on drivetrain [CO] and need in-game validation.

### 12. AWD torque split (center balance) [PE]
AWD torque split changes the balance between axles under power and affects stability.
- **Forza link:** AWD front/rear sections [R21]; FM AWD center behavior unverified.
- **Model use:** exists as a parameter only after validation.

### 13. Gearing, power delivery, and speed [PE]
Final drive and gear ratios set how engine torque reaches the road. Shorter gears raise acceleration and lower top speed. Even gear spacing across the power band keeps the engine in its torque range [PE].
- **Forza link:** final drive and individual gears [R10], [R16]. Community: "lengthen for speed, shorten for acceleration" [R16].
- **Model use:** given a power curve and top speed target, gear ratios follow from the wheel-speed relation `v = omega * r / (ratio_final * ratio_gear)`. Inputs needed: power curve, tire radius (per axle), redline, shift points. These are not verified for Forza [U].
- **Requirement:** front and rear tire radii can differ; the app must accept them separately [CO: a reviewer reports the reverse for ForzaTune Pro].

### 14. Oversteer and understeer [PE]
Understeer: the front axle loses grip first and the car runs wide. Oversteer: the rear loses grip first and the car rotates past the intended line. Both are balance problems.
- **Model use:** diagnosis must map symptoms (entry understeer, exit oversteer, etc.) to balance changes, using the entry/mid/exit phases [PE]. Phase boundaries must be defined per test route [EA].

### 15. Entry, mid-corner, and exit behavior [PE]
Entry depends on brake and rotation (damper and ARB response); mid-corner depends on steady balance; exit depends on throttle, differential, and rear grip.
- **Model use:** tune outputs must be labeled by phase. Diagnosis is phase-specific.

### 16. Traction loss and braking stability [PE]
Traction loss happens when slip exceeds the peak of the tire's force curve. Braking stability depends on brake balance, weight transfer, and ABS or stability assistance.
- **Forza link:** assists are a user setting; their effect on the baseline is unknown [U]. Tests must record assist settings.

## Where the conventional model fits, and where it doesn't
- **Fits:** axle balance, roll-stiffness distribution, weight transfer, gearing arithmetic, aero drag-speed tradeoffs. These can be encoded as formulas with calibrated constants.
- **Does not fit without calibration:** Forza's tire model, damper curves, aero coefficients, assists, surface effects, and the abstract slider scales (ARB 1–65 [R22]). These must be measured in-game.
- **Does not fit at all in Phase 1:** driver preference, track layout beyond corner types, and tire temperature dynamics.

## Research-backed approach to a Forza-specific model
1. Encode the conventional relations (balance, roll distribution, gearing) as the **structure** of the model. These are [PE].
2. Map each Forza control to a structural parameter, with its unit and range, and mark each mapping as verified, assumed, or unknown.
3. Calibrate the unknown scales through the range probing and behavior tests in `08-optimization-and-validation.md`.
4. Publish each calibration with the test data it came from. Never present a calibrated value as a physical constant.

## Limitations to state publicly
- Real-world formulas alone cannot guarantee an optimal Forza tune.
- Forza's physics version can change. Every calibration is tied to a game version.
