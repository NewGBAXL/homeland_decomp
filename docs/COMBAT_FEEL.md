# Combat feel: timing measured from the decomp

These are plain-language notes on how Homeland's combat is *timed*, taken from the client's combat code that has been decompiled so far (the motion states and effects in `src/shared`). They describe behaviour and numbers only, and they are meant as research input for design specs. They contain no code.

## Frame rate

- **The game runs at 30 fps.** Video init is called with a swap interval of 2 on a 60 Hz NTSC mode (`fn_8001AEA8(2)` in `src/game/system_init.cpp`). Every motion counts in these 30 fps frames.
- **1 frame ≈ 33 ms.** The tables below give milliseconds at 30 fps.

## The model: the host decides, the client schedules each beat

- The host sends a result (attack, technique, item) that already contains every target's outcome.
- The client plays the attacker's motion and, for each target, schedules that target's reaction (damage number, flinch, effect) to fire on a specific **hit frame** of the attacker's motion.
- Each technique computes its own hit frame per target. That timing is where the "feel" lives: different targets react at slightly different moments, synced to the animation and to projectile flight.

## Melee: multi-hit rhythm

| Action | Hit frames (from the start of the motion) | ms | Gaps between hits |
|---|---|---|---|
| Attack Twice (most creatures) | 5, 20 | 167, 667 | 500 ms |
| Attack Twice (two large creature kinds) | 20, 35 | 667, 1167 | 500 ms |
| Combo | 13, 22, then the motion's key frame | 433, 733, … | 300 ms, then the finisher |
| Barrage | 11, 18, 31, then the key frame | 367, 600, 1033, … | 233, 433 ms: it **accelerates and then pauses** before the last hit |

**Plain attack:** the target's reaction is queued on the swing's first frame. The swing *sound* is delayed by a per-creature offset of 3–15 frames (100–500 ms) so it lands on the visible swing, not on the input. Heavy creatures have the long delays and small ones the short.

## Area attacks: hits ripple outward

Each target in an area attack is hit a fixed number of frames after the previous one, in target-list order. A sweep therefore reads as a wave, not as one simultaneous flash.

| Action | First hit | Added per extra target |
|---|---|---|
| Lightning | the spell's key frame | +1 frame (33 ms) |
| Slash Around | the end of the slash motion | +2 frames (67 ms) |
| Blast (all 4 variants) | frame 54 (1.8 s; a long wind-up) | +4 frames (133 ms) |
| Earthquake | the end of the stomp motion, plus 1 frame per 3 distance units beyond 5 units, capped at +10 frames (333 ms) | grows with distance: the shockwave visibly travels |

**Blow Around** (a spinning area attack) spins the attacker a full turn between frames 14 and 30 (about 530 ms), eased with a cosine so the spin starts and ends slowly.

## Projectiles: flight time grows with distance

Distances are in world units. Their scale against a character's size isn't measured yet; 25 units is the reference distance the code uses.

| Projectile | Flight time | Notes |
|---|---|---|
| Thrown item | 20 frames per 25 units, between 4 and 20 frames (133–667 ms) | about 1.25 units per frame; the cap keeps long throws snappy |
| Boomerang | Same formula, no minimum | comes back after twice the flight time |
| Fire and Cold Breath shots | the cast's key frame + flight + **6 frames (200 ms)** | the hit lands a beat *after* the projectile arrives |
| Healing shot | **40 frames + 20 per 25 units** (≥ 1.33 s) | deliberately slow and floating; healing never feels like an attack |
| Remote attack | the motion's length + flight | |
| Technique shots in general | the motion's key frame + a per-shot delay sent with the message | |

## Reactions

- **Damage numbers** appear at the moment the target's reaction starts (the hit frame), together with an optional reaction icon (a balloon with an emotion symbol).
- **Dodge:** the target slides sideways over 5 frames (167 ms) with offsets ×{0.5, 1, 1, 0.5, 0} of 3 units, then snaps back. It's a quick, readable sidestep, not a roll.
- **Knockback ("Blown")** runs in two phases. First a hold, during which the damage number shows and the hit effect plays. Then a slide to the landing point over a frame count sent by the host, with an optional starting delay.
- **Field reflect:** the reflection starts 10 frames (333 ms) before the incoming hit, so the shield visibly comes up first.

## Status flourishes

- **Transform / Revert Disguise:** at the change frame, the model grows at 0.1 per frame (full size in 10 frames, about 333 ms) while wobbling at 0.3 × sin(30° per frame), a 12-frame (400 ms) bounce.
- **Meditate:** an aura pulse every 52 frames (about 1.7 s), a slow breathing rhythm.

## What this says about the feel

1. **Nothing lands at once.** Area hits ripple at 33–133 ms per target, and multi-hits have deliberate, uneven rhythms. The eye can follow every hit.
2. **Anticipation, then a short beat after impact.** Spells wind up (a 1.8 s Blast) and projectile spells resolve 200 ms after arrival, so impacts read clearly.
3. **Distance is visible in time.** Projectiles and shockwaves take longer to reach far targets, within caps so nothing drags (throws ≤ 667 ms, earthquake extra ≤ 333 ms).
4. **Healing is slow and soft; harm is fast.** A heal takes at least 1.33 s against at most 667 ms for a throw.
5. **Sound is offset to the visual, not to the input** (100–500 ms by creature size).
6. **Reactions are small and quick:** a 167 ms dodge sway and a 333 ms transform pop. The world stays readable with many creatures on screen.

## Gaps (needs Dolphin measurement or more decomp)

- **Animation key frames and motion lengths** come from motion data in all.bin, not from code. Measure them frame by frame in Dolphin.
- **Projectile speeds for Fire, Ice and Remote Attack** are in units not yet decompiled.
- **World-unit scale:** measure a character's height in units.
- **Camera behaviour in combat:** zoom and shake are in main.dol code that isn't studied yet.
- **The delay between command and result** is a network round trip plus host processing; measure it in alone (offline).
