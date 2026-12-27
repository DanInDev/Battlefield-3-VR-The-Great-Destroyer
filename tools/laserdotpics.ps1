# laserdotpics.ps1: the mod's laser dot in the eyes' pictures (docs/research/laser-dot.md, its runbook's R5 to R7). Per eye: the dot (the compact red
# blob: its middle to a fraction of a pixel and its width at half its peak), the beam's line fitted from its own thin red pixels and the dot's distance
# from that line in pixels, and the log's predicted pixel against the dot found; then the dot's disparity against the wall beside it (a patch round the
# dot, its red left out, matched along the rows in the other eye): the same when the dot sits on the wall in both eyes.
# No game needed: it only reads pictures and the mod's log (build\eye_burst_N.bmp as weapon.txt "burstnow" writes them: both eyes side by side, the
# left eye the left half; build\bf3vr.log beside them). It writes nothing (its self-test's pictures go to a folder of %TEMP%, removed after).
#   laserdotpics.ps1 -Pictures 'E:\...\build\eye_burst_*.bmp' [-Log path\bf3vr.log] [-At 21:03:10]
#   laserdotpics.ps1 -SelfTest           made-up pictures with known dots, beams and walls
#   -Log        the mod's log (bf3vr.log beside the first picture by default): each eye_burst_N.bmp's time is its "Depth 3D: burst picture N of M taken"
#               line in the burst written last (or in the first written at or after -At, HH:MM:SS), and its predicted pixel is the once-a-second
#               "Laser dot:" line nearest that time (within 1.5 s): "the dot at L (x y) R (x y) of WxH", scaled to the picture's halves
#   -Predicted  'Lx,Ly,Rx,Ry,W,H' instead of the log's: each eye's predicted pixel in a picture of W x H
#   -Box        'x0,y0,x1,y1': where to look in each eye (its own pixels from its top left, x1 and y1 not included; the whole eye by default), away
#               from a red HUD mark or a fire
#   -RedMin     how much redder than its green and blue a pixel is to count as red (40 of 255; lower it on a white wall, where the dot is pink)
#   -Patch      'w,h': the wall's patch round the dot, half its width and height (30,20: 61 x 41 pixels); -Range the shifts tried each way (200)
#   -LineWithin the dot's farthest from the beam's line (2 px), -Within its disparity's from the wall's (1.5 px), -LogWithin from the log's pixel (3 px)
# What it prints, for each picture: its time and the log's line taken, each eye's line (L, R), the disparity's, the other compact red blobs (the game's
# own dot with "laserdot 2"), and a verdict. The exit code: 0 every check passed, 1 something not told (no dot, no beam, a flat wall, no clear match), 2
# a check off. With the wall nearer than the beam's end (about 1.4 m) the dot touches the beam: it's taken round the reddest pixel at the beam's end,
# less exactly (said so); stand farther back for the measure.
param([Parameter(Position = 0)][string[]]$Pictures = @(), [string]$Log = '', [string]$At = '', [string]$Predicted = '', [string]$Box = '',
      [int]$RedMin = 40, [string]$Patch = '30,20', [int]$Range = 200, [double]$LineWithin = 2, [double]$Within = 1.5, [double]$LogWithin = 3,
      [switch]$SelfTest)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
