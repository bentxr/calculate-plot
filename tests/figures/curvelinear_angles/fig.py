# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.transforms as mtransforms
from mpl_toolkits import axisartist
from mpl_toolkits.axisartist import angle_helper, grid_helper_curvelinear

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[14, 9])
ef = angle_helper.ExtremeFinderCycle(20, 20)
t = mtransforms.Affine2D()
t.skew_deg(0, 4)
la = angle_helper.LocatorDMS(4)
fa = angle_helper.FormatterDMS()
ga = grid_helper_curvelinear.GridHelperCurveLinear(t, ef, la, la, fa, fa)
a = fig.add_subplot(3, 3, 1, axes_class=axisartist.Axes, grid_helper=ga, xlim=[10, 10.02], ylim=[-0.01, 0.02])
a.grid(True)
lb = angle_helper.LocatorHMS(4)
fb = angle_helper.FormatterHMS()
gb = grid_helper_curvelinear.GridHelperCurveLinear(t, ef, lb, lb, fb, fb)
b = fig.add_subplot(3, 3, 2, axes_class=axisartist.Axes, grid_helper=gb, xlim=[20, 20.8], ylim=[-3, -1])
b.grid(True)
lc = angle_helper.LocatorDM(5)
fc = angle_helper.FormatterDMS()
gc = grid_helper_curvelinear.GridHelperCurveLinear(t, ef, lc, lc, fc, fc)
c = fig.add_subplot(3, 3, 3, axes_class=axisartist.Axes, grid_helper=gc, xlim=[5, 5.5], ylim=[-0.7, 0.7])
c.grid(True)
ld = angle_helper.LocatorDMS(3)
fd = angle_helper.FormatterDMS()
gd = grid_helper_curvelinear.GridHelperCurveLinear(t, ef, ld, ld, fd, fd)
d = fig.add_subplot(3, 3, 4, axes_class=axisartist.Axes, grid_helper=gd, xlim=[10, 10.0004], ylim=[-0.0005, -0.0001])
d.grid(True)
le = angle_helper.LocatorHMS(3)
fe = angle_helper.FormatterHMS()
ge = grid_helper_curvelinear.GridHelperCurveLinear(t, ef, le, le, fe, fe)
e = fig.add_subplot(3, 3, 5, axes_class=axisartist.Axes, grid_helper=ge, xlim=[30, 30.003], ylim=[0.001, 0.002])
e.grid(True)
lf = angle_helper.LocatorD(4)
ff = angle_helper.FormatterDMS()
gf = grid_helper_curvelinear.GridHelperCurveLinear(t, ef, lf, lf, ff, ff)
f = fig.add_subplot(3, 3, 6, axes_class=axisartist.Axes, grid_helper=gf, xlim=[-200, 200], ylim=[-80, 80])
f.grid(True)
lg = angle_helper.LocatorH(6)
fg = angle_helper.FormatterHMS()
gg = grid_helper_curvelinear.GridHelperCurveLinear(t, ef, lg, lg, fg, fg)
g = fig.add_subplot(3, 3, 7, axes_class=axisartist.Axes, grid_helper=gg, xlim=[0, 300], ylim=[-60, 60])
g.grid(True)
lh = angle_helper.LocatorD(4)
fh = angle_helper.FormatterDMS()
gh = grid_helper_curvelinear.GridHelperCurveLinear(t, ef, lh, lh, fh, fh)
h = fig.add_subplot(3, 3, 8, axes_class=axisartist.Axes, grid_helper=gh, xlim=[3, 3.6], ylim=[1, 1.2])
h.grid(True)
li = angle_helper.LocatorHM(4)
fi = angle_helper.FormatterHMS()
gi = grid_helper_curvelinear.GridHelperCurveLinear(t, ef, li, li, fi, fi)
i = fig.add_subplot(3, 3, 9, axes_class=axisartist.Axes, grid_helper=gi, xlim=[1, 1.05], ylim=[-9, -8.2])
i.grid(True)
fig.subplots_adjust(wspace=0.6)

if __name__ == "__main__":
    plt.show()
