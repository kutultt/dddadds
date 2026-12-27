"""Refresh just the two shared finishes, without opening or resaving the level."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from bottom_paint import repaint
from pit_weather import damp

damp()
repaint()
print('SCRAP FINISHES OK')
