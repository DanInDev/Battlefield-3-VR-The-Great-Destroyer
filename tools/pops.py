# Pops: frames that jump away and come back (a twitch), against smooth drift. Per pixel and frame triple a, b, c: the pop is the part of
# b's change that both neighbours disagree with in the same direction: min(|b-a|, |b-c|) where sign(b-a) == sign(b-c), else 0.
# A smooth move or drift gives ~0 pop; a pose flashing in for one frame gives pop as big as the change.
# usage: python tools/pops.py <video> [crop w:h:x:y]   (tools\twitchcheck.ps1 records the bench and runs it; issue #66)
import sys, subprocess, numpy as np
video = sys.argv[1]
vf = ('crop=' + sys.argv[2] + ',' if len(sys.argv) > 2 else '') + 'mpdecimate,scale=240:-2,format=gray'
probe = subprocess.run(['ffmpeg', '-v', 'error', '-i', video, '-vf', vf, '-frames:v', '1', '-f', 'image2pipe', '-vcodec', 'pgm', '-'], capture_output=True).stdout
parts = probe.split(b'\n', 3)
w, h = map(int, parts[1].split())
raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', video, '-vf', vf, '-f', 'rawvideo', '-'], capture_output=True).stdout
f = np.frombuffer(raw, np.uint8)[: (len(raw) // (w * h)) * w * h].reshape(-1, h, w).astype(np.float32)
def shift_to(ref, img):
    # the whole-picture shift (the viewer's own drift) by phase correlation, img moved onto ref (whole pixels)
    F = np.fft.fft2(ref - ref.mean()) * np.conj(np.fft.fft2(img - img.mean()))
    r = np.fft.ifft2(F / (np.abs(F) + 1e-6)).real
    dy, dx = np.unravel_index(np.argmax(r), r.shape)
    dy = dy - r.shape[0] if dy > r.shape[0] // 2 else dy
    dx = dx - r.shape[1] if dx > r.shape[1] // 2 else dx
    return np.roll(np.roll(img, dy, 0), dx, 1)
pops, moves = [], []
m = 8  # (a margin the rolls wrap into, left out)
for i in range(1, len(f) - 1):
    a, c = shift_to(f[i], f[i - 1]), shift_to(f[i], f[i + 1])
    da, dc = (f[i] - a)[m:-m, m:-m], (f[i] - c)[m:-m, m:-m]
    pop = np.where(np.sign(da) == np.sign(dc), np.minimum(np.abs(da), np.abs(dc)), 0)
    pops.append((pop > 12).mean() * 100)          # % of pixels popping by more than 12 grey levels
    moves.append((np.abs(da) > 12).mean() * 100)  # % of pixels changing by that much
pops, moves = np.array(pops), np.array(moves)
print(f'{video.split(chr(92))[-1]}: {len(f)} distinct frames; pixels popping {pops.mean():.2f}% a frame (changing {moves.mean():.2f}%), '
      f'pop/change {pops.sum() / max(1e-6, moves.sum()):.2f}; frames with a pop over 0.5% of pixels: {(pops > 0.5).sum()}')
