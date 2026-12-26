# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(6, 3))
p = mcoll.LineCollection([[[0, 0], [2, 2]]], clip_on=False)
axs[0].add_collection(p)
axs[0].set(xlim=(0, 1), ylim=(0, 1))
q = mcoll.CircleCollection([900], clip_on=False, offsets=[[1.5, 0.5]], offset_transform=axs[1].transData)
axs[1].add_collection(q)
axs[1].set(xlim=(0, 1), ylim=(0, 1))
fig.tight_layout()

if __name__ == "__main__":
    plt.show()