if (-not ('LaserDotPics.Dots' -as [type])) {
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;
using System.Text.RegularExpressions;

namespace LaserDotPics {

public class Picture {
    public int W, H;
    public byte[] R, G, B;  // rows from the top

    public static Picture Make(int w, int h) {
        var p = new Picture();
        p.W = w; p.H = h;
        p.R = new byte[w * h]; p.G = new byte[w * h]; p.B = new byte[w * h];
        return p;
    }

    // A BMP as the mod writes them (32 bits a pixel, rows from the top: depth3d.cpp SaveBmp) or any other 24- or 32-bit BMP; anything else (a PNG)
    // through System.Drawing.
    public static Picture Load(string path) {
        byte[] f = File.ReadAllBytes(path);
        if (f.Length > 54 && f[0] == 0x42 && f[1] == 0x4D) {
            int off = BitConverter.ToInt32(f, 10), w = BitConverter.ToInt32(f, 18), h = BitConverter.ToInt32(f, 22);
            int bpp = BitConverter.ToInt16(f, 28), compression = BitConverter.ToInt32(f, 30);
            if ((bpp == 32 || bpp == 24) && (compression == 0 || compression == 3) && w > 0 && h != 0) {
                int rows = Math.Abs(h), bytes = bpp / 8, stride = (w * bytes + 3) & ~3;
                if (off >= 54 && off + (long)stride * rows <= f.Length) {
                    var p = Make(w, rows);
                    for (int y = 0; y < rows; ++y) {
                        int src = off + (h < 0 ? y : rows - 1 - y) * stride, dst = y * w;
                        for (int x = 0; x < w; ++x, src += bytes) {
                            p.B[dst + x] = f[src];
                            p.G[dst + x] = f[src + 1];
                            p.R[dst + x] = f[src + 2];
                        }
                    }
                    return p;
                }
            }
        }
        using (var b = new Bitmap(path)) {
            var p = Make(b.Width, b.Height);
            var data = b.LockBits(new Rectangle(0, 0, b.Width, b.Height), ImageLockMode.ReadOnly, PixelFormat.Format24bppRgb);
            try {
                var row = new byte[data.Stride];
                for (int y = 0; y < b.Height; ++y) {
                    Marshal.Copy(IntPtr.Add(data.Scan0, y * data.Stride), row, 0, data.Stride);
                    for (int x = 0; x < b.Width; ++x) {
                        int i = y * b.Width + x;
                        p.B[i] = row[x * 3]; p.G[i] = row[x * 3 + 1]; p.R[i] = row[x * 3 + 2];
                    }
                }
            } finally {
                b.UnlockBits(data);
            }
            return p;
        }
    }

    // Written as the mod writes its pictures (32 bits a pixel, rows from the top): the self-test's.
    public void SaveBmp(string path) {
        int rowBytes = W * 4, image = rowBytes * H;
        using (var s = new FileStream(path, FileMode.Create, FileAccess.Write))
        using (var o = new BinaryWriter(s)) {
            o.Write((ushort)0x4D42); o.Write((uint)(54 + image)); o.Write((ushort)0); o.Write((ushort)0); o.Write((uint)54);
            o.Write((uint)40); o.Write(W); o.Write(-H); o.Write((ushort)1); o.Write((ushort)32); o.Write((uint)0); o.Write((uint)image);
            o.Write(0); o.Write(0); o.Write((uint)0); o.Write((uint)0);
            var row = new byte[rowBytes];
            for (int y = 0; y < H; ++y) {
                for (int x = 0; x < W; ++x) {
                    int i = y * W + x;
                    row[x * 4] = B[i]; row[x * 4 + 1] = G[i]; row[x * 4 + 2] = R[i]; row[x * 4 + 3] = 255;
                }
                o.Write(row);
            }
        }
    }

    public bool Same(Picture q) {
        if (q == null || q.W != W || q.H != H) return false;
        for (int i = 0; i < W * H; ++i)
            if (q.R[i] != R[i] || q.G[i] != G[i] || q.B[i] != B[i]) return false;
        return true;
    }
}

// One eye of a picture of both side by side.
public class Eye {
    public Picture P;
    public int X0, W, H;
    public Eye(Picture p, int x0, int w) { P = p; X0 = x0; W = w; H = p.H; }
    // How much redder the pixel is than its green and blue (negative on a blue or green one).
    public int Redness(int x, int y) {
        int i = y * P.W + X0 + x;
        int m = P.G[i] > P.B[i] ? P.G[i] : P.B[i];
        return P.R[i] - m;
    }
    public double Grey(int x, int y) {
        int i = y * P.W + X0 + x;
        return 0.114 * P.B[i] + 0.587 * P.G[i] + 0.299 * P.R[i];
    }
}

public class Blob {
    public int Label, N, Peak = int.MinValue, PeakX, PeakY, X0 = int.MaxValue, Y0 = int.MaxValue, X1 = -1, Y1 = -1, HalfN;
    public double Weight, Cx, Cy, Major, Minor, Ux = 1.0, Uy;
    public bool Merged;
    public List<int> Pixels = new List<int>();  // y * the eye's width + x
    // Its long axis against its short (a pixel's own spread the least), its length (a stroke's), its widths: of its pixels at half its peak or more,
    // and of all its red pixels (each a circle's of that many pixels).
    public double Elongation { get { return Major / Math.Max(Minor, 0.2887); } }
    public double Length { get { return 3.4641 * Major; } }
    public double HalfWidth { get { return 2.0 * Math.Sqrt(HalfN / Math.PI); } }
    public double RedWidth { get { return 2.0 * Math.Sqrt(N / Math.PI); } }
}

public class Found {
    public List<Blob> Blobs = new List<Blob>();
    public int[] Labels;  // over the box: 0 not red, else its blob's label
    public int Bx0, By0, Bx1, By1, Red;
    public int LabelAt(int x, int y) { return Labels[(y - By0) * (Bx1 - Bx0) + (x - Bx0)]; }
}

public class Fit {
    public bool Have;
    public double Cx, Cy, Ux = 1.0, Uy, T0, T1, Rms;
    public int N, Pieces;
    public double Distance(double x, double y) { return Math.Abs((x - Cx) * Uy - (y - Cy) * Ux); }
    public double Along(double x, double y) { return (x - Cx) * Ux + (y - Cy) * Uy; }
    public double AngleDeg { get { return Math.Atan2(Uy, Ux) * 180.0 / Math.PI; } }
}

public class WallMatch {
    public bool Told;
    public string Why = "";
    public double Shift, AtBest, Median, Spread, Clear;
    public int Used, Patch;
}

public class Options {
    public int RedMin = 40, RMin = 60, Range = 200, PatchW = 30, PatchH = 20, MinDot = 2, MaxDot = 4000;
    public double LineWithin = 2.0, Within = 1.5, LogWithin = 3.0;
    public int Bx0 = 0, By0 = 0, Bx1 = -1, By1 = -1;
}

public class EyeResult {
    public bool Dot, Merged, Predicted;
    public double Cx = double.NaN, Cy = double.NaN, HalfWidth, RedWidth, Elongation, Px, Py;
    public double LineDistance = double.NaN, Beyond = double.NaN, LogOff = double.NaN;
    public int RedN, Red;
    public Fit Beam = new Fit();
    public List<Blob> Others = new List<Blob>();
    public string Why = "";
}

public class Result {
    public EyeResult[] Eyes = new EyeResult[2];
    public WallMatch Wall = new WallMatch();
    public double DotShift = double.NaN, DotRows = double.NaN, Apart = double.NaN;
    public int Verdict;  // 0 every check passed, 1 something not told, 2 a check off
    public List<string> Lines = new List<string>();
    public List<string> Off = new List<string>(), NotTold = new List<string>();
}

public static class Dots {
    static string F(string format, params object[] args) { return string.Format(CultureInfo.InvariantCulture, format, args); }
    static int Clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
    public static double Hypot(double x, double y) { return Math.Sqrt(x * x + y * y); }

    // The covariance's long axis: its spread along it and across it, and its direction.
    public static void Eigen(double sxx, double syy, double sxy, out double major, out double minor, out double ux, out double uy) {
        double tr = sxx + syy, det = sxx * syy - sxy * sxy;
        double disc = Math.Sqrt(Math.Max(0.0, tr * tr / 4.0 - det));
        double l1 = tr / 2.0 + disc, l2 = Math.Max(0.0, tr / 2.0 - disc);
        major = Math.Sqrt(Math.Max(0.0, l1));
        minor = Math.Sqrt(l2);
        double vx = sxy, vy = l1 - sxx;
        if (Math.Abs(vx) + Math.Abs(vy) < 1e-12) { vx = l1 - syy; vy = sxy; }
        if (Math.Abs(vx) + Math.Abs(vy) < 1e-12) { vx = 1.0; vy = 0.0; }
        double len = Hypot(vx, vy);
        ux = vx / len;
        uy = vy / len;
    }

    static void Measure(Eye e, Blob b) {
        double sw = 0, sx = 0, sy = 0;
        foreach (int q in b.Pixels) {
            int x = q % e.W, y = q / e.W, r = e.Redness(x, y);
            double w = Math.Max(r, 1);
            sw += w; sx += w * (x + 0.5); sy += w * (y + 0.5);
            if (r > b.Peak) { b.Peak = r; b.PeakX = x; b.PeakY = y; }
            if (x < b.X0) b.X0 = x;
            if (x > b.X1) b.X1 = x;
            if (y < b.Y0) b.Y0 = y;
            if (y > b.Y1) b.Y1 = y;
        }
        b.N = b.Pixels.Count;
        b.Weight = sw;
        b.Cx = sx / sw;
        b.Cy = sy / sw;
        double sxx = 0, syy = 0, sxy = 0;
        b.HalfN = 0;
        foreach (int q in b.Pixels) {
            int x = q % e.W, y = q / e.W, r = e.Redness(x, y);
            double w = Math.Max(r, 1), dx = x + 0.5 - b.Cx, dy = y + 0.5 - b.Cy;
            sxx += w * dx * dx; syy += w * dy * dy; sxy += w * dx * dy;
            if (2 * r >= b.Peak) ++b.HalfN;
        }
        double major, minor, ux, uy;
        Eigen(sxx / sw, syy / sw, sxy / sw, out major, out minor, out ux, out uy);
        b.Major = major; b.Minor = minor; b.Ux = ux; b.Uy = uy;
    }

    // The red pixels of the box (each eye's own pixels), joined into blobs (8 neighbours).
    public static Found Blobs(Eye e, int bx0, int by0, int bx1, int by1, int redMin, int rMin) {
        var f = new Found();
        f.Bx0 = bx0; f.By0 = by0; f.Bx1 = bx1; f.By1 = by1;
        int w = bx1 - bx0, h = by1 - by0;
        f.Labels = new int[w * h];
        var red = new bool[w * h];
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                int i = (by0 + y) * e.P.W + e.X0 + bx0 + x;
                int m = e.P.G[i] > e.P.B[i] ? e.P.G[i] : e.P.B[i];
                if (e.P.R[i] >= rMin && e.P.R[i] - m >= redMin) { red[y * w + x] = true; ++f.Red; }
            }
        var queue = new int[Math.Max(1, w * h)];
        int next = 0;
        for (int start = 0; start < w * h; ++start) {
            if (!red[start] || f.Labels[start] != 0) continue;
            var b = new Blob();
            b.Label = ++next;
            int head = 0, tail = 0;
            queue[tail++] = start;
            f.Labels[start] = b.Label;
            while (head < tail) {
                int q = queue[head++], qx = q % w, qy = q / w;
                b.Pixels.Add((by0 + qy) * e.W + bx0 + qx);
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) {
                        int nx = qx + dx, ny = qy + dy;
                        if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
                        int n = ny * w + nx;
                        if (red[n] && f.Labels[n] == 0) { f.Labels[n] = b.Label; queue[tail++] = n; }
                    }
            }
            Measure(e, b);
            f.Blobs.Add(b);
            if (f.Blobs.Count >= 20000) break;  // (a red scene: enough)
        }
        return f;
    }

    // The beam's line: its thin red pieces (long and narrow), the heaviest first and the others in line with it, fitted together (each pixel weighed
    // by its redness); pixels within exR of (exX, exY) left out (a dot touching the beam's end).
    public static Fit Beam(Eye e, Found f, double exX, double exY, double exR) {
        var fit = new Fit();
        var parts = new List<Blob>();
        foreach (Blob b in f.Blobs)
            if (b.Elongation >= 4.0 && b.Length >= 12.0) parts.Add(b);
        if (parts.Count == 0) return fit;
        parts.Sort((a, c) => c.Weight.CompareTo(a.Weight));
        Blob first = parts[0];
        var chosen = new List<Blob>();
        chosen.Add(first);
        double cos6 = Math.Cos(6.0 * Math.PI / 180.0);
        for (int i = 1; i < parts.Count; ++i) {
            Blob b = parts[i];
            double cosAngle = Math.Abs(b.Ux * first.Ux + b.Uy * first.Uy);
            double off = Math.Abs((b.Cx - first.Cx) * first.Uy - (b.Cy - first.Cy) * first.Ux);
            if (cosAngle >= cos6 && off <= 4.0) chosen.Add(b);
        }
        double sw = 0, sx = 0, sy = 0;
        int n = 0;
        foreach (Blob b in chosen)
            foreach (int q in b.Pixels) {
                int x = q % e.W, y = q / e.W;
                if (exR > 0 && Hypot(x + 0.5 - exX, y + 0.5 - exY) <= exR) continue;
                double r = Math.Max(e.Redness(x, y), 1);
                sw += r; sx += r * (x + 0.5); sy += r * (y + 0.5); ++n;
            }
        if (n < 8) return fit;
        fit.Cx = sx / sw;
        fit.Cy = sy / sw;
        double sxx = 0, syy = 0, sxy = 0;
        foreach (Blob b in chosen)
            foreach (int q in b.Pixels) {
                int x = q % e.W, y = q / e.W;
                if (exR > 0 && Hypot(x + 0.5 - exX, y + 0.5 - exY) <= exR) continue;
                double r = Math.Max(e.Redness(x, y), 1), dx = x + 0.5 - fit.Cx, dy = y + 0.5 - fit.Cy;
                sxx += r * dx * dx; syy += r * dy * dy; sxy += r * dx * dy;
            }
        double major, minor, ux, uy;
        Eigen(sxx / sw, syy / sw, sxy / sw, out major, out minor, out ux, out uy);
        fit.Ux = ux; fit.Uy = uy;
        fit.T0 = double.MaxValue; fit.T1 = double.MinValue;
        double d2 = 0;
        foreach (Blob b in chosen)
            foreach (int q in b.Pixels) {
                int x = q % e.W, y = q / e.W;
                if (exR > 0 && Hypot(x + 0.5 - exX, y + 0.5 - exY) <= exR) continue;
                double t = fit.Along(x + 0.5, y + 0.5), d = fit.Distance(x + 0.5, y + 0.5);
                fit.T0 = Math.Min(fit.T0, t); fit.T1 = Math.Max(fit.T1, t);
                d2 += d * d;
            }
        fit.N = n;
        fit.Rms = Math.Sqrt(d2 / n);
        fit.Pieces = chosen.Count;
        fit.Have = true;
        return fit;
    }

    // How far past the beam's span (either end) a point is along its line; 0 within it.
    public static double Beyond(Fit fit, double x, double y) {
        double t = fit.Along(x, y);
        return Math.Max(0.0, Math.Max(t - fit.T1, fit.T0 - t));
    }

    // The dot's middle to a fraction of a pixel: its redness over its box and 2 pixels round it (its faint edge below the threshold too), less the
    // redness of the box's edge (a reddish wall), other blobs' pixels left out.
    public static void Refine(Eye e, Found f, Blob b, out double cx, out double cy) {
        int x0 = Math.Max(f.Bx0, b.X0 - 2), y0 = Math.Max(f.By0, b.Y0 - 2), x1 = Math.Min(f.Bx1 - 1, b.X1 + 2), y1 = Math.Min(f.By1 - 1, b.Y1 + 2);
        var edge = new List<int>();
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                if (y != y0 && y != y1 && x != x0 && x != x1) continue;
                if (f.LabelAt(x, y) != 0) continue;
                edge.Add(e.Redness(x, y));
            }
        edge.Sort();
        double floor = (edge.Count > 0 ? edge[(edge.Count * 3) / 4] : 0) + 1.0;
        double sw = 0, sx = 0, sy = 0;
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                int label = f.LabelAt(x, y);
                if (label != 0 && label != b.Label) continue;
                double w = e.Redness(x, y) - floor;
                if (w <= 0) continue;
                sw += w; sx += w * (x + 0.5); sy += w * (y + 0.5);
            }
        if (sw > 0) { cx = sx / sw; cy = sy / sw; } else { cx = b.Cx; cy = b.Cy; }
    }

    // A dot touching the beam's end (the wall nearer than the beam is long): the pixels within radius of the blob's reddest, at half its redness or
    // more; only if that pixel is clearly redder than the beam (its median by 25%) and at an end of the blob. Else null.
    public static Blob Around(Eye e, Blob top, double radius) {
        if (top == null || top.N < 3) return null;
        var reds = new List<int>();
        double t0 = double.MaxValue, t1 = double.MinValue;
        foreach (int q in top.Pixels) {
            int x = q % e.W, y = q / e.W;
            reds.Add(e.Redness(x, y));
            double t = (x + 0.5 - top.Cx) * top.Ux + (y + 0.5 - top.Cy) * top.Uy;
            t0 = Math.Min(t0, t); t1 = Math.Max(t1, t);
        }
        reds.Sort();
        double median = reds[reds.Count / 2];
        double tp = (top.PeakX + 0.5 - top.Cx) * top.Ux + (top.PeakY + 0.5 - top.Cy) * top.Uy;
        if (top.Peak < 1.25 * median || Math.Min(tp - t0, t1 - tp) > 6.0) return null;
        var b = new Blob();
        b.Label = top.Label;
        foreach (int q in top.Pixels) {
            int x = q % e.W, y = q / e.W;
            if (Hypot(x - top.PeakX, y - top.PeakY) <= radius && 2 * e.Redness(x, y) >= top.Peak) b.Pixels.Add(q);
        }
        Measure(e, b);
        b.Merged = true;
        return b;
    }

    // The wall's disparity round the dot: the left eye's patch round (cx, cy), its red and the dot's circle (mask) left out, found in the right eye's
    // along the same rows (the mean squared difference of each whole shift, the best refined by the parabola through it and its neighbours).
    public static WallMatch Wall(Eye l, Eye r, double cx, double cy, double mask, int halfW, int halfH, int range, int redMin) {
        var m = new WallMatch();
        int x0 = Math.Max(0, (int)Math.Floor(cx) - halfW), x1 = Math.Min(l.W, (int)Math.Floor(cx) + halfW + 1);
        int y0 = Math.Max(0, (int)Math.Floor(cy) - halfH), y1 = Math.Min(l.H, (int)Math.Floor(cy) + halfH + 1);
        m.Patch = Math.Max(0, x1 - x0) * Math.Max(0, y1 - y0);
        if (x1 - x0 < 9 || y1 - y0 < 7) { m.Why = "its patch out of the picture"; return m; }
        int faint = Math.Max(1, redMin / 2);
        var xs = new List<int>();
        var ys = new List<int>();
        var gs = new List<double>();
        double sum = 0, sum2 = 0;
        for (int y = y0; y < y1; ++y)
            for (int x = x0; x < x1; ++x) {
                if (l.Redness(x, y) >= faint || Hypot(x + 0.5 - cx, y + 0.5 - cy) <= mask) continue;
                double g = l.Grey(x, y);
                xs.Add(x); ys.Add(y); gs.Add(g);
                sum += g; sum2 += g * g;
            }
        m.Used = xs.Count;
        if (xs.Count < 40) { m.Why = "under 40 pixels of wall round the dot"; return m; }
        double mean = sum / xs.Count;
        m.Spread = Math.Sqrt(Math.Max(0.0, sum2 / xs.Count - mean * mean));
        if (m.Spread < 1.5) { m.Why = F("the wall round the dot too flat to match (its spread {0:0.00} of 255)", m.Spread); return m; }
        int count = 2 * range + 1;
        var diffs = new double[count];
        var have = new bool[count];
        for (int d = -range; d <= range; ++d) {
            double s = 0;
            int n = 0;
            for (int k = 0; k < xs.Count; ++k) {
                int xr = xs[k] + d;
                if (xr < 0 || xr >= r.W || r.Redness(xr, ys[k]) >= faint) continue;
                double diff = gs[k] - r.Grey(xr, ys[k]);
                s += diff * diff;
                ++n;
            }
            if (2 * n >= xs.Count) { diffs[d + range] = s / n; have[d + range] = true; }
        }
        int best = -1;
        var told = new List<double>();
        for (int i = 0; i < count; ++i)
            if (have[i]) {
                told.Add(diffs[i]);
                if (best < 0 || diffs[i] < diffs[best]) best = i;
            }
        if (best < 0) { m.Why = "no shift with the patch in the other eye"; return m; }
        told.Sort();
        m.Median = told[told.Count / 2];
        m.AtBest = diffs[best];
        double frac = 0;
        if (best > 0 && best < count - 1 && have[best - 1] && have[best + 1]) {
            double a = diffs[best - 1], b = diffs[best], c = diffs[best + 1], den = a - 2 * b + c;
            if (den > 1e-9) frac = Math.Max(-0.5, Math.Min(0.5, 0.5 * (a - c) / den));
        }
        m.Shift = best - range + frac;
        m.Clear = m.Median / Math.Max(m.AtBest, 0.5);
        if (m.Clear < 1.5) { m.Why = F("no clear best shift (its difference {0:0.0} against a median {1:0.0})", m.AtBest, m.Median); return m; }
        if (best == 0 || best == count - 1) { m.Why = "its best at the end of the shifts tried (a wider -Range)"; return m; }
        m.Told = true;
        return m;
    }

    // Everything for one picture of both eyes; predicted: each eye's pixel (Lx, Ly, Rx, Ry) in the picture's halves, or null.
    public static Result Analyse(Picture p, Options o, bool havePredicted, double[] predicted) {
        var res = new Result();
        int eyeW = p.W / 2;
        var eyes = new Eye[] { new Eye(p, 0, eyeW), new Eye(p, eyeW, eyeW) };
        string[] names = { "L", "R" };
        for (int k = 0; k < 2; ++k) {
            var e = eyes[k];
            var er = new EyeResult();
            res.Eyes[k] = er;
            if (havePredicted && predicted != null && predicted.Length >= 4) { er.Predicted = true; er.Px = predicted[2 * k]; er.Py = predicted[2 * k + 1]; }
            int bx0 = Clamp(o.Bx0, 0, eyeW), by0 = Clamp(o.By0, 0, p.H);
            int bx1 = o.Bx1 < 0 ? eyeW : Clamp(o.Bx1, 0, eyeW), by1 = o.By1 < 0 ? p.H : Clamp(o.By1, 0, p.H);
            if (bx1 - bx0 < 3 || by1 - by0 < 3) { er.Why = "the box holds no picture"; continue; }
            Found f = Blobs(e, bx0, by0, bx1, by1, o.RedMin, o.RMin);
            er.Red = f.Red;
            var compact = new List<Blob>();
            foreach (Blob b in f.Blobs)
                if (b.N >= o.MinDot && b.N <= o.MaxDot && b.Elongation <= 2.5) compact.Add(b);
            er.Beam = Beam(e, f, 0, 0, -1);
            Blob dot = null;
            if (compact.Count == 1) {
                dot = compact[0];
            } else if (compact.Count > 1) {
                // The mod's among several (the game's own dot with laserdot 2, a HUD mark): the nearest the log's pixel; else the one on the beam's
                // line past its end; else the heaviest.
                double best = double.MaxValue;
                foreach (Blob b in compact) {
                    double score = er.Predicted ? Hypot(b.Cx - er.Px, b.Cy - er.Py)
                                 : er.Beam.Have ? er.Beam.Distance(b.Cx, b.Cy) + (Beyond(er.Beam, b.Cx, b.Cy) > 0 ? 0 : 1000)
                                 : -b.Weight;
                    if (score < best) { best = score; dot = b; }
                }
            }
            if (dot == null) {
                Blob top = null;
                foreach (Blob b in f.Blobs)
                    if (b.Elongation > 2.5 && (top == null || b.Peak > top.Peak)) top = b;
                dot = Around(e, top, 4.0);
                if (dot != null) er.Beam = Beam(e, f, dot.Cx, dot.Cy, 6.0);
            }
            if (dot == null) {
                er.Why = f.Red == 0 ? "no red pixel" : "no compact red blob, nor one at the beam's end clearly redder than the beam";
                continue;
            }
            er.Dot = true;
            er.Merged = dot.Merged;
            double cx = dot.Cx, cy = dot.Cy;
            if (!dot.Merged) Refine(e, f, dot, out cx, out cy);
            er.Cx = cx; er.Cy = cy;
            er.HalfWidth = dot.HalfWidth; er.RedWidth = dot.RedWidth; er.RedN = dot.N; er.Elongation = dot.Elongation;
            foreach (Blob b in compact)
                if (b != dot) er.Others.Add(b);
            if (er.Beam.Have) { er.LineDistance = er.Beam.Distance(cx, cy); er.Beyond = Beyond(er.Beam, cx, cy); }
            if (er.Predicted) er.LogOff = Hypot(cx - er.Px, cy - er.Py);
        }
        EyeResult left = res.Eyes[0], right = res.Eyes[1];
        if (left.Dot && right.Dot) {
            res.DotShift = right.Cx - left.Cx;
            res.DotRows = right.Cy - left.Cy;
            double mask = Math.Max(4.0, 2.0 * Math.Max(left.HalfWidth, left.RedWidth) + 3.0);
            res.Wall = Wall(eyes[0], eyes[1], left.Cx, left.Cy, mask, o.PatchW, o.PatchH, o.Range, o.RedMin);
            if (res.Wall.Told) res.Apart = res.DotShift - res.Wall.Shift;
        }
        // The lines.
        for (int k = 0; k < 2; ++k) {
            var er = res.Eyes[k];
            string line;
            if (!er.Dot) {
                line = F("  {0}: no dot: {1}", names[k], er.Why);
                res.NotTold.Add(F("no dot in {0}", names[k]));
            } else {
                line = F("  {0}: the dot at ({1:0.00} {2:0.00}), {3:0.0} px wide at half its peak ({4} px red, {5:0.0} px across them, round {6:0.0}){7}",
                         names[k], er.Cx, er.Cy, er.HalfWidth, er.RedN, er.RedWidth, er.Elongation,
                         er.Merged ? " [touching the beam: taken round its reddest pixel, less exactly]" : "");
                if (er.Beam.Have) {
                    line += F("; the beam: {0} px of thin red in {1} piece{2} at {3:0.0} degrees ({4:0.00} px about its line), the dot {5:0.00} px from its line, {6}",
                              er.Beam.N, er.Beam.Pieces, er.Beam.Pieces == 1 ? "" : "s", er.Beam.AngleDeg, er.Beam.Rms, er.LineDistance,
                              er.Beyond > 0 ? F("{0:0.0} px past its end", er.Beyond) : "within its span (a wall nearer than the beam's end)");
                    if (er.LineDistance > o.LineWithin)
                        res.Off.Add(F("the dot {0:0.00} px off the beam's line in {1} (over {2})", er.LineDistance, names[k], o.LineWithin));
                } else {
                    line += "; no beam (no thin red line of 12 px or more)";
                    res.NotTold.Add(F("no beam in {0}", names[k]));
                }
                if (er.Predicted) {
                    line += F("; the log's ({0:0.0} {1:0.0}): {2:0.00} px off", er.Px, er.Py, er.LogOff);
                    if (er.LogOff > o.LogWithin)
                        res.Off.Add(F("the dot {0:0.00} px from the log's pixel in {1} (over {2})", er.LogOff, names[k], o.LogWithin));
                }
            }
            res.Lines.Add(line);
        }
        if (left.Dot && right.Dot) {
            string line = F("  disparity: the dot {0:0.00} px across ({1:0.00} in the rows)", res.DotShift, res.DotRows);
            if (res.Wall.Told) {
                line += F(", the wall round it {0:0.00} px ({1} of its {2} pixels, its spread {3:0.0}, clear {4:0.0}): the dot {5:0.00} px {6} the wall: {7}",
                          res.Wall.Shift, res.Wall.Used, res.Wall.Patch, res.Wall.Spread, res.Wall.Clear, Math.Abs(res.Apart),
                          res.Apart < 0 ? "nearer than" : "farther than", Math.Abs(res.Apart) <= o.Within ? "ON THE WALL" : "OFF THE WALL");
                if (Math.Abs(res.Apart) > o.Within)
                    res.Off.Add(F("the dot's disparity {0:0.00} px from the wall's (over {1})", res.Apart, o.Within));
            } else {
                line += "; the wall's not told: " + res.Wall.Why;
                res.NotTold.Add("the wall's disparity (" + res.Wall.Why + ")");
            }
            res.Lines.Add(line);
        }
        var others = new List<string>();
        for (int k = 0; k < 2; ++k) {
            var er = res.Eyes[k];
            if (!er.Dot || er.Others.Count == 0) continue;
            double ex = er.Cx, ey = er.Cy;
            er.Others.Sort((a, b) => Hypot(a.Cx - ex, a.Cy - ey).CompareTo(Hypot(b.Cx - ex, b.Cy - ey)));
            var parts = new List<string>();
            for (int i = 0; i < er.Others.Count && i < 3; ++i) {
                Blob b = er.Others[i];
                parts.Add(F("({0:0.0} {1:0.0}) {2:0.0} px wide, {3:0.0} px from the dot", b.Cx, b.Cy, b.HalfWidth, Hypot(b.Cx - ex, b.Cy - ey)));
            }
            others.Add(F("{0} {1}: {2}{3}", names[k], er.Others.Count, string.Join("; ", parts.ToArray()), er.Others.Count > 3 ? "; ..." : ""));
        }
        if (others.Count > 0)
            res.Lines.Add("  other compact red blobs (the game's own dot with laserdot 2, a HUD mark): " + string.Join(" | ", others.ToArray()));
        res.Verdict = res.Off.Count > 0 ? 2 : res.NotTold.Count > 0 ? 1 : 0;
        if (res.Verdict == 0)
            res.Lines.Add("  verdict: PASS");
        else if (res.Verdict == 2)
            res.Lines.Add("  verdict: OFF: " + string.Join("; ", res.Off.ToArray()) +
                          (res.NotTold.Count > 0 ? " (not told: " + string.Join("; ", res.NotTold.ToArray()) + ")" : ""));
        else
            res.Lines.Add("  verdict: NOT TOLD: " + string.Join("; ", res.NotTold.ToArray()));
        return res;
    }
}

