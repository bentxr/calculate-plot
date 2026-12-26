# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3.5))
p = mcoll.EventCollection([3, 1, 2], color='r')
axs[0].add_collection(p)
e = mcoll.EventCollection([1, 1.5, 4], orientation='vertical', lineoffset=2, linelength=0.5, linewidth=3, linestyle='--')
axs[0].add_collection(e)
e.set_lineoffset(3)
e.set_linelength(2)
e.add_positions([0.5])
s = mcoll.EventCollection([1, 2, 3], lineoffset=1)
axs[1].add_collection(s)
s.switch_orientation()
s.set_positions([2, 5, 4])
s.set_color('g')
o = mcoll.EventCollection([1, 2], color=[0, 1, 0, 0.5], antialiased=False)
axs[1].add_collection(o)
o.set_orientation('vertical')
axs[1].autoscale_view()

if __name__ == "__main__":
    plt.show()
