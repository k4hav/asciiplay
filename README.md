<div align="center">

# asciplay

**Turn any video or photo into ASCII art, in color or black and white.**

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue)
![OpenCV](https://img.shields.io/badge/OpenCV-4-green)
![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-lightgrey)
![License](https://img.shields.io/badge/license-Apache%202.0-orange)

</div>

## Demo

### Photo

| Black and white | Color |
| :---: | :---: |
| <img src="assets/demopic.png" alt="Black and white ASCII art" width="100%"> | <img src="assets/demopicbw.png" alt="Color ASCII art" width="100%"> |

### Video

<div align="center">
<img src="assets/demo.gif" alt="ASCII video demo" width="80%">
</div>

## Features

- Converts videos to ASCII videos and keeps the original audio
- Converts photos to ASCII images (PNG)
- Color output by default, black and white with `--bw`
- Corrects the brightness of dark photos automatically
- Adjustable level of detail
- Opens the result in a popup window when it is ready

## Contents

- [Windows](#windows)
- [macOS](#macos)
- [Linux](#linux)
- [Usage](#usage)
- [How it works](#how-it-works)
- [Troubleshooting](#troubleshooting)

## Windows

**1. Install MSYS2**

Download and install [MSYS2](https://www.msys2.org). Then open **MSYS2 UCRT64** from the Start menu. Run all the commands below in that window, not in PowerShell or CMD.

**2. Install the tools**

```sh
pacman -S --needed git mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,opencv,ffmpeg}
```

**3. Download and build**

```sh
git clone https://github.com/k4hav/asciiplay.git
cd asciiplay
cmake -S . -B build -G Ninja
cmake --build build
```

**4. Add your photo or video**

Run this to open the project folder in File Explorer, then copy your file into it:

```sh
explorer .
```

**5. Convert it**

```sh
./build/asciplay.exe photo.jpg
./build/asciplay.exe example.mp4
```

## macOS

**1. Install the developer tools and Homebrew**

Open **Terminal** and run:

```sh
xcode-select --install
```

Then install [Homebrew](https://brew.sh) if you do not have it.

**2. Install the tools**

```sh
brew install cmake opencv ffmpeg
```

**3. Download and build**

```sh
git clone https://github.com/k4hav/asciiplay.git
cd asciiplay
cmake -S . -B build
cmake --build build
```

**4. Add your photo or video**

Copy your file into the `asciiplay` folder. For example:

```sh
cp ~/Pictures/photo.jpg .
cp ~/Movies/example.mp4 .
```

**5. Convert it**

```sh
./build/asciplay photo.jpg
./build/asciplay example.mp4
```

To run `asciplay` from any folder, follow the optional step in the [Linux](#linux) section. On macOS, add the `PATH` line to `~/.zshrc`.

## Linux

**1. Install the tools**

Arch Linux:

```sh
sudo pacman -Syu --needed base-devel cmake git opencv ffmpeg
```

Ubuntu / Debian:

```sh
sudo apt update
sudo apt install build-essential cmake git libopencv-dev ffmpeg
```

**2. Download and build**

```sh
git clone https://github.com/k4hav/asciiplay.git
cd asciiplay
cmake -S . -B build
cmake --build build
```

**3. Add your photo or video**

Copy your file into the `asciiplay` folder. For example:

```sh
cp ~/Pictures/photo.jpg .
cp ~/Videos/example.mp4 .
```

**4. Convert it**

```sh
./build/asciplay photo.jpg
./build/asciplay example.mp4
```

**Run from any folder (optional)**

```sh
cmake --install build --prefix ~/.local
```

If `~/.local/bin` is not in your `PATH`, add it:

```sh
# bash or zsh: add this line to ~/.bashrc or ~/.zshrc
export PATH="$HOME/.local/bin:$PATH"

# fish: run once
fish_add_path ~/.local/bin
```

After that, `asciplay photo.jpg` works from any folder.

## Usage

```
asciplay <video or image> [columns] [--bw]
```

The examples below are for macOS and Linux. On Windows, use `./build/asciplay.exe` in place of `./build/asciplay`.

| Command | Result |
| --- | --- |
| `./build/asciplay photo.jpg` | Color image |
| `./build/asciplay photo.jpg --bw` | Black and white image |
| `./build/asciplay example.mp4` | Color video with audio |
| `./build/asciplay example.mp4 --bw` | Black and white video with audio |
| `./build/asciplay photo.jpg 80` | Bigger characters |
| `./build/asciplay photo.jpg 250` | More detail |

`columns` is the number of characters per row. The default is `160`, and the range is `20` to `400`.

**Output files** are saved next to the original:

| Input | Color | Black and white |
| --- | --- | --- |
| `photo.jpg` | `photoascii.png` | `photoascii_bw.png` |
| `example.mp4` | `exampleascii.mp4` | `exampleascii_bw.mp4` |

Press `q` or `Esc` to close the popup window.

Supported image formats: `.jpg`, `.jpeg`, `.png`, `.bmp`, `.webp`

Put quotes around names that contain spaces: `./build/asciplay "my photo.jpg"`

## How it works

1. OpenCV reads the image, or the video one frame at a time.
2. Each frame is shrunk so that one pixel matches one character cell, and its brightness is corrected.
3. Brightness picks a character from `" .:-=+*#%@"`.
4. The character is drawn on black, in the pixel's color or in gray with `--bw`.
5. For videos, FFmpeg adds the original audio back.

## Troubleshooting

| Problem | Fix |
| --- | --- |
| `Could not find ... OpenCV` | Install the tools again, delete the `build` folder and rebuild |
| `Cannot read video` or `Cannot read image` | Check the file name and path |
| `FFmpeg failed` | Install FFmpeg and run the command again |
| `Could not open ffplay` | The file is already saved. Open it in any viewer |

## License

Licensed under the [Apache License 2.0](LICENSE).

Copyright 2026 Keshav ([k4hav](https://github.com/k4hav))
