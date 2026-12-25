# Build instructions

The latest 0.9 LAB build uses [BUILD-09.md](BUILD-09.md). The instructions below are retained for the historical 0.3 TEST build.

# Build version 0.3 TEST

Run these commands from the repository root on Linux x86-64. The firmware build requires Python 3.11 or later and Pillow. The editor build also uses GCC and Zig 0.13.0. Use a Python virtual environment for the Python packages.

## Native FM-1 firmware

The `vendor` archives preserve the dependency sources and their licenses. The fm1-base revision is `f4bd9c5798f7e398f7a93e0d891f7d878121f1de`. The felucca-bsp revision is `fdd709fd0066b878b03c144776404d63811db13e`.

```sh
python3 -m pip install Pillow
mkdir -p work/base/bsp
tar -xzf vendor/fm1-base.tar.gz -C work/base
tar -xzf vendor/felucca-bsp.tar.gz -C work/base/bsp
(cd work && sh base/tools/setup_toolchain.sh --only jieli,ac79-sdk && python3 base/tools/build.py vco)
```

The package is written to `work/vco/build/vco-studio.fwsc`. The firmware sources include the indexed photographs used on the FM-1 display in `frontpanels.h`.

## Offline HTML editor

After building the firmware, run the following from the repository root. The packer reads the native package, builds the knob labels from the C sources and embeds the WebAssembly engine, images and installer in one HTML file. The editor assets are the WebP images from the shipped 0.3 file.

```sh
cd editor
python3 -m pip install --target ./toolchain ziglang==0.13.0
python3 build_core.py
python3 pack.py
```

The packer writes the HTML and a copy of the native package to `dist/`. The published checksums identify the distributed files. The embedded source ZIP records file timestamps, so a newly packed editor can have a different checksum.

## Delay checks and audio demo

After extracting the dependencies, run the following from the repository root. The test measures impulse timing, clock pitch, bandwidth loss, noise floor and feedback growth. It also regenerates the stereo listening example in `dist/`.

```sh
python3 -m pip install numpy
cc -O2 -DPLAT_HOST -Iwork/base/include -Iwork/vco tests/delay.c -lm -o tests/delay
cc -O2 -DPLAT_HOST -Iwork/base/include -Iwork/vco tests/demo.c work/vco/engine.c -lm -o tests/demo
python3 tests/audio.py
```