public class LogDot {
    public double At, Lx, Ly, Rx, Ry;
    public int W, H;
    public string Time;
}

public class Burst {
    public double End;
    public string EndTime;
    public double[] Taken;
}

// The mod's log: the once-a-second "Laser dot:" lines with the dot's predicted pixels, and each burst of pictures written (each picture's time).
public class LogRead {
    public List<LogDot> Dots = new List<LogDot>();
    public List<Burst> Bursts = new List<Burst>();
    static readonly Regex TimeRx = new Regex(@"^\[(\d\d):(\d\d):(\d\d)\.(\d\d\d)\] ");
    static readonly Regex DotRx = new Regex(@"Laser dot: .*the dot at L \((-?[0-9.]+) (-?[0-9.]+)\) R \((-?[0-9.]+) (-?[0-9.]+)\) of (\d+)x(\d+)");
    static readonly Regex TakenRx = new Regex(@"Depth 3D: burst picture (\d+) of (\d+) taken");
    static readonly Regex WrittenRx = new Regex(@"Depth 3D: burst of (\d+) pictures written");

    static double Num(string s) { return double.Parse(s, CultureInfo.InvariantCulture); }

    // "HH:MM:SS" or "HH:MM:SS.mmm" in seconds of the day; -1 if not that.
    public static double Seconds(string text) {
        Match m = Regex.Match(text ?? "", @"^(\d\d?):(\d\d):(\d\d)(?:\.(\d{1,3}))?$");
        if (!m.Success) return -1;
        double s = int.Parse(m.Groups[1].Value) * 3600 + int.Parse(m.Groups[2].Value) * 60 + int.Parse(m.Groups[3].Value);
        if (m.Groups[4].Success) s += Num("0." + m.Groups[4].Value);
        return s;
    }

