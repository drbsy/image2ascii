
# Image to ASCII

This project converts any supported image format into ASCII art.
  
## Usage

Convert an image to ASCII art using:

```bash
./image2ascii <path_to_image> <size> [options]
```

Arguments may appear in any order. The image path and size are identified independently:

```bash
./image2ascii -o output.png -fg 255,255,255 -s image.png
./image2ascii -color image.png -llen 100 -o /tmp/
./image2ascii -edge 80 -o edge.png -l image.png
```

### Size Options

| Size | Flag | Scale Factor |
|---|---|---|
| Small | `-s` | `1/24` |
| Medium | `-m` | `1/12` |
| Large | `-l` | `1/6` |
| Extra Large | `-xl` | `1/3` |
| Extra Extra Large | `-xxl` | `1/1` |
| Custom Line Length | `-llen <size>` | Custom line length size |

### Additional Options

| Option | Flag | Description |
|---|---|---|
| Saliency Threshold | `-salience <val>` or `-sal <val>` | Applies a saliency filter with a custom threshold (e.g., `-sal 140`). |
| PNG Output | `-o <path>` | Renders the ASCII art to a PNG image. |
| Custom Font | `-font <path>` | Uses a custom TTF, TTC, or OTF font for PNG rendering. |
| Edge Detection | `-edge [threshold]` | Converts the image using Sobel edge detection. Default threshold is 64. |
| Colored ASCII | `-color` or `-colour` | Prints ANSI 24-bit terminal colors and uses source colors for PNG glyph foregrounds. |
| Truecolor | `-truecolor` | Uses original source pixel colors for foregrounds. |
| Fixed Foreground | `-fg R,G,B` or `-fg #RRGGBB` | Uses one foreground color. |
| Fixed Background | `-bg R,G,B` or `-bg #RRGGBB` | Uses one background color. |

### PNG Rendering Example

```bash
./image2ascii image.png -llen 80 -o ascii-art.png
./image2ascii image.png -s -font assets/fonts/MyFont.ttf -o ascii-art.png
```

### Edge and Color Examples

```bash
./image2ascii image.jpg -s -edge
./image2ascii image.jpg -llen 100 -edge 80
./image2ascii image.png -llen 100 -color
./image2ascii image.png -llen 100 -color -o colored-ascii.png
./image2ascii image.png -llen 100 -fg 255,255,255 -bg 20,20,40
./image2ascii image.png -s -fg '#ff5f00' -o ascii-art.png
```

Passing an existing directory to `-o` writes `ascii-art.png` inside that directory:

```bash
./image2ascii image.png -s -o output/
# Creates output/ascii-art.png
```

### Help

To display the help message:

```bash
./image2ascii -h
```

or:

```bash
./image2ascii -help
```

### Supported Image Formats

`jpg`, `jpeg`, `png`, `bmp`, `tga`, `psd`, `hdr`, `pic`, `ppm`, `pgm`, `webp` (static)

---

## Build

### 1. Install Required Packages

**Arch Linux:**

```bash
sudo pacman -S --needed base-devel git gcc make libwebp pkgconf
```

**Debian / Ubuntu:**

```bash
sudo apt update && sudo apt install -y git gcc make libwebp-dev pkg-config
```

**Fedora:**

```bash
sudo dnf install -y git gcc make libwebp-devel pkgconf-pkg-config
```

### 2. Clone the Repository

```bash
git clone https://github.com/Drbsy/image2ascii.git
```

### 3. Navigate to Directory

```bash
cd image2ascii
```

### 4. Compile

```bash
make
```

### 5. Test

```bash
make test
```

The test suite covers WebP and BMP/PNG rendering, default and custom fonts,
directory output paths, edge detection, fixed colors, truecolor, and argument order.

---

## Art Examples

![Example 1](https://raw.githubusercontent.com/Drbsy/image2ascii/main/examples/images/2.jpeg)

![Example 2](https://raw.githubusercontent.com/Drbsy/image2ascii/main/examples/images/3.jpeg)

![Example 3](https://raw.githubusercontent.com/Drbsy/image2ascii/main/examples/images/4.jpeg)

![Example 4](https://raw.githubusercontent.com/Drbsy/image2ascii/main/examples/images/5.jpeg)
