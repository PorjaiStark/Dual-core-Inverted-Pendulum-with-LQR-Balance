## Before you run it, heck these 4 steps every time

> This system drives a real motor and the arm swings with force — follow the order, don't skip steps, for safety and to avoid damaging hardware and your real arm.

### 1. Check the hardware (wiring)
- Wire everything to match the **Pin mapping** above (encoder A, PWM, IN1, IN2, STBY) check in Hardware
- Verify `STBY` is connected and driven HIGH (the driver stays off if STBY = LOW)
- Secure the base/arm; keep wires clear of the rotating arm
- Share a common ground between the Pico and the motor driver

### 2. Check voltage into each device (power)
- Pico logic = **3.3V only** 
- Motor voltage = per the motor spec (separate supply)
- The code maps commanded voltage as `|v| ≤ 12V → PWM 0–255`, so **make sure the 12V assumption matches the actual motor supply**, otherwise gains will be off
- Currently `sat = 3.0V` ⇒ max PWM ≈ 64/255 (force limited for safety) — raise it later during tuning

### 3. Calibrate the sensors (encoders)
- **Zero point:** start the program with the **pendulum hanging still, pointing down** and the arm at its reference position — the encoders are read as step 0
- Angle convention in code: pendulum **hanging down = ±π**, **upright = 0** (from `p = wrap_pi(raw_p + π)`)
- Confirm `STEPS_ARM` / `STEPS_PENDU` match the real encoders (counts per revolution) — if wrong, all computed angles are mis-scaled
- Open the Serial monitor (115200), turn the arm/pendulum by hand, and verify the printed angles (rad) make sense: one full turn = 2π, upright ≈ 0

### 4. Test and tune the LQR
- **Test balance first (with a hand):** hold the pendulum upright and release it — see if LQR holds it
- Only enable **automatic swing-up** once balance is solid
- Recommended: keep an **emergency stop (kill motor power)** handy while tuning

---