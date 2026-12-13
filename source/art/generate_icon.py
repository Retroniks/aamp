"""Regenerate aamp application icon using ImageMagick"""

from pathlib import Path
from struct import pack
from subprocess import check_output
import xml.etree.ElementTree as ET

SOURCE = Path(__file__).resolve().parent.parent
APP = SOURCE / "data" / "app"
SIZES = (256, 128, 96, 80, 72, 64, 60, 48, 40, 36, 32, 30, 24, 20, 16)

# Bar width, gap and amount to trim from each outside edge in pixels
LAYOUT = {
	16: (1, 1, 0),
	20: (2, 1, 1),
	24: (2, 1, 0),
	30: (3, 1, 1),
	32: (3, 1, 1),
	36: (3, 1, 0),
	40: (4, 1, 1),
	48: (4, 2, 1),
	60: (5, 2, 0),
	64: (6, 2, 1),
}

def render(size):
	svg = ET.parse(APP / "icon.svg").getroot()
	svg.set("width", str(size))
	svg.set("height", str(size))
	if size in LAYOUT:
		bars = svg.find("./*[@id='bars']")
		width, gap, trim = LAYOUT[size]
		left = (size - len(bars) * width - (len(bars) - 1) * gap) // 2
		scale = size / 256
		bars.set("transform", f"scale({1 / scale})")
		for i, bar in enumerate(bars):
			height = float(bar.get("height"))
			bottom = round((float(bar.get("y")) + height) * scale)
			h = round(height * scale)
			w = width - trim if i in (0, len(bars) - 1) else width
			bar.set("x", str(left + (trim if i == 0 else 0)))
			bar.set("y", str(bottom - h))
			bar.set("width", str(w))
			bar.set("height", str(h))
			bar.set("rx", str(w / 2))
			left += width + gap

	return check_output(["magick", "-background", "none", "-density", "96",
		"RSVG:-", "-strip", "PNG32:-"], input=ET.tostring(svg))

def make_ico(frames):
	# Store each PNG unchanged after the ICO header and directory
	directory = bytearray(pack("<HHH", 0, 1, len(frames)))
	offset = 6 + 16 * len(frames)
	for size, png in frames.items():
		# ICO encodes 256 as zero
		side = size % 256
		directory.extend(pack("<BBBBHHII", side, side, 0, 0, 1, 32, len(png), offset))
		offset += len(png)
	return directory + b"".join(frames.values())

if __name__ == "__main__":
	ET.register_namespace("", "http://www.w3.org/2000/svg")
	input_file = APP / "icon.svg"
	output_file = APP / "icon.ico"
	print(f"Input: {input_file}")
	frames = {size: render(size) for size in SIZES}
	output_file.write_bytes(make_ico(frames))
	print(f"Output: {output_file}")