    public static LogRead Read(string path) {
        var read = new LogRead();
        var taken = new Dictionary<int, double>();
        using (var s = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
        using (var t = new StreamReader(s)) {
            string line;
            while ((line = t.ReadLine()) != null) {
                bool dot = line.Contains("Laser dot:"), burst = line.Contains("Depth 3D: burst");
                if (!dot && !burst) continue;
                Match tm = TimeRx.Match(line);
                if (!tm.Success) continue;
                double at = int.Parse(tm.Groups[1].Value) * 3600 + int.Parse(tm.Groups[2].Value) * 60 + int.Parse(tm.Groups[3].Value) +
                            int.Parse(tm.Groups[4].Value) / 1000.0;
                string time = line.Substring(1, 12);
                if (dot) {
                    Match m = DotRx.Match(line);
                    if (m.Success) {
                        var d = new LogDot();
                        d.At = at; d.Time = time;
                        d.Lx = Num(m.Groups[1].Value); d.Ly = Num(m.Groups[2].Value); d.Rx = Num(m.Groups[3].Value); d.Ry = Num(m.Groups[4].Value);
                        d.W = int.Parse(m.Groups[5].Value); d.H = int.Parse(m.Groups[6].Value);
                        read.Dots.Add(d);
                    }
                    continue;
                }
                Match mt = TakenRx.Match(line);
                if (mt.Success) { taken[int.Parse(mt.Groups[1].Value)] = at; continue; }
                Match mw = WrittenRx.Match(line);
                if (mw.Success) {
                    int count = int.Parse(mw.Groups[1].Value);
                    var b = new Burst();
                    b.End = at; b.EndTime = time; b.Taken = new double[Math.Max(0, count)];
                    for (int i = 0; i < b.Taken.Length; ++i) {
                        double v;
                        b.Taken[i] = taken.TryGetValue(i, out v) ? v : double.NaN;
                    }
                    read.Bursts.Add(b);
                    taken.Clear();
                }
            }
        }
        return read;
    }

    // The burst written last, or the first written at or after `at` (seconds of the day; below 0: the last).
    public Burst Pick(double at) {
        if (Bursts.Count == 0) return null;
        if (at < 0) return Bursts[Bursts.Count - 1];
        foreach (Burst b in Bursts)
            if (b.End >= at) return b;
        return null;
    }

    // The dot line nearest `at` within `within` seconds, or null.
    public LogDot Nearest(double at, double within) {
        LogDot best = null;
        foreach (LogDot d in Dots)
            if (Math.Abs(d.At - at) <= within && (best == null || Math.Abs(d.At - at) < Math.Abs(best.At - at))) best = d;
        return best;
    }
}

// The self-test's made-up pictures.
public static class Scene {
    static double Hash(int x, int y, int seed) {
        unchecked {
            uint h = (uint)(x * 73856093) ^ (uint)(y * 19349663) ^ (uint)(seed * 83492791);
            h ^= h >> 13;
            h *= 0x5bd1e995;
            h ^= h >> 15;
            return (h & 0xFFFFFF) / (double)0xFFFFFF;
        }
    }

