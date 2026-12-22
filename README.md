# asciplay

Convert any MP4 video into a colored ASCII art video, keeping the original audio.

- [Arch Linux (fish shell)](#arch-linux-fish-shell)
- [Ubuntu / Debian](#ubuntu--debian)
- [Windows](#windows)
- [Options](#options)
- [Troubleshooting](#troubleshooting)

## Arch Linux (fish shell)

**1. Install the tools**

```fish
sudo pacman -Syu --needed base-devel cmake git opencv ffmpeg
```

**2. Download the project**

```fish
git clone https://github.com/k4hav/asciiplay.git
cd asciiplay
```

**3. Build (only once)**

```fish
cmake -S . -B build
cmake --build build
```

**4. Add your video**

Copy your video into the `asciplay` folder. For example, from your Videos folder:

```fish
cp ~/Videos/example.mp4 .
```

The examples below assume it is named `example.mp4`.

**5. Convert it**

```fish
./build/asciplay example.mp4
```

It is saved as `exampleascii.mp4` next to your video and opens in a popup window. Press `q` or `Esc` to close it.

## Ubuntu / Debian

**1. Install the tools**

```bash
sudo apt update
sudo apt install build-essential cmake git libopencv-dev ffmpeg
```

**2. Download the project**

```bash
git clone https://github.com/k4hav/asciiplay.git
cd asciiplay
```

**3. Build (only once)**

```bash
cmake -S . -B build
cmake --build build
```

**4. Add your video**

Copy your video into the `asciplay` folder. For example, from your Videos folder:

```bash
cp ~/Videos/example.mp4 .
```

The examples below assume it is named `example.mp4`.

**5. Convert it**

```bash
./build/asciplay example.mp4
```

It is saved as `exampleascii.mp4` next to your video and opens in a popup window. Press `q` or `Esc` to close it.

## Windows

**1. Install the tools**

Install [MSYS2](https://www.msys2.org), then open **MSYS2 UCRT64** from the Start menu. Run every command there, not in PowerShell or CMD.

```bash
pacman -S --needed git mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,opencv,ffmpeg}
```

**2. Download the project**

```bash
git clone https://github.com/k4hav/asciiplay.git
cd asciiplay
```

**3. Build (only once)**

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

**4. Add your video**

Copy your video into the `asciplay` folder. To open the folder in File Explorer, run `explorer .`

The examples below assume it is named `example.mp4`.

**5. Convert it**

```bash
./build/asciplay.exe example.mp4
```

It is saved as `exampleascii.mp4` next to your video and opens in a popup window. Press `q` or `Esc` to close it.

## Options

```
asciplay <video> [columns]
```

The output name is automatic: `exm.mp4` becomes `exmascii.mp4`, in the same folder.

`columns` sets the characters per row (default 90). Lower gives a bolder ASCII look, higher gives more detail.

```sh
./build/asciplay example.mp4          # default
./build/asciplay example.mp4 60       # bigger characters
./build/asciplay "my clip.mp4" 150    # more detail
```

## Run from any folder (Linux, fish)

```fish
cmake --install build --prefix ~/.local
fish_add_path ~/.local/bin
```

Then, in the folder that has your video:

```fish
asciplay example.mp4
```

## Troubleshooting

| Problem | Fix |
| --- | --- |
| `Could not find ... OpenCV` | Install OpenCV (step 1), delete the `build` folder, build again |
| `Cannot read video` | Check the file name and path. Names are case-sensitive on Linux |
| `FFmpeg failed` | Install FFmpeg and run the command again |

## Demo

![Demo](assets/demo.gif)

## Demo

![Demo](assets/demo.gif)
