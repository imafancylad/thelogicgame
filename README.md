# thelogicgame

A little logic and puzzle game developed exclusively for PlayStation 3.

## About

**thelogicgame** is a homebrew title built natively for the PS3 platform. It challenges players with logic-based puzzles and comes pre-packaged for easy installation on modified consoles or emulators.

![Screenshot from RPCS3](docs/screenshot.png)

## Features

- Logic and puzzle gameplay designed specifically for PlayStation 3
- Native PS3 homebrew build (`.elf`, `.self`, and installable `.pkg` packages)
- Compatible with PS3 hardware (CFW / HEN) and RPCS3 emulator

## Project Structure

```text
thelogicgame/
├── build/                      # Compiled object files and build artifacts
├── src/                        # Game source code
├── Makefile                    # Build configuration
├── sfo.xml                     # PS3 PARAM.SFO metadata configuration
├── thelogicgame.elf            # Executable and Linkable Format binary
├── thelogicgame.self           # Signed ELF executable
├── thelogicgame.fake.self      # Fake-signed executable for debug/CFW
├── thelogicgame.pkg            # Standard installable PS3 package
└── thelogicgame.gnpdrm.pkg     # NPDRM-signed installable PS3 package
```

## Installation & Running

### On a PlayStation 3 (CFW / HEN)
1. Download `thelogicgame.pkg` (or `thelogicgame.gnpdrm.pkg`) from this repository.
2. Copy the `.pkg` file to the root of a FAT32-formatted USB drive.
3. Plug the USB drive into your PS3 and go to **Game** > **Package Manager** > **Install Package Files** > **Standard**.
4. Select `thelogicgame.pkg` to install and launch the game from the XMB.

### On PC (RPCS3 Emulator)
1. Open **RPCS3**.
2. Go to **File** > **Install Packages/Raps/Edats** and select `thelogicgame.pkg` (or boot `thelogicgame.elf` directly via **File** > **Boot ELF**).
3. Launch **thelogicgame** from the RPCS3 game list.

## Building from Source

### Prerequisites
- PS3 Homebrew Toolchain (such as **PSL1GHT** / **ps3toolchain**)
- `make` and standard C/C++ build tools

### Steps
1. Clone the repository:
   ```bash
   git clone https://github.com/imafancylad/thelogicgame
   cd thelogicgame
   ```
2. Compile the project and generate the `.pkg`:
   ```bash
   make clean
   make && make pkg
   ```

## Controls

- not implemented yet

| Button | Action |
| :--- | :--- |
| **D-Pad / Left Stick** | Navigate / Move cursor |
| **Cross (✕)** | Select / Confirm |
| **Circle (◯)** | Back / Cancel |
| **Start** | Pause / Menu |