    // The wall's grey at a point of the left eye's picture: value noise on a 7-pixel grid between lo and hi; flat: their middle.
    static double WallAt(double x, double y, int seed, double lo, double hi, bool flat) {
        if (flat) return (lo + hi) / 2.0;
        double gx = x / 7.0, gy = y / 7.0;
        int ix = (int)Math.Floor(gx), iy = (int)Math.Floor(gy);
        double fx = gx - ix, fy = gy - iy;
        double a = Hash(ix, iy, seed), b = Hash(ix + 1, iy, seed), c = Hash(ix, iy + 1, seed), d = Hash(ix + 1, iy + 1, seed);
        double v = (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy;
        return lo + (hi - lo) * v;
    }

    // Both eyes side by side (each eyeW x h), a grey wall: the right eye's x = the left's + wallShift.
    public static Picture Make(int eyeW, int h, int seed, double wallShift, bool flat) {
        var p = Picture.Make(eyeW * 2, h);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < eyeW; ++x) {
                byte l = (byte)Math.Round(WallAt(x + 0.5, y + 0.5, seed, 30, 110, flat));
                byte r = (byte)Math.Round(WallAt(x + 0.5 - wallShift, y + 0.5, seed, 30, 110, flat));
                int il = y * p.W + x, ir = y * p.W + eyeW + x;
                p.R[il] = l; p.G[il] = l; p.B[il] = l;
                p.R[ir] = r; p.G[ir] = r; p.B[ir] = r;
            }
        return p;
    }

    static void AddRed(Picture p, int i, double amount) {
        p.R[i] = (byte)Math.Min(255, p.R[i] + (int)Math.Round(amount));
    }

