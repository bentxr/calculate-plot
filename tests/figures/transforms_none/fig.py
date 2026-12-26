# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 4))
axs[0].plot([0, 1, 2], [3, 1, 2])
axs[0].text(120, 90, 'pixels', transform=None)
axs[0].text(150, 200, 'turned', transform=None, rotation=30, transform_rotates_text=True, bbox={'fc': 'w'})
axs[1].text(30, 40, 'outside', transform=None, color='r', clip_on=True)
t = axs[1].text(500, 300, 'moved later')
t.set_transform(None)
fig.text(400, 20, 'figure pixels', transform=None, ha='center')
axs[1].plot([450, 500, 550], [100, 250, 120], transform=None, color='g')

if __name__ == "__main__":
    plt.show()
