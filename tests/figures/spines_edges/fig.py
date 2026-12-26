# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

p = plt.subplot(2, 2, 1, projection='polar')
p.plot([0, 1, 2, 3], [1, 2, 3, 4])
p.spines['polar'].set_color('r')
p.spines.polar.set_linewidth(3)
a = p.get_xticklabels()
a[1].set_color('b')
b = p.get_yticklabels()
plt.setp(b, fontsize=6)
q = plt.subplot(2, 2, 2)
q.plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
q.spines.left.set_bounds(1, 4)
q.spines.left.set_bounds(None, 3)
q.set_ylim(7, 0)
q.spines.bottom.set_bounds(1, 3)
q.spines.left.set_position(('outward', 5))
q.spines.left.set_position(('outward', 0))
r = q.twinx()
r.plot([0, 1, 2, 3, 4, 5], [0, 1, 2, 3, 4, 5])
r.spines.right.set_position(('axes', 1.15))
r.spines.right.set_color('C1')
r.tick_params(axis='y', colors='C1')
s = plt.subplot(2, 2, 3)
s.plot([1, 10, 100], [1, 2, 3])
s.set_xscale('log')
s.spines.left.set_position(('data', 10))
s.spines.bottom.set_position(('axes', 0.5))
d = s.xaxis.get_minorticklabels()
e = s.yaxis.get_major_ticks(12)
e[0].set(pad=8, visible=True)
s.spines.left.set_position(('data', 20))
e[1].set_pad(30)
t = plt.subplot(2, 2, 4)
t.plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
t.set_xlabel('x')
t.tick_params(labeltop=True)
f = t.get_xticklabels()
f[-1].set_color('r')
f[1].set_text('replaced')
g = t.get_xaxis()
g.set_label_position('top')
h = t.yaxis.get_label()
h.set_text('y label')

if __name__ == "__main__":
    plt.show()
