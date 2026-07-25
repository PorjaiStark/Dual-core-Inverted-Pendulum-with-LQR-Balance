---

## Hardware

| Component | Details |
|---|---|
| MCU | Raspberry Pi Pico (RP2040) |
| Motor driver | H-bridge (PWM + IN1/IN2 + STBY, e.g. TB6612FNG) |
| DC motor | drives the rotating arm |
| Encoders ×2 | quadrature encoders (arm + pendulum) |
| Power | separate motor supply from 3.3V logic |

### Pin mapping (from code)

| Function | Pin |
|---|---|
| Arm encoder (A) | `GP14` |
| Pendulum encoder (A) | `GP12` |
| Motor PWM | `GP26` |
| Motor IN1 | `GP18` |
| Motor IN2 | `GP19` |
| Motor STBY | `GP17` |

### Key parameters

| Value | Meaning | Current |
|---|---|---|
| `dt` | control loop period | 1 ms |
| `sat` | LQR command voltage limit | 3.0 V |
| `STEPS_ARM` | steps/rev of arm encoder | 33601 |
| `STEPS_PENDU` | steps/rev of pendulum encoder | 4000 |
| `K1..K4` | LQR gains [θ_arm, θ̇_arm, θ_pend, θ̇_pend] | -0.3097, -0.4177, 6.7703, 0.1652 |

---