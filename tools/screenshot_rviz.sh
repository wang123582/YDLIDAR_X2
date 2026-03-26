#!/bin/bash
export DISPLAY=:0
# Try xwd on specific window
RVIZ_WIN=$(xwininfo -tree -root 2>/dev/null | grep -i rviz | head -1 | awk '{print $1}')
if [ -n "$RVIZ_WIN" ]; then
  echo "RViz window: $RVIZ_WIN"
  xwd -nobdrs -id $RVIZ_WIN -out /tmp/rviz.xwd 2>&1 && echo "XWD captured"
else
  echo "No rviz window found, trying root"
  # fallback: try python PIL
  python3 << 'PYEOF'
import subprocess, os
os.environ['DISPLAY'] = ':0'
r = subprocess.run(['xwd', '-root', '-silent', '-out', '/tmp/rviz.xwd'], capture_output=True, text=True)
print('xwd stdout:', r.stdout)
print('xwd stderr:', r.stderr)
print('xwd rc:', r.returncode)
PYEOF
fi

# Convert xwd to png using python PIL if xwd exists
if [ -f /tmp/rviz.xwd ]; then
  python3 << 'PYEOF2'
import struct
with open('/tmp/rviz.xwd', 'rb') as f:
    data = f.read()
print(f"XWD file size: {len(data)} bytes")
# Use ImageMagick convert if available
import subprocess, shutil
if shutil.which('convert'):
    r = subprocess.run(['convert', '/tmp/rviz.xwd', '/tmp/rviz_screenshot.png'], capture_output=True, text=True)
    print('convert:', r.returncode, r.stderr)
else:
    # Try ffmpeg
    if shutil.which('ffmpeg'):
        r = subprocess.run(['ffmpeg', '-y', '-i', '/tmp/rviz.xwd', '/tmp/rviz_screenshot.png'], capture_output=True, text=True)
        print('ffmpeg:', r.returncode, r.stderr[:200])
    else:
        print("No converter available")
PYEOF2
fi

ls -la /tmp/rviz_screenshot.png 2>&1
ls -la /tmp/rviz.xwd 2>&1
