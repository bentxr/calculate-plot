# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axes_grid1
from mpl_toolkits.axes_grid1 import axes_size

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[5, 4])
s0 = axes_size.Fixed(1.0)
s1 = axes_size.Fixed(0.3)
s2 = axes_size.Scaled(2.0)
s3 = axes_size.from_any('30%', s0)
v0 = axes_size.Scalable(1.5)
v1 = axes_size.Fraction(0.25, s0)
v2 = axes_size.Add(v0, s1)
div = axes_grid1.Divider(fig, [0.1, 0.1, 0.8, 0.8], [s0, s1, s2, s3], [v0, v1, v2], aspect=False)
a = div.new_locator(nx=0, ny=0)
b = div.new_locator(2, 0)
c = div.new_locator(0, 2)
d = div.new_locator(nx=2, ny=2, nx1=4)
axa = fig.add_axes([0.1, 0.1, 0.8, 0.8], label='0', axes_locator=a)
axb = fig.add_axes([0.1, 0.1, 0.8, 0.8], label='1', axes_locator=b)
axc = fig.add_axes([0.1, 0.1, 0.8, 0.8], label='2', axes_locator=c)
axd = fig.add_axes([0.1, 0.1, 0.8, 0.8], label='3', axes_locator=d)

if __name__ == "__main__":
    plt.show()
