# Final Fantasy I (NES) C++ Engine — Documentation Hub

Welcome to the technical documentation repository for the **Final Fantasy I C++ Port & Modernization Engine (`ff1_cpp`)**.

---

## 📖 Documentation Index

| Document | Description | Target Audience |
| :--- | :--- | :--- |
| **[Master Project Roadmap](ROADMAP.md)** | Phased 1987 NES port parity milestones (100% complete), v2.0 modernization epics, and Gantt timeline. | Developers, Contributors |
| **[Quality-of-Life Specification](QOL_SPECIFICATION.md)** | Modernization PRD (`SPEC-FF1-QOL-2026`), feature specifications, progressive presets, and `QoLSettings` schema. | Game Designers, Engineers |
| **[Spell System Reference](SPELLS_REFERENCE.md)** | Complete 64-spell encyclopedia (Tiers 1–8), shop locations, class permissions, and in-combat usable relic invocations. | Gameplay Engineers, QA |
| **[Audio & SFX Reference](SFX_REFERENCE.md)** | APU sound effects register addresses, square/noise channel envelopes, and disassembly cross-reference. | Audio Engineers |
| **[Engine Architecture & Lessons Learned](ARCHITECTURE_LESSONS.md)** | Deep architectural patterns (RAII, memory ownership, `PixelSurface`, state serialization) and debugging checklists. | Core Engine Developers |
| **[Player Controls Manual](../CONTROLS.md)** | Complete keyboard and gamepad input bindings for exploration, combat, cartography, and hotkeys. | Players, Testers |

---

## 🚀 Quick Navigation Links

- **Getting Started & Building:** See the root [README.md](../README.md).
- **Controls & Keybindings:** See [CONTROLS.md](../CONTROLS.md).
- **Automated Verification:** Run `ctest --test-dir build --output-on-failure` (35 test suites, 100% pass rate).
