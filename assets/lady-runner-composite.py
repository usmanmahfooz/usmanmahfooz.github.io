"""Composite the same alpha cutout twice; apply signed motion to ground once."""
import csv, subprocess, sys, math
from PIL import Image, ImageDraw, ImageFont
from pathlib import Path
src, csvfile, output = map(Path, sys.argv[1:4])
rows = list(csv.DictReader(csvfile.open()))
assert len(rows)==121 and float(rows[-1]['velocity_720px_per_second'])==0
# A 360px displayed cutout uses half the normalized 720px motion track.
w,h,fps=360,640,12
W,H=1080,720
def font(n):
    return ImageFont.truetype("DejaVuSans.ttf",n)
heading,small,tiny=font(26),font(19),font(16)
p=subprocess.Popen(['ffmpeg','-v','error','-i',str(src),'-f','rawvideo','-pix_fmt','rgba','-'],stdout=subprocess.PIPE)
q=subprocess.Popen(['ffmpeg','-v','error','-n','-f','rawvideo','-pixel_format','rgb24','-video_size',f'{W}x{H}','-framerate',str(fps),'-i','-','-an','-c:v','libx264','-crf','16','-pix_fmt','yuv420p','-movflags','+faststart',str(output)],stdin=subprocess.PIPE)
for i,row in enumerate(rows[:-1]):
    chunk=p.stdout.read(w*h*4)
    assert len(chunk)==w*h*4
    art=Image.frombytes('RGBA',(w,h),chunk)
    im=Image.new('RGB',(W,H),'#14202f')
    for panel,ox in enumerate((0,540)):
        slab=Image.new('RGB',(540,H),'#192532')
        d=ImageDraw.Draw(slab); d.rectangle((0,647,540,H),fill='#364757')
        d.line((0,647,540,647),fill='#a3bac5',width=2)
        shift=float(row['x_720px'])*w/720 if panel else 0
        # 160px spacing keeps adjacent-frame travel below half a repeat
        # for this 12fps example. Tie marker identity to its world index.
        spacing=160
        first=math.floor(shift/spacing)-1
        last=math.ceil((shift+540)/spacing)+1
        for marker in range(first,last+1):
            xx=round(marker*spacing-shift)
            color='#e8b872' if marker%2==0 else '#90c9de'
            d.line((xx,647,xx,681),fill=color,width=3)
            d.ellipse((xx-3,644,xx+3,650),fill=color)
            d.text((xx+6,654),str(marker),font=tiny,fill=color)
        slab.paste(art,(90,55),art)
        d=ImageDraw.Draw(slab); d.rectangle((0,0,540,75),fill='#0e1620')
        d.text((20,13),'STATIC GROUND' if panel==0 else 'MOTION-SYNCED GROUND',font=heading,fill='#ffb68c' if panel==0 else '#86e2c3')
        d.text((20,47),'Same fixed cutout; X ignored' if panel==0 else 'Same fixed cutout; ground moves -X',font=small,fill='#d1dce5')
        d.text((20,689),f"{float(row['seconds']):04.1f}s  |  applied ground X: {-shift:.0f}px",font=tiny,fill='#e9eff3')
        im.paste(slab,(ox,0))
    ImageDraw.Draw(im).line((539,0,539,720),fill='#738899',width=2)
    if i in (0,36,52,90,119): im.save(output.parent/f"sample-{i:03d}.jpg",quality=94)
    q.stdin.write(im.tobytes())
assert not p.stdout.read(1)
q.stdin.close(); assert q.wait()==0 and p.wait()==0
