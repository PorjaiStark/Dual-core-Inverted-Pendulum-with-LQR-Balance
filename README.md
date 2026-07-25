# Dual-core Inverted Pendulum with LQR Balance
A control system for an **Inverted Pendulum** running on a **Raspberry Pi Pico (RP2040)**.
It drives the motor to **swing the pendulum up** from the hanging-down position, then **balances it upright** using an **LQR controller**, with a **real-time dashboard** over Streamlit.

> Note: Due to privacy around web access and terminal task management, I am sharing only the system part. If you would like a website, you can design one yourself later.

<p align="center">
  <img src="images/inverted_pendulum.png" alt="Rotary Inverted Pendulum" width="500">
</p>

---

## Technical details of this system

- **True dual-core separation of concerns** — Core 1 runs a hard real-time control loop at **1 kHz** with no stalls, while Core 0 handles communication/telemetry. The two never fight over timing.
- **PIO-based encoder reading** — hardware PIO state machines read the two quadrature encoders (arm + pendulum) accurately without burning CPU.
- **Deterministic control loop** — a hardware repeating timer (`add_repeating_timer_us`) sets the cadence, keeping `dt` truly constant for stable control quality.
- **Automatic mode switching** — monitors the pendulum angle and switches from Swing-up to Balance seamlessly.
- **Fully observable state** — real-time state (arm angle, pendulum angle, angular velocities, commanded voltage, mode) is streamed over Serial, making it easy to capture an overview of the system dynamics and scope them.
- **Clean, extensible structure** — LQR, swing-up, motor driver, and state estimation are cleanly separated, making them easy to tune or swap for other algorithms.

---

## System Architecture

```
                     ┌──────────────────────── PICO RP2040 ────────────────────────┐
                     │                                                              │
   ┌──────────┐      │   ┌─────────┐    ┌──────────────┐   ┌──────────┐   ┌───────┐ │
   │ ENCODER1 │─PIO1─┼──▶│         │    │              │   │  Global  │   │       │ │
   │  (arm)   │      │   │ CORE 1  │───▶│  Calculate   │──▶│  STATE   │◀─▶│ CORE 0│ │
   ├──────────┤      │   │  1 kHz  │    │ LQR/SWINGUP  │   │ (shared  │   │ telem │ │
   │ ENCODER2 │─PIO2─┼──▶│  timer  │    │ + drive motor│   │  vars)   │   │ + cmd │ │
   │ (pendulum)      │   └─────────┘    └──────┬───────┘   └──────────┘   └───┬───┘ │
   └────▲─────┘      │                         │                             │     │
        │            └─────────────────────────┼─────────────────────────────┼─────┘
        │                                       ▼                             ▼
   ┌────┴────────────────────┐            ┌──────────┐                  ┌───────────┐
   │   PLANT                  │            │ DC MOTOR │                  │   WEB     │
   │  DC motor + 2x encoder   │◀───────────│  driver  │                  │ STREAMLIT │
   └──────────────────────────┘            └──────────┘                  └───────────┘
```

- **Core 1** — reads encoders → estimates state (angles/velocities) → selects LQR or Swing-up → drives the motor (1 kHz loop)
- **Global state** — `volatile` variables shared between the two cores
- **Core 0** — streams telemetry to the web and serial monitor

---
Please follow the steps in Usage.md