    // A line of red added (the beam) from a to b in the eye starting at x0, width wide, its edges a pixel soft.
    public static void Beam(Picture p, int x0, int eyeW, double ax, double ay, double bx, double by, double width, double red) {
        int minX = Math.Max(0, (int)Math.Floor(Math.Min(ax, bx) - width - 2)), maxX = Math.Min(eyeW - 1, (int)Math.Ceiling(Math.Max(ax, bx) + width + 2));
        int minY = Math.Max(0, (int)Math.Floor(Math.Min(ay, by) - width - 2)), maxY = Math.Min(p.H - 1, (int)Math.Ceiling(Math.Max(ay, by) + width + 2));
        double vx = bx - ax, vy = by - ay, len2 = Math.Max(1e-9, vx * vx + vy * vy);
        for (int y = minY; y <= maxY; ++y)
            for (int x = minX; x <= maxX; ++x) {
                double px = x + 0.5, py = y + 0.5;
                double t = Math.Max(0.0, Math.Min(1.0, ((px - ax) * vx + (py - ay) * vy) / len2));
                double d = Dots.Hypot(px - (ax + t * vx), py - (ay + t * vy));
                double cover = Math.Max(0.0, Math.Min(1.0, width / 2.0 + 0.5 - d));
                if (cover > 0) AddRed(p, y * p.W + x0 + x, red * cover);
            }
    }

    // A round dot of red added (the mod's or the game's): a Gaussian of sigma pixels at (cx, cy) of the eye starting at x0.
    public static void Dot(Picture p, int x0, int eyeW, double cx, double cy, double sigma, double red) {
        int reach = (int)Math.Ceiling(4 * sigma) + 1;
        for (int y = Math.Max(0, (int)cy - reach); y <= Math.Min(p.H - 1, (int)cy + reach); ++y)
            for (int x = Math.Max(0, (int)cx - reach); x <= Math.Min(eyeW - 1, (int)cx + reach); ++x) {
                double dx = x + 0.5 - cx, dy = y + 0.5 - cy;
                AddRed(p, y * p.W + x0 + x, red * Math.Exp(-(dx * dx + dy * dy) / (2 * sigma * sigma)));
            }
    }
}

}
'@
}

$ci = [System.Globalization.CultureInfo]::InvariantCulture

function Read-Numbers([string]$Text, [int]$Count, [string]$What) {
    if (-not $Text) { return $null }
    $parts = $Text -split '[,; ]+' | Where-Object { $_ -ne '' }
    if ($parts.Count -ne $Count) { throw ('{0}: {1} numbers, "," between them' -f $What, $Count) }
    return , ([double[]]($parts | ForEach-Object { [double]::Parse($_, $ci) }))
}

# The pictures, their log's lines and the analysis of each: the lines to print and the results.
function Invoke-Pictures([string[]]$Files, [string]$LogPath, [string]$AtText, [double[]]$Given, $Options) {
    $lines = New-Object System.Collections.Generic.List[string]
    $results = New-Object System.Collections.Generic.List[object]
    $read = $null
    $burst = $null
    if ($LogPath -and (Test-Path -LiteralPath $LogPath)) {
        $read = [LaserDotPics.LogRead]::Read($LogPath)
        $atSeconds = -1.0
        if ($AtText) {
            $atSeconds = [LaserDotPics.LogRead]::Seconds($AtText)
            if ($atSeconds -lt 0) { throw ('-At {0}: HH:MM:SS' -f $AtText) }
        }
        $burst = $read.Pick($atSeconds)
        $lines.Add(('the log {0}: {1} "Laser dot:" lines with the dot''s pixels, {2} bursts written{3}' -f $LogPath, $read.Dots.Count, $read.Bursts.Count,
                    $(if ($burst) { ('; the burst written at {0} taken ({1} pictures)' -f $burst.EndTime, $burst.Taken.Length) } else { '; no burst taken' })))
    } elseif ($LogPath) {
        $lines.Add(('no log at {0}: the log''s pixel not checked' -f $LogPath))
    }
    foreach ($file in $Files) {
        $pic = [LaserDotPics.Picture]::Load($file)
        $halfW = [int][math]::Floor($pic.W / 2)
        $name = Split-Path -Leaf $file
        $head = '{0}: {1}x{2}, each eye {3}x{2}' -f $name, $pic.W, $pic.H, $halfW
        $have = $false
        $pred = $null
        $scaleFrom = $null
        if ($Given) {
            $scaleFrom = $Given
            $head += '; the pixels given'
        } elseif ($read) {
            if ($name -match 'eye_burst_(\d+)\.' -and $burst) {
                $n = [int]$Matches[1]
                if ($n -lt $burst.Taken.Length -and -not [double]::IsNaN($burst.Taken[$n])) {
                    $t = $burst.Taken[$n]
                    $head += '; taken {0}' -f [TimeSpan]::FromSeconds($t).ToString('hh\:mm\:ss\.fff')
                    $dot = $read.Nearest($t, 1.5)
                    if ($dot) {
                        $scaleFrom = [double[]]@($dot.Lx, $dot.Ly, $dot.Rx, $dot.Ry, $dot.W, $dot.H)
                        $head += [string]::Format($ci, '; the log''s line of {0} ({1:+0.00;-0.00} s from it)', $dot.Time, ($dot.At - $t))
                    } else {
                        $head += '; no "Laser dot:" line with the dot''s pixels within 1.5 s of it'
                    }
                } else {
                    $head += ('; picture {0} not in that burst' -f $n)
                }
            } else {
                $head += '; not a picture of the burst taken (eye_burst_N): the log''s pixel not checked'
            }
        }
        if ($scaleFrom) {
            $sx = $halfW / $scaleFrom[4]
            $sy = $pic.H / $scaleFrom[5]
            $pred = [double[]]@(($scaleFrom[0] * $sx), ($scaleFrom[1] * $sy), ($scaleFrom[2] * $sx), ($scaleFrom[3] * $sy))
            $have = $true
            if ([math]::Abs($sx - 1) -gt 1e-6 -or [math]::Abs($sy - 1) -gt 1e-6) {
                $head += [string]::Format($ci, ' (its {0}x{1} scaled by {2:0.####} and {3:0.####})', $scaleFrom[4], $scaleFrom[5], $sx, $sy)
            }
        }
        $res = [LaserDotPics.Dots]::Analyse($pic, $Options, $have, $pred)
        $lines.Add($head)
        foreach ($l in $res.Lines) { $lines.Add($l) }
        $results.Add($res)
    }
    return @{ Lines = $lines; Results = $results }
}

function New-Options {
    $o = New-Object LaserDotPics.Options
    $o.RedMin = $RedMin
    $o.Range = $Range
    $o.LineWithin = $LineWithin
    $o.Within = $Within
    $o.LogWithin = $LogWithin
    $p = Read-Numbers $Patch 2 '-Patch'
    $o.PatchW = [int]$p[0]
    $o.PatchH = [int]$p[1]
    if ($Box) {
        $b = Read-Numbers $Box 4 '-Box'
        $o.Bx0 = [int]$b[0]; $o.By0 = [int]$b[1]; $o.Bx1 = [int]$b[2]; $o.By1 = [int]$b[3]
    }
    return $o
}

