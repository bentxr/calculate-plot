# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 4, figsize=(9, 5))
axs[0, 0].set(xlim=(0, 5), ylim=(0, 4))
e0 = mcoll.EllipseCollection([1.0, 0.8, 0.6000000000000001, 0.9], [0.5, 0.5, 0.5, 0.30000000000000004], [0, 45, 90, 30], units='xy', facecolors=['C1', 'C2'], offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[0, 0].transData)
axs[0, 0].add_collection(e0)
axs[0, 1].set(xlim=(0, 5), ylim=(0, 4))
e1 = mcoll.EllipseCollection([1.0, 0.8, 0.6000000000000001, 0.9], [0.5, 0.5, 0.5, 0.30000000000000004], [0, 45, 90, 30], units='x', facecolors=['C1', 'C2'], offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[0, 1].transData)
axs[0, 1].add_collection(e1)
axs[0, 2].set(xlim=(0, 5), ylim=(0, 4))
e2 = mcoll.EllipseCollection([1.0, 0.8, 0.6000000000000001, 0.9], [0.5, 0.5, 0.5, 0.30000000000000004], [0, 45, 90, 30], units='y', facecolors=['C1', 'C2'], offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[0, 2].transData)
axs[0, 2].add_collection(e2)
axs[0, 3].set(xlim=(0, 5), ylim=(0, 4))
e3 = mcoll.EllipseCollection([0.4, 0.32, 0.24, 0.36], [0.2, 0.2, 0.2, 0.12], [0, 45, 90, 30], units='inches', facecolors=['C1', 'C2'], offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[0, 3].transData)
axs[0, 3].add_collection(e3)
axs[1, 0].set(xlim=(0, 5), ylim=(0, 4))
e4 = mcoll.EllipseCollection([30, 24, 18, 27], [15, 15, 15, 9], [0, 45, 90, 30], units='points', facecolors=['C1', 'C2'], offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[1, 0].transData)
axs[1, 0].add_collection(e4)
axs[1, 1].set(xlim=(0, 5), ylim=(0, 4))
e5 = mcoll.EllipseCollection([0.2, 0.16, 0.12, 0.18], [0.1, 0.1, 0.1, 0.06], [0, 45, 90, 30], units='width', facecolors=['C1', 'C2'], offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[1, 1].transData)
axs[1, 1].add_collection(e5)
axs[1, 2].set(xlim=(0, 5), ylim=(0, 4))
e6 = mcoll.EllipseCollection([0.2, 0.16, 0.12, 0.18], [0.1, 0.1, 0.1, 0.06], [0, 45, 90, 30], units='height', facecolors=['C1', 'C2'], offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[1, 2].transData)
axs[1, 2].add_collection(e6)
axs[1, 3].set(xlim=(0, 5), ylim=(0, 4))
e7 = mcoll.EllipseCollection([40, 32, 24, 36], [20, 20, 20, 12], [0, 45, 90, 30], units='dots', facecolors=['C1', 'C2'], offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[1, 3].transData)
axs[1, 3].add_collection(e7)
e3.set_widths([[0.3, 0.3], [0.3, 0.3]])
e3.set_heights([0.1, 0.2, 0.3, 0.4])
e3.set_angles([10, 20, 30, 40])

if __name__ == "__main__":
    plt.show()