if ($SelfTest) {
    $script:checks = 0
    $script:failed = 0
    function Test-Check([string]$Id, [bool]$Ok, [string]$What, [string]$Detail) {
        $script:checks++
        if (-not $Ok) { $script:failed++ }
        '{0,-4} {1}  {2} | {3}' -f $Id, $(if ($Ok) { 'PASS' } else { 'FAIL' }), $What, $Detail
    }
    function Get-Point($A, $B, [double]$T) { return , @(($A[0] + ($B[0] - $A[0]) * $T), ($A[1] + ($B[1] - $A[1]) * $T)) }
    function Format-Line([string]$Time, $DotL, $DotR, [int]$W, [int]$H) {
        [string]::Format($ci, ('[{0}] Laser dot: 870 MCS: drawn L 72/72 R 72/72 (A); line from (1.000 2.000 3.000) along (0.0000 0.0000 1.0000); ray: ' +
                               'static at 3.00 m, material 12, 2 frames, 40 us; cut 3.00 m, the dot at (1.000 2.000 6.000) in the world; the dot at L ' +
                               '({1:0.0} {2:0.0}) R ({3:0.0} {4:0.0}) of {5}x{6}; the game''s dot: 72 draws skipped (H2)'),
                         $Time, $DotL[0], $DotL[1], $DotR[0], $DotR[1], $W, $H)
    }
    # The log round a burst of one picture: an older burst (its line elsewhere), the picture's own line 0.21 s before it, a decoy 0.89 s after.
    function Get-LogLines($DotL, $DotR, [double]$Scale = 1) {
        $l = @(($DotL[0] * $Scale), ($DotL[1] * $Scale))
        $r = @(($DotR[0] * $Scale), ($DotR[1] * $Scale))
        @('[09:59:50.000] Depth 3D: burst: 1 textures ready',
          (Format-Line '09:59:50.100' @(20.0, 20.0) @(10.0, 20.0) 400 300),
          '[09:59:50.150] Depth 3D: burst picture 0 of 1 taken',
          '[09:59:50.170] Depth 3D: burst of 1 pictures written',
          '[10:00:00.100] Depth 3D: burst: 1 textures ready',
          (Format-Line '10:00:00.300' $l $r ([int](400 * $Scale)) ([int](300 * $Scale))),
          '[10:00:00.510] Depth 3D: burst picture 0 of 1 taken',
          '[10:00:00.530] Depth 3D: burst of 1 pictures written',
          (Format-Line '10:00:01.400' @(200.0, 200.0) @(190.0, 200.0) 400 300))
    }
    $eyeW = 400; $eyeH = 300
    $nearL = @(360.0, 280.0); $dotL = @(150.37, 120.62); $wallShift = -8.3; $beamShift = -25.0
    $nearR = @(($nearL[0] + $beamShift), $nearL[1])
    $dotR = @(($dotL[0] + $wallShift), $dotL[1])
    # A scene: the wall, each eye's beam from its near end toward its aim (BeamT of the way), the dots (null: none), more dots (eye's x0, x, y).
    function New-Scene([double]$Shift, [bool]$Flat, $DL, $DR, $AimL, $AimR, [double]$BeamT, $More) {
        $p = [LaserDotPics.Scene]::Make($eyeW, $eyeH, 7, $Shift, $Flat)
        $f = Get-Point $nearL $AimL $BeamT
        [LaserDotPics.Scene]::Beam($p, 0, $eyeW, $nearL[0], $nearL[1], $f[0], $f[1], 1.6, 120)
        $f = Get-Point $nearR $AimR $BeamT
        [LaserDotPics.Scene]::Beam($p, $eyeW, $eyeW, $nearR[0], $nearR[1], $f[0], $f[1], 1.6, 120)
        if ($DL) { [LaserDotPics.Scene]::Dot($p, 0, $eyeW, $DL[0], $DL[1], 1.0, 130) }
        if ($DR) { [LaserDotPics.Scene]::Dot($p, $eyeW, $eyeW, $DR[0], $DR[1], 1.0, 130) }
        foreach ($m in $More) { [LaserDotPics.Scene]::Dot($p, [int]$m[0], $eyeW, $m[1], $m[2], 1.2, 110) }
        return $p
    }
    $tmp = Join-Path ([System.IO.Path]::GetTempPath()) ('laserdotpics_' + [guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $tmp | Out-Null
    $options = New-Object LaserDotPics.Options
    # One case: its picture written as the mod writes them and its log beside it, then the same path as a real run.
    function Invoke-Case([string]$Name, $Pic, $LogLines) {
        $dir = Join-Path $tmp $Name
        New-Item -ItemType Directory -Path $dir | Out-Null
        $file = Join-Path $dir 'eye_burst_0.bmp'
        $Pic.SaveBmp($file)
        $logPath = ''
        if ($LogLines) {
            $logPath = Join-Path $dir 'bf3vr.log'
            [System.IO.File]::WriteAllLines($logPath, [string[]]$LogLines)
        }
        $run = Invoke-Pictures @($file) $logPath '' $null $options
        return $run
    }
    function Show-Run($Run) { foreach ($l in $Run.Lines) { '        ' + $l } }
    function Near([double]$A, [double]$B, [double]$Tol) { return [math]::Abs($A - $B) -le $Tol }
    try {
        # t0: the picture as the mod writes it, read back the same.
        $p0 = New-Scene $wallShift $false $dotL $dotR $dotL $dotR 0.62 @()
        $f0 = Join-Path $tmp 'roundtrip.bmp'
        $p0.SaveBmp($f0)
        $back = [LaserDotPics.Picture]::Load($f0)
        Test-Check 't0' ($back.Same($p0)) 'a picture written as the mod writes its bursts (32 bits, rows from the top) read back pixel for pixel' ('{0}x{1}' -f $back.W, $back.H)

        # A: the dot on the wall, on the beam's line, where the log says.
        $run = Invoke-Case 'a' $p0 (Get-LogLines $dotL $dotR)
        Show-Run $run
        $r = $run.Results[0]; $eL = $r.Eyes[0]; $eR = $r.Eyes[1]
        Test-Check 't1' ((Near $eL.Cx $dotL[0] 0.25) -and (Near $eL.Cy $dotL[1] 0.25) -and (Near $eR.Cx $dotR[0] 0.25) -and (Near $eR.Cy $dotR[1] 0.25)) `
            'the dot''s middle in each eye within 0.25 px (a Gaussian of 1 px at a fraction of a pixel)' `
            ([string]::Format($ci, 'L ({0:0.000} {1:0.000}) for ({2} {3}), R ({4:0.000} {5:0.000}) for ({6} {7})', $eL.Cx, $eL.Cy, $dotL[0], $dotL[1], $eR.Cx, $eR.Cy, $dotR[0], $dotR[1]))
        Test-Check 't2' ($eL.HalfWidth -ge 1.5 -and $eL.HalfWidth -le 3.5 -and $eR.HalfWidth -ge 1.5 -and $eR.HalfWidth -le 3.5) `
            'its width at half its peak 1.5 to 3.5 px (a Gaussian of sigma 1: 2.35)' ([string]::Format($ci, 'L {0:0.00}, R {1:0.00}', $eL.HalfWidth, $eR.HalfWidth))
        Test-Check 't3' ($eL.Beam.Have -and $eR.Beam.Have -and $eL.LineDistance -le 0.5 -and $eR.LineDistance -le 0.5 -and $eL.Beyond -gt 50 -and $eR.Beyond -gt 50) `
            'the beam''s line fitted from its thin red pixels passes the dot (within 0.5 px), the dot past its end' `
            ([string]::Format($ci, 'L {0:0.000} px off, {1:0.0} px past; R {2:0.000} px off, {3:0.0} px past', $eL.LineDistance, $eL.Beyond, $eR.LineDistance, $eR.Beyond))
        Test-Check 't4' ((Near $r.DotShift $wallShift 0.25) -and $r.Wall.Told -and (Near $r.Wall.Shift $wallShift 0.3) -and [math]::Abs($r.Apart) -le 0.5 -and $r.Verdict -eq 0) `
            'the dot''s disparity and the wall''s beside it both -8.3 px: on the wall, verdict PASS' `
            ([string]::Format($ci, 'the dot {0:0.000}, the wall {1:0.000}, apart {2:0.000}, verdict {3}', $r.DotShift, $r.Wall.Shift, $r.Apart, $r.Verdict))
        Test-Check 't5' ($eL.Predicted -and (Near $eL.Px 150.4 0.001) -and $eL.LogOff -le 0.3 -and $eR.LogOff -le 0.3) `
            'the log''s line nearest the picture''s time in the burst written last taken (not the older burst''s, not the later decoy), its pixel within 0.3 px' `
            ([string]::Format($ci, 'L ({0} {1}) {2:0.000} px off, R {3:0.000} px off', $eL.Px, $eL.Py, $eL.LogOff, $eR.LogOff))

        # B: the dot nearer than the wall (its disparity 6 px more).
        $dotRb = @(($dotL[0] - 14.3), $dotL[1])
        $run = Invoke-Case 'b' (New-Scene $wallShift $false $dotL $dotRb $dotL $dotRb 0.62 @()) (Get-LogLines $dotL $dotRb)
        Show-Run $run
        $r = $run.Results[0]
        Test-Check 't6' ((Near $r.Apart -6.0 0.5) -and $r.Verdict -eq 2 -and (($run.Lines -join "`n") -match 'OFF THE WALL')) `
            'a dot 6 px nearer than the wall in disparity: OFF THE WALL, verdict OFF' ([string]::Format($ci, 'apart {0:0.000}, verdict {1}', $r.Apart, $r.Verdict))

        # C: the dot 5 px off the beam's line (both eyes moved alike: still on the wall).
        $u = @(($dotL[0] - $nearL[0]), ($dotL[1] - $nearL[1])); $len = [math]::Sqrt($u[0] * $u[0] + $u[1] * $u[1])
        $perp = @((-$u[1] / $len * 5), ($u[0] / $len * 5))
        $dotLc = @(($dotL[0] + $perp[0]), ($dotL[1] + $perp[1])); $dotRc = @(($dotR[0] + $perp[0]), ($dotR[1] + $perp[1]))
        $run = Invoke-Case 'c' (New-Scene $wallShift $false $dotLc $dotRc $dotL $dotR 0.62 @()) (Get-LogLines $dotLc $dotRc)
        Show-Run $run
        $r = $run.Results[0]
        Test-Check 't7' ((Near $r.Eyes[0].LineDistance 5.0 0.3) -and $r.Verdict -eq 2 -and [math]::Abs($r.Apart) -le 0.5) `
            'a dot 5 px off the beam''s line: told 5 px off, verdict OFF (on the wall still)' `
            ([string]::Format($ci, 'L {0:0.000} px off, R {1:0.000}, apart {2:0.000}, verdict {3}', $r.Eyes[0].LineDistance, $r.Eyes[1].LineDistance, $r.Apart, $r.Verdict))

        # D, E: the game's own dot too, 40 px aside (laserdot 2): the mod's taken by the log's pixel, and with no log by the beam's line.
        $more = @(@(0, ($dotL[0] - 40), ($dotL[1] + 6)), @($eyeW, ($dotR[0] - 40), ($dotR[1] + 6)))
        $pd = New-Scene $wallShift $false $dotL $dotR $dotL $dotR 0.62 $more
        $run = Invoke-Case 'd' $pd (Get-LogLines $dotL $dotR)
        Show-Run $run
        $r = $run.Results[0]
        Test-Check 't8' ((Near $r.Eyes[0].Cx $dotL[0] 0.25) -and (Near $r.Eyes[1].Cx $dotR[0] 0.25) -and $r.Eyes[0].Others.Count -eq 1 -and $r.Eyes[1].Others.Count -eq 1 -and $r.Verdict -eq 0) `
            'two dots (the game''s 40 px aside): the mod''s taken by the log''s pixel, the other listed' `
            ([string]::Format($ci, 'L {0:0.000}, R {1:0.000}, others {2} and {3}, verdict {4}', $r.Eyes[0].Cx, $r.Eyes[1].Cx, $r.Eyes[0].Others.Count, $r.Eyes[1].Others.Count, $r.Verdict))
        $run = Invoke-Case 'e' $pd $null
        Show-Run $run
        $r = $run.Results[0]
        Test-Check 't9' ((Near $r.Eyes[0].Cx $dotL[0] 0.25) -and (Near $r.Eyes[1].Cx $dotR[0] 0.25) -and -not $r.Eyes[0].Predicted -and $r.Verdict -eq 0) `
            'the same with no log: the mod''s taken by the beam''s line' ([string]::Format($ci, 'L {0:0.000}, R {1:0.000}, verdict {2}', $r.Eyes[0].Cx, $r.Eyes[1].Cx, $r.Verdict))

        # F: a flat wall: its disparity can't be told; the dot still found.
        $run = Invoke-Case 'f' (New-Scene $wallShift $true $dotL $dotR $dotL $dotR 0.62 @()) (Get-LogLines $dotL $dotR)
        Show-Run $run
        $r = $run.Results[0]
        Test-Check 't10' ((-not $r.Wall.Told) -and $r.Verdict -eq 1 -and (Near $r.Eyes[0].Cx $dotL[0] 0.25) -and (Near $r.DotShift $wallShift 0.25)) `
            'a flat wall: NOT TOLD (its disparity can''t be matched), the dot and its disparity still found' ([string]::Format($ci, 'the wall: {0}; verdict {1}', $r.Wall.Why, $r.Verdict))

        # G: the log's pixels of a picture twice as big (scaled to this one's halves).
        $run = Invoke-Case 'g' $p0 (Get-LogLines $dotL $dotR 2)
        Show-Run $run
        $r = $run.Results[0]
        Test-Check 't11' ($r.Eyes[0].LogOff -le 0.3 -and $r.Eyes[1].LogOff -le 0.3 -and $r.Verdict -eq 0) `
            'the log''s pixels of an 800x600 picture scaled to this 400x300 eye' ([string]::Format($ci, 'L {0:0.000} px off, R {1:0.000}', $r.Eyes[0].LogOff, $r.Eyes[1].LogOff))

        # H: no dot (the beam alone): not told, never a dot made of the beam.
        $run = Invoke-Case 'h' (New-Scene $wallShift $false $null $null $dotL $dotR 0.62 @()) (Get-LogLines $dotL $dotR)
        Show-Run $run
        $r = $run.Results[0]
        Test-Check 't12' ((-not $r.Eyes[0].Dot) -and (-not $r.Eyes[1].Dot) -and $r.Verdict -eq 1) 'the beam alone, no dot: NOT TOLD, no dot made of the beam' ('verdict {0}' -f $r.Verdict)

        # I: the wall nearer than the beam's end: the dot touches it; taken round the reddest pixel at its end, less exactly, and said so.
        $run = Invoke-Case 'i' (New-Scene $wallShift $false $dotL $dotR $dotL $dotR 1.0 @()) (Get-LogLines $dotL $dotR)
        Show-Run $run
        $r = $run.Results[0]
        Test-Check 't13' ($r.Eyes[0].Dot -and $r.Eyes[0].Merged -and $r.Eyes[1].Merged -and $r.Eyes[0].LogOff -le 2.5 -and $r.Eyes[1].LogOff -le 2.5) `
            'a dot touching the beam''s end: found within 2.5 px, said to touch it' ([string]::Format($ci, 'L {0:0.00} px off, R {1:0.00}', $r.Eyes[0].LogOff, $r.Eyes[1].LogOff))
    } finally {
        Remove-Item -LiteralPath $tmp -Recurse -Force -ErrorAction SilentlyContinue
    }
    '{0} checks, {1} failed' -f $script:checks, $script:failed
    exit ([int]($script:failed -gt 0))
}

if (-not $Pictures -or $Pictures.Count -eq 0) {
    'laserdotpics.ps1 -Pictures <eye_burst_*.bmp> [-Log bf3vr.log] [-At HH:MM:SS] [-Predicted Lx,Ly,Rx,Ry,W,H] [-Box x0,y0,x1,y1] | -SelfTest'
    exit 1
}
$files = @()
foreach ($pattern in $Pictures) {
    $found = @(Get-ChildItem -Path $pattern -File -ErrorAction SilentlyContinue)
    if (-not $found) { ('no picture at {0}' -f $pattern); exit 1 }
    $files += $found
}
$files = @($files | Sort-Object @{ Expression = { if ($_.Name -match '(\d+)\.[^.]+$') { [int]$Matches[1] } else { -1 } } }, Name | ForEach-Object { $_.FullName })
if (-not $Log) {
    $beside = Join-Path (Split-Path -Parent $files[0]) 'bf3vr.log'
    if (Test-Path -LiteralPath $beside) { $Log = $beside }
}
$given = Read-Numbers $Predicted 6 '-Predicted'
$run = Invoke-Pictures $files $Log $At $given (New-Options)
foreach ($l in $run.Lines) { $l }
$verdicts = @($run.Results | ForEach-Object { $_.Verdict })
$passed = @($verdicts | Where-Object { $_ -eq 0 }).Count
$off = @($verdicts | Where-Object { $_ -eq 2 }).Count
$notTold = @($verdicts | Where-Object { $_ -eq 1 }).Count
'{0} pictures: {1} passed, {2} off, {3} not told' -f $verdicts.Count, $passed, $off, $notTold
exit $(if ($off) { 2 } elseif ($notTold) { 1 } else { 0 })